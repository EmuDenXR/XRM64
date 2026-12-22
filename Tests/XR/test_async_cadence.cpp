// Deterministic mailbox scheduling. No runtime, GPU, sleep or elapsed-time measurements.
#include "XRFrameExchange.hpp"
#include <algorithm>
#include <cstdlib>
#include <iostream>

namespace {
struct Layers { int pose = 0, hud = 0; };
using Queue = rmgxr::async_xr::Exchange<Layers>;
constexpr int ticks = 720; // exact common multiple of all simulated rates

void schedule(int viRate, int displayRate, int worldEvery, int phase) {
    const int viPeriod = ticks / viRate, displayPeriod = ticks / displayRate;
    const int worldRate = viRate / worldEvery;
    auto require = [&](bool ok, const char* reason) {
        if (ok) return;
        std::cerr << "vi=" << viRate << " display=" << displayRate << " world=" << worldRate
                  << " phase=" << phase << " failed: " << reason << '\n';
        std::exit(1);
    };
    Queue box;
    int pixels[Queue::Planes][Queue::Count]{};
    Queue::Snapshot pinned{};
    int lastWorld = 0, lastFresh = -1;
    int fresh = 0, held = 0, dropped = 0, hudOnly = 0;
    // Warm up one complete cycle, then count the next. Keep the reader
    // pinned between display events, even across multiple publications.
    for (int t = 0; t < 2*ticks; ++t) {
        const int vi = t / viPeriod;
        const int world = vi / worldEvery + 1;
        if (t % viPeriod == 0) {
            const bool draw = vi % worldEvery == 0;
            auto write = [&](int plane, int stamp) {
                const int slot = box.Free(plane);
                require(slot >= 0 && slot < Queue::Count, "producer ran out of slots");
                pixels[plane][slot] = stamp;
                return slot;
            };
            // A HUD-only VI keeps the previous world's pixels and pose.
            const int slot = draw ? write(Queue::World, world) : -1;
            const int hud = write(Queue::Hud, vi + 1);
            const bool superseded = box.Publish({world,vi + 1}, {slot,hud,-1});
            require(superseded == (draw && world - 1 > lastWorld), "unseen world accounting");
            if (t >= ticks) {
                dropped += superseded;
                hudOnly += !draw;
            }
        }
        if (t % displayPeriod != phase) continue;
        if (lastWorld) {
            require(pixels[Queue::World][pinned.ref[Queue::World].slot] == pinned.layers.pose &&
                    pixels[Queue::Hud][pinned.ref[Queue::Hud].slot] == pinned.layers.hud,
                    "writer replaced pinned pixels");
            box.Release();
        }
        pinned = box.Take();
        const auto w = pinned.ref[Queue::World], h = pinned.ref[Queue::Hud];
        require(w.serial == std::uint64_t(world) && w.slot >= 0 && w.slot < Queue::Count &&
                pinned.layers.pose == world && pixels[Queue::World][w.slot] == world, "stale world or pose");
        require(h.serial == std::uint64_t(vi + 1) && h.slot >= 0 && h.slot < Queue::Count &&
                pinned.layers.hud == vi + 1 && pixels[Queue::Hud][h.slot] == vi + 1, "stale HUD");
        const int sampledWorld = static_cast<int>(w.serial);
        if (sampledWorld != lastWorld) {
            if (t >= ticks) {
                ++fresh;
                // At 60/90, new worlds must be spaced one or two display
                // ticks apart. At 60/120 the interval is exactly two.
                const int gap = (t - lastFresh) / displayPeriod;
                require(gap >= std::max(1, displayRate / worldRate) &&
                        gap <= (displayRate + worldRate - 1) / worldRate, "uneven sample gap");
            }
            lastFresh = t;
        } else if (t >= ticks) ++held;
        lastWorld = sampledWorld;
    }
    box.Release();
    require(fresh == std::min(worldRate,displayRate) && fresh + held == displayRate &&
            fresh + dropped == worldRate && hudOnly == viRate - worldRate, "cycle totals");
}
}

int main() {
    for (int hz : {90,120}) {
        // Every relative phase, including simultaneous producer/display ticks.
        for (int phase = 0; phase < ticks / hz; ++phase) {
            schedule(60, hz, 1, phase);
            schedule(60, hz, 2, phase);  // 30 new worlds + 30 HUD-only publications
            schedule(180, hz, 1, phase); // faster producer, latest world wins
            schedule(240, hz, 2, phase); // HUD update can arrive before the world is taken
        }
    }
    std::cout << "Async exchange PASS (logical ticks): 60 input, 90/120 display, "
                 "HUD-only updates, held worlds, oversupply and pinned slots\n";
}
