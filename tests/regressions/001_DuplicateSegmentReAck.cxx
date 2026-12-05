// Regression 001: duplicate data segment is not re-ACKed.
//
// Bug: tcp_connection::on_segment sent an ACK only when absorb()
// advanced the receive position. A retransmitted segment whose
// bytes were already received (its first ACK was lost) produced no
// ACK, so a sender with no new data retransmitted into silence and
// its write completed with timed_out on a healthy link, even
// though the receiver held the data.
//
// Fix: every data segment triggers an ACK of the current cumulative
// receive position in on_segment (v1.1.1). The FIN and SYN branches
// already re-ACKed retransmissions; the data branch was missed.
//
// Scenario: handshake on a clean link, then the B->A direction
// drops everything so B's ACK for A's data segment is lost. A
// retransmits; B already holds the bytes. The B->A direction is
// then healed: A's next retransmission reaches B as a duplicate
// segment and must be re-ACKed, completing the write.

#include <gtest/gtest.h>

#include <array>
#include <string_view>
#include <system_error>

#include "simulnetx/network.hxx"
#include "simulnetx/tcp.hxx"

using namespace simulnetx;
using namespace std::chrono_literals;

TEST(Regression001, DuplicateSegmentIsReAcked) {
    network net(1);
    node& a = net.add_node("A");
    node& b = net.add_node("B");
    net.link(a.id(), b.id(), link_config{.latency = 10ms});

    tcp::acceptor acceptor(net, b);
    acceptor.bind(9000);
    acceptor.listen(8);
    tcp::socket accepted(net, b);
    std::error_code accept_ec{1, std::generic_category()};
    std::error_code connect_ec{1, std::generic_category()};
    acceptor.async_accept(
        [&accepted, &accept_ec](tcp::socket s, std::error_code ec) {
            accepted = std::move(s);
            accept_ec = ec;
        });
    tcp::socket client(net, a);
    client.async_connect(tcp::endpoint{b.id(), 9000},
                         [&connect_ec](std::error_code ec) {
                             connect_ec = ec;
                         });
    net.run_until(200ms);
    ASSERT_FALSE(connect_ec) << connect_ec.message();
    ASSERT_FALSE(accept_ec) << accept_ec.message();

    // B reads whatever arrives; B->A drops everything, so B's ACK
    // for the data segment is lost.
    std::array<std::byte, 64> buffer{};
    std::error_code read_ec{1, std::generic_category()};
    std::size_t read_n = 0;
    accepted.async_read_some(
        std::span<std::byte>(buffer.data(), buffer.size()),
        [&read_ec, &read_n](std::error_code ec, std::size_t n) {
            read_ec = ec;
            read_n = n;
        });
    net.link_directed(b.id(), a.id(),
                      link_config{.latency = 10ms, .loss_rate = 1.0});

    std::error_code write_ec{1, std::generic_category()};
    client.async_write(std::string_view{"hello"},
                       [&write_ec](std::error_code ec, std::size_t) {
                           write_ec = ec;
                       });

    // B receives the data; its ACK is dropped. A retransmits at
    // 200ms and 600ms; B stays silent.
    net.run_for(1s);
    ASSERT_FALSE(read_ec) << read_ec.message();
    ASSERT_EQ(read_n, 5u);
    EXPECT_GT(net.dropped_count(), 0u);

    // Heal the B->A direction. The next retransmission reaches B
    // as a duplicate segment and must be re-ACKed.
    net.link_directed(b.id(), a.id(), link_config{.latency = 10ms});
    net.run_for(20s);

    EXPECT_FALSE(write_ec) << "write completed with "
                           << write_ec.message()
                           << " on a healed link";
}
