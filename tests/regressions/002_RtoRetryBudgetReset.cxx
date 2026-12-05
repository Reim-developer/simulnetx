// Regression 002: RTO retry budget is not reset when an ACK
// advances the window.
//
// Bug: rto_retries_ reset only when an ACK advanced the send
// window while segments remained unacked. An ACK that emptied the
// window, and handshake completion, carried the retry count into
// the next flight. On a link whose RTT exceeds the initial RTO,
// the handshake and the first write flight burned the budget, and
// a later write exhausted it and completed with timed_out while
// its ACK was still in flight on a healthy link.
//
// Fix: reset rto_retries_ on every window advance in
// advance_window, including the advance that empties the window,
// and at both handshake-complete points (v1.1.1).
//
// Scenario: 400ms latency each way (RTT 800ms > RTO 200ms). The
// handshake retransmits twice before the SYN+ACK lands. The first
// write completes but its flight retransmits twice more before
// the ACK empties the window. The second write must complete on
// its own budget; before the fix it timed out 600ms into its
// flight although its ACK arrived at 800ms.

#include <gtest/gtest.h>

#include <array>
#include <functional>
#include <string>
#include <string_view>
#include <system_error>

#include "simulnetx/network.hxx"
#include "simulnetx/tcp.hxx"

using namespace simulnetx;
using namespace std::chrono_literals;

TEST(Regression002, RetryBudgetResetsOnWindowAdvance) {
    network net(1);
    node& a = net.add_node("A");
    node& b = net.add_node("B");
    net.link(a.id(), b.id(), link_config{.latency = 400ms});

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
    net.run_until(2s);
    ASSERT_FALSE(connect_ec) << connect_ec.message();
    ASSERT_FALSE(accept_ec) << accept_ec.message();

    // Server accumulates everything it receives.
    std::string received;
    std::array<std::byte, 64> buffer{};
    std::function<void()> arm_read = [&] {
        accepted.async_read_some(
            std::span<std::byte>(buffer.data(), buffer.size()),
            [&](std::error_code ec, std::size_t n) {
                if (ec || n == 0) {
                    return;
                }
                for (std::size_t i = 0; i < n; ++i) {
                    received.push_back(static_cast<char>(buffer[i]));
                }
                if (received.size() < 11) {
                    arm_read();
                }
            });
    };
    arm_read();

    std::error_code write1_ec{1, std::generic_category()};
    client.async_write(std::string_view{"first"},
                       [&write1_ec](std::error_code ec, std::size_t) {
                           write1_ec = ec;
                       });
    net.run_for(5s);
    ASSERT_FALSE(write1_ec) << write1_ec.message();

    std::error_code write2_ec{1, std::generic_category()};
    client.async_write(std::string_view{"second"},
                       [&write2_ec](std::error_code ec, std::size_t) {
                           write2_ec = ec;
                       });
    net.run_for(10s);

    EXPECT_FALSE(write2_ec) << "second write completed with "
                            << write2_ec.message()
                            << " although its ACK was in flight";
    EXPECT_EQ(received, "firstsecond");
}
