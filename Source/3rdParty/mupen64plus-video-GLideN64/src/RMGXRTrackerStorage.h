#pragma once
#include <array>
#include <cstddef>
#include <cstring>
#include <type_traits>
#include <cstdint>
#include <memory>
#include <unordered_set>
#include <vector>

namespace rmgxr::tracker_storage {

// Sessions can accumulate 100k+ elements. Grow one small table at a time
// so a new texture cannot force every previous element through a rehash.
// Node addresses stay stable until clear(), including across table growth.
template<class Table>
class IdTables {
    std::array<Table, 64> tables;
    static std::size_t index(std::uint64_t id) {
        return (id ^ (id >> 32)) & 63u;
    }
public:
    Table& forId(std::uint64_t id) { return tables[index(id)]; }
    const Table& forId(std::uint64_t id) const { return tables[index(id)]; }
    const auto& parts() const { return tables; }
    void clear() { for (auto& part : tables) part.clear(); }
    std::size_t size() const {
        std::size_t total = 0;
        for (const auto& part : tables) total += part.size();
        return total;
    }
};

// Only triangles identify an element by its material alone. Compare all
// makeMaterialId inputs, including both tile descriptors, before skipping
// that calculation and the session lookup. The slot index is just a hint.
template<class Record>
class TriangleCache {
    std::array<Record*, 128> slots{};
public:
    void clear() { slots.fill(nullptr); }

    template<class State, class Lookup>
    Record& resolve(std::uint64_t pipeline, const State& state, Lookup&& lookup) {
        static_assert(std::has_unique_object_representations_v<decltype(state.tiles)>);
        auto& slot = slots[(pipeline ^ (state.textureImageAddress >> 3) ^
                            (state.tiles[0].address >> 6)) % slots.size()];
        if (slot && slot->pipelineId == pipeline) {
            const auto& prev = slot->state;
            if (prev.kind == state.kind &&
                prev.textureImageAddress == state.textureImageAddress &&
                prev.textureImageFormat == state.textureImageFormat &&
                prev.textureImageSize == state.textureImageSize &&
                prev.textureImageWidth == state.textureImageWidth &&
                std::memcmp(prev.tiles, state.tiles, sizeof(state.tiles)) == 0)
                return *slot;
        }
        slot = &lookup();
        return *slot;
    }
};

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
