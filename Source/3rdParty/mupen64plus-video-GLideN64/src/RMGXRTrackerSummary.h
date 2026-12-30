#pragma once

#include "RMGXRTrackerStorage.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <unordered_set>
#include <algorithm>
#include <vector>

namespace rmgxr::tracker_storage {

// Owners live in the session's node-based map. Rehash does not move them.
// Only the current element changes between calls, and its score only rises.
template<class Record, std::size_t Limit>
struct Summary {
    static_assert(Limit > 0 && Limit < 255);
    static constexpr std::size_t classes = 5;
    struct Slot {
        std::uint8_t winner = classes;
        std::uint8_t rank = Limit;
        bool indexed = false;
    };

    IdTables<std::unordered_set<std::uint64_t>> pipelineIds, materialIds;
    std::array<std::uint32_t, classes> classCounts{};
    std::array<Record*, Limit> candidates{};
    std::size_t count = 0;

    // The live hunter can only select elements seen at least twice and
    // within the last 120 frames. Keep session records intact for exports.
    std::vector<Record*> recent;
    void expire(std::uint32_t now) {
        recent.erase(std::remove_if(recent.begin(), recent.end(), [now](Record* item) {
            if (now < item->lastSeenFrame || now - item->lastSeenFrame <= 120U) return false;
            item->summarySlot.indexed = false;
            return true;
        }), recent.end());
    }

    void clear() {
        pipelineIds.clear();
        materialIds.clear();
        classCounts.fill(0);
        recent.clear();
        candidates.fill(nullptr);
        count = 0;
    }

    static bool ahead(const Record& a, const Record& b) {
        if (a.framesSeen != b.framesSeen) return a.framesSeen > b.framesSeen;
        if (a.draws != b.draws) return a.draws > b.draws;
        return a.elementId < b.elementId;
    }

    // Called once per merged element, never per draw. A single new vote can
    // only change the winner to its own class. Ties favor the lower index.
    void merge(Record& item, std::size_t vote) {
        auto& slot = item.summarySlot;
        if (!slot.indexed && item.framesSeen >= 2) {
            recent.push_back(&item);
            slot.indexed = true;
        }
        const auto votes = ++item.classVotes[vote];
        if (slot.winner == classes) {
            pipelineIds.forId(item.pipelineId).insert(item.pipelineId);
            materialIds.forId(item.materialId).insert(item.materialId);
            slot.winner = static_cast<std::uint8_t>(vote);
            ++classCounts[vote];
        } else if (vote != slot.winner &&
                   (votes > item.classVotes[slot.winner] ||
                    (votes == item.classVotes[slot.winner] && vote < slot.winner))) {
            --classCounts[slot.winner];
            slot.winner = static_cast<std::uint8_t>(vote);
            ++classCounts[vote];
        }

        std::size_t pos = slot.rank;
        if (pos == Limit) {
            if (count == Limit) {
                if (!ahead(item, *candidates.back())) return;
                candidates.back()->summarySlot.rank = Limit;
                pos = Limit - 1;
            } else {
                pos = count++;
            }
        }
        while (pos && ahead(item, *candidates[pos - 1])) {
            candidates[pos] = candidates[pos - 1];
            candidates[pos]->summarySlot.rank = static_cast<std::uint8_t>(pos);
            --pos;
        }
        candidates[pos] = &item;
        slot.rank = static_cast<std::uint8_t>(pos);
    }
};
} // namespace rmgxr::tracker_storage
