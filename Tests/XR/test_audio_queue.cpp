#include "../../Source/RMG-Audio/AudioQueue.hpp"
#include <cassert>
#include <cstdio>
#include <initializer_list>

struct Stats {
    int drains = 0, dropped = 0;
    double peak = 0;
};

// Deterministic producer/device simulation, no device or ROM required. Each
// delayed frame catches up on the next VI. Account for the DAC's own clock.
static Stats simulate(bool adaptive, int hz, int frames, int stallMs, double clock)
{
    AudioQueue policy{};
    policy.reset();
    Stats stats;
    bool priming = true;
    double queued = 0, previous = 0;
    for (int i = 0; i < 180 * hz / frames; ++i) {
        const double time = i * (1000.0 * frames / hz) + (i % 67 == 60 ? stallMs : 0);
        assert(time >= previous);
        if (!priming) {
            queued -= (time - previous) * hz * clock * (1 + policy.correction * .001) / 1000;
            if (queued <= 0) {
                ++stats.drains;
                queued = 0;
                priming = true;
                if (adaptive)
                    policy.drained(static_cast<uint64_t>(time));
            }
        }
        previous = time;
        if (queued >= hz * .2) {
            ++stats.dropped;
            continue;
        }
        queued += frames;
        if (adaptive && priming)
            policy.notePacket(frames, hz);
        const double ms = queued * 1000 / hz;
        if (ms > stats.peak)
            stats.peak = ms;
        if (!priming && adaptive)
            policy.observe(static_cast<uint64_t>(time), static_cast<unsigned>(queued), hz);
        if (queued >= policy.target(hz))
            priming = false;
        assert(policy.correction >= -5 && policy.correction <= 5);
    }
    return stats;
}

int main()
{
    AudioQueue q{};
    q.reset();
    q.notePacket(368, 22050);
    assert(q.reserve == 32);
    for (unsigned frequency : {21998u, 22047u}) {
        q.reset();
        q.notePacket(512, frequency);
        q.notePacket(16, frequency);
        q.notePacket(208, frequency);
        assert(q.reserve == 48 && q.target(frequency) > 736 && q.target(frequency) <= 1472);
        q.correction = 5;
        q.drained(200);
        q.drained(500);
        q.notePacket(512, frequency);
        assert(q.correction == 0 && q.reserve == 64);
    }
    q.reset();
    assert(q.target(32000) == 1024);
    for (unsigned i = 0; i < 120; ++i) {
        const unsigned tick = 1000 + 16 * i;
        assert(q.observe(tick, 1536, 32000) == 0);
        for (int fragment = 0; fragment < 64; ++fragment)
            assert(q.observe(tick, 4000, 32000) == 0);
    }
    q.reset();
    q.drained(500);
    assert(q.target(32000) == 1536);
    q.drained(1200);
    assert(q.target(32000) == 2048);
    q.drained(4500);
    assert(q.target(32000) == 1536);
    for (unsigned i = 0; i < 300; ++i)
        q.observe(5000 + 10 * i, 480, 32000);
    assert(q.correction == -5);
    for (unsigned i = 0; i < 300; ++i)
        q.observe(8000 + 10 * i, 1536, 32000);
    assert(q.correction == 0);
    q.reset();
    for (unsigned i = 0; i < 400; ++i)
        q.observe(9000 + 10 * i, 3700, 32000);
    assert(q.correction == 5);
    q.reset();
    assert(q.correction == 0 && q.reserve == 32);

    auto compare = [](int hz, int frames, int stall, double clock) {
        const Stats old = simulate(false, hz, frames, stall, clock);
        const Stats now = simulate(true, hz, frames, stall, clock);
        std::printf("%d Hz / %d frames / %d ms / %.3f: drains %d -> %d, drops %d -> %d, peak %.1f ms\n",
                    hz, frames, stall, clock, old.drains, now.drains, old.dropped, now.dropped, now.peak);
        assert(old.drains + old.dropped > 0);
        assert(now.drains <= 2 && now.dropped == 0 && now.peak < 100);
    };
    compare(33600, 560, 15, 1.003);
    compare(32000, 1056, 22, 1.0);
    compare(22050, 368, 10, .997);
}
