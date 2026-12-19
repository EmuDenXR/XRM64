#pragma once
#include <array>
#include <cstdint>
#include <mutex>

namespace rmgxr::async_xr {
// A single writer owns a free slot until Publish. The consumer pins a complete
// snapshot until Release. A third slot always exists, even if neither advances.
// Slot access is additionally ordered by shared GL fences in AsyncPresenter.
template<class Metadata>
class Exchange {
public:
    enum { World, Hud, Panel, Planes, Count = 3 };
    struct Ref { int slot=-1; std::uint64_t serial=0; };
    struct Snapshot {
        Metadata layers{};
        std::array<Ref,Planes> ref{};
    };
private:
    std::mutex lock;
    Snapshot published{}, reading{};
    std::uint64_t seenWorld=0;
public:
    int Free(int plane) {
        std::lock_guard<std::mutex> guard(lock);
        for (int i=0; i<Count; ++i)
            if (published.ref[plane].slot!=i && reading.ref[plane].slot!=i) return i;
        return -1;
    }
    // A negative index keeps the previous pixels, including when a held VI
    // arrives before the consumer has presented the preceding fresh draw.
    bool Publish(const Metadata& layers,const std::array<int,Planes>& updated) {
        std::lock_guard<std::mutex> guard(lock);
        const bool superseded=updated[World]>=0 && published.ref[World].serial>seenWorld;
        for (int p=0;p<Planes;++p) if (updated[p]>=0) {
            auto& r=published.ref[p];
            r.slot=updated[p];++r.serial;
        }
        published.layers=layers;
        return superseded;
    }
    Snapshot Take() {
        std::lock_guard<std::mutex> guard(lock);
        reading=published;
        seenWorld=published.ref[World].serial;
        return reading;
    }
    void Release() {
        std::lock_guard<std::mutex> guard(lock);
        reading=Snapshot{};
    }
    void Reset() {
        std::lock_guard<std::mutex> guard(lock);
        published=reading=Snapshot{};
        seenWorld=0;
    }
};
}
