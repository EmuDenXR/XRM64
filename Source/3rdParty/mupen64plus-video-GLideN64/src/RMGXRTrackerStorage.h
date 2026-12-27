#pragma once
#include <cstddef>
#include <cstdint>
#include <memory>
#include <unordered_set>
#include <vector>

namespace rmgxr::tracker_storage {

// Most elements sample a single texture address and rotate through two or
// three color buffers. Keep exact distinct counts even for unusual streams.
class Addresses {
    std::uint32_t values[3]{};
    unsigned used = 0;
    std::unique_ptr<std::unordered_set<std::uint32_t>> remaining;
public:
    void insert(std::uint32_t value) {
        for (unsigned i = 0; i < used; ++i)
            if (values[i] == value) return;
        if (used < 3) {
            values[used++] = value;
            return;
        }
        if (!remaining) remaining = std::make_unique<std::unordered_set<std::uint32_t>>();
        remaining->insert(value);
    }
    std::size_t size() const { return used + (remaining ? remaining->size() : 0); }
};

// Entries in the session map are never erased during a frame. Rehashing
// keeps pointers valid. Index and pointer must both match after a frame
// boundary since the next frame may reuse any slot for another element.
template<class Global, class Frame>
class FrameRecords {
    struct Slot {
        Global* owner;
        Frame value;
        explicit Slot(Global& g) : owner(&g), value{} {}
    };
    std::vector<Slot> slots;
public:
    void reserve(std::size_t count) { slots.reserve(count); }
    void clear() { slots.clear(); }
    bool empty() const { return slots.empty(); }
    auto begin() const { return slots.begin(); }
    auto end() const { return slots.end(); }

    // A reference is valid only until the next get() or clear().
    template<class Init>
    Frame& get(Global& g, Init init) {
        if (g.frameSlot < slots.size() && slots[g.frameSlot].owner == &g)
            return slots[g.frameSlot].value;
        g.frameSlot = slots.size();
        slots.emplace_back(g);
        init(slots.back().value);
        return slots.back().value;
    }
};

} // namespace rmgxr::tracker_storage
