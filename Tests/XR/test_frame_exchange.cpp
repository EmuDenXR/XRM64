#include "XRFrameExchange.hpp"
#include <atomic>
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <thread>

namespace {
using Serial = std::uint64_t;
struct Metadata { Serial tick = 0; };
using Queue = rmgxr::async_xr::Exchange<Metadata>;
using Slots = std::array<int, Queue::Planes>;

// Keep checks and operations active in builds with NDEBUG.
void check(bool ok, int line) {
    if (!ok) {
        std::cerr << "Frame exchange failure at line " << line << '\n';
        std::abort();
    }
}
#define CHECK(expr) check((expr), __LINE__)

void empty(Queue& q) {
    const auto snap = q.Take();
    CHECK(snap.layers.tick == 0);
    for (auto ref : snap.ref) CHECK(ref.slot == -1 && ref.serial == 0);
    q.Release();
}

void retention() {
    Queue q;
    empty(q);
    const Slots first{q.Free(Queue::World), q.Free(Queue::Hud), q.Free(Queue::Panel)};
    CHECK(!q.Publish({1}, first));
    CHECK(!q.Publish({2}, {-1, -1, -1}));
    const auto pinned = q.Take();
    CHECK(pinned.layers.tick == 2);
    for (int p = 0; p < Queue::Planes; ++p) {
        CHECK(pinned.ref[p].serial == 1 && pinned.ref[p].slot == first[p]);
    }

    // Hold one reader across three publications. Each layer retires independently.
    const int w = q.Free(Queue::World);
    CHECK(w >= 0 && w != first[Queue::World]);
    CHECK(!q.Publish({3}, {w, -1, -1}));
    const int h = q.Free(Queue::Hud);
    CHECK(h >= 0 && h != first[Queue::Hud]);
    CHECK(!q.Publish({4}, {-1, h, -1}));
    const int newest = q.Free(Queue::World);
    CHECK(newest >= 0 && newest != w && newest != first[Queue::World]);
    CHECK(q.Publish({5}, {newest, -1, -1})); // world 2 was never taken
    CHECK(q.Free(Queue::World) == w);
    q.Release();

    const auto next = q.Take();
    CHECK(next.layers.tick == 5);
    CHECK(next.ref[Queue::World].serial == 3 && next.ref[Queue::World].slot == newest);
    CHECK(next.ref[Queue::Hud].serial == 2 && next.ref[Queue::Hud].slot == h);
    CHECK(next.ref[Queue::Panel].serial == 1 && next.ref[Queue::Panel].slot == first[Queue::Panel]);
    q.Release();
    CHECK(q.Free(Queue::World) == first[Queue::World]); // first-fit reuse after release
    q.Reset();
    empty(q);
    CHECK(!q.Publish({6}, {q.Free(Queue::World), -1, -1}));
    CHECK(q.Publish({7}, {q.Free(Queue::World), -1, -1})); // seenWorld reset, too
    q.Reset();
    empty(q);
}

// One second on a 180 Hz logical clock. A 60 Hz source must never wait for
// the consumer. The original game can generate 30 or 60 new pairs per second.
void schedule(int xrHz, int freshEvery) {
    Queue q;
    int vi = 0, submitted = 0, missed = 0, fresh = 0, held = 0, blank = 0;
    Serial last = 0;
    for (int time = 1; time <= 180; ++time) {
        if (time % 3 == 0) {
            const int slot = vi % freshEvery == 0 ? q.Free(Queue::World) : -1;
            ++vi;
            missed += q.Publish({Serial(vi)}, {slot, -1, -1});
        }
        if (time % (180 / xrHz) == 0) {
            const auto snap = q.Take();
            ++submitted;
            const auto world = snap.ref[Queue::World];
            CHECK(snap.layers.tick == Serial(vi));
            CHECK(world.serial == Serial((vi + freshEvery - 1) / freshEvery));
            if (!world.serial) ++blank;
            else if (world.serial == last) ++held;
            else ++fresh;
            last = world.serial;
            q.Release();
        }
    }
    CHECK(vi == 60 && submitted == xrHz);
    CHECK(blank == (xrHz == 90 ? 1 : 0));
    CHECK(missed == (xrHz == 45 && freshEvery == 1 ? 15 : 0));
    CHECK(fresh + missed == 60 / freshEvery);
    CHECK(held == xrHz - fresh - blank);
}

void concurrent() {
    Queue q;
    // Use atomic pixel stand-ins so an accidental slot collision is observable
    // without making the test itself a data race. GL fences are out of scope.
    struct Pair { std::atomic<Serial> left{0}, right{0}; };
    Pair pixels[Queue::Planes][Queue::Count];
    constexpr Serial intervals[] = {2, 3, 5};
    constexpr Serial total = 50001;
    std::atomic<int> stage{0};
    Serial superseded = 0;
    std::thread producer([&] {
        for (Serial t = 1; t <= total; ++t) {
            Slots slots{-1, -1, -1};
            for (int p = 0; p < Queue::Planes; ++p) {
                if ((t - 1) % intervals[p]) continue;
                slots[p] = q.Free(p);
                CHECK(slots[p] >= 0 && slots[p] < Queue::Count);
                auto& pair = pixels[p][slots[p]];
                pair.left.store(t, std::memory_order_relaxed);
                if (!(t % 127)) std::this_thread::yield();
                pair.right.store(t, std::memory_order_relaxed);
            }
            superseded += q.Publish({t}, slots);
            if (t == 1) {
                stage.store(1);
                while (stage.load() < 2) std::this_thread::yield();
            } else if (t == 64) {
                stage.store(3);
                while (stage.load() < 4) std::this_thread::yield();
            }
        }
        stage.store(5);
    });
    Serial previous = 0, seen = 0, delivered = 0;
    auto inspect = [&](const Queue::Snapshot& snap) {
        const Serial t = snap.layers.tick;
        CHECK(t >= previous && t <= total && t > 0);
        previous = t;
        for (int p = 0; p < Queue::Planes; ++p) {
            const auto ref = snap.ref[p];
            CHECK(ref.serial == 1 + (t - 1) / intervals[p]);
            CHECK(ref.slot >= 0 && ref.slot < Queue::Count);
            const auto& pair = pixels[p][ref.slot];
            const Serial expected = t - (t - 1) % intervals[p];
            CHECK(pair.left.load(std::memory_order_relaxed) == expected);
            CHECK(pair.right.load(std::memory_order_relaxed) == expected);
        }
        const Serial world = snap.ref[Queue::World].serial;
        if (world != seen) ++delivered;
        seen = world;
    };
    while (stage.load() < 1) std::this_thread::yield();
    const auto pinned = q.Take();
    stage.store(2);
    while (stage.load() < 3) std::this_thread::yield();
    inspect(pinned); // inspected after 63 more publishes while pinned
    q.Release();
    stage.store(4);
    while (stage.load() < 5) {
        const auto snap = q.Take();
        inspect(snap);
        q.Release();
    }
    producer.join();
    inspect(q.Take());
    q.Release();
    CHECK(previous == total);
    CHECK(superseded >= 30 && delivered + superseded == 1 + (total - 1) / intervals[0]);
}
}

int main() {
    retention();
    for (int hz : {45, 60, 90}) for (int step : {1, 2}) schedule(hz, step);
    concurrent();
    std::cout << "Frame exchange PASS: 45/60/90 Hz, held layers, slot reuse, reset, concurrent snapshots and overwrite accounting\n";
}
