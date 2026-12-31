#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../src/mixer_probe.hpp"
#include <atomic>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <future>
#include <thread>

using namespace std::chrono_literals;

struct Gate {
    std::promise<void> entered, release;
    void pause() {
        entered.set_value();
        assert(release.get_future().wait_for(5s) == std::future_status::ready);
    }
    void wait() { assert(entered.get_future().wait_for(5s) == std::future_status::ready); }
};

int main() {
    Gate slow, next;
    std::atomic<unsigned> calls{0};
    fm::MixerProbe worker;
    worker.start([&](uint64_t generation) -> fm::MixerReading {
        const unsigned n = ++calls;
        assert(generation == (n <= 2 ? 1u : 3u));
        if (n == 2) slow.pause();
        if (n == 3) next.pause();
        return {1000, 17, n, 0.01f};
    });
    fm::MixerReading out{};
    auto await_result = [&](uint64_t generation) {
        const auto deadline = std::chrono::steady_clock::now() + 5s;
        while (!worker.read(generation, 1000, out)) {
            assert(std::chrono::steady_clock::now() < deadline);
            std::this_thread::yield();
        }
    };
    worker.request(0);
    assert(!worker.read(1, 1000, out) && calls == 0);
    worker.request(1);
    await_result(1);
    assert(out.pid == 1 && out.duration == 17 && out.volume == 0.01f);
    assert(!worker.read(1, 999, out));

    worker.request(1);
    slow.wait();
    // This read must finish before the pending scan is allowed to return.
    assert(worker.read(1, 1500, out) && out.pid == 1);
    assert(!worker.read(1, 1501, out));
    worker.request(2);
    worker.request(3);
    worker.request(3);
    assert(!worker.read(1, 1000, out));
    slow.release.set_value();
    next.wait();
    assert(!worker.read(1, 1000, out) && !worker.read(3, 1000, out));
    next.release.set_value();
    await_result(3);
    assert(out.pid == 3);
    worker.cancel();
    assert(!worker.read(3, 1000, out));
    worker.stop();
    worker.request(3);
    assert(!worker.read(3, 1000, out) && calls == 3);
    std::puts("PASS mixer probe reads during scans, expiry, generation changes, coalescing, cancel and shutdown");
}
