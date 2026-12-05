// Consumer smoke test: compiled through find_package(simulnetx) with
// no C++ standard set by the consumer. network.hxx pulls in the
// reflection headers that require C++20, so this file fails to
// compile if the exported target stops propagating cxx_std_20.
#include <simulnetx/network.hxx>
#include <simulnetx/tcp.hxx>

#include <chrono>
#include <cstdio>

int main() {
    using namespace std::chrono_literals;

    simulnetx::network net{42};
    auto& a = net.add_node("A");
    auto& b = net.add_node("B");
    net.link(a.id(), b.id(), {.latency = 50ms});

    bool delivered = false;
    b.on_message([&](const simulnetx::message& m) {
        delivered = m.payload.size() == 5;
    });

    a.send(b.id(), "hello");
    net.run_for(1s);

    if (!delivered) {
        std::fprintf(stderr, "consumer smoke: message not delivered\n");
        return 1;
    }
    std::printf("simulnetx consumer smoke OK\n");
    return 0;
}
