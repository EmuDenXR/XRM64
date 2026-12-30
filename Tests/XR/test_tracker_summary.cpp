#include "../../Source/3rdParty/mupen64plus-video-GLideN64/src/RMGXRTrackerSummary.h"
#include <algorithm>
#include <cassert>
#include <random>
#include <unordered_map>
#include <vector>

struct Record;
using Summary = rmgxr::tracker_storage::Summary<Record, 10>;
struct Record {
    std::uint64_t elementId, pipelineId, materialId, draws;
    std::uint32_t framesSeen, lastSeenFrame;
    std::array<std::uint32_t, 5> classVotes;
    Summary::Slot summarySlot;
};
using Session = std::unordered_map<std::uint64_t, Record>;

// Independent reference for the previous full-map scan and partial sort.
static void check(const Session& session, const Summary& summary)
{
    std::array<std::uint32_t, 5> counts{};
    std::unordered_set<std::uint64_t> pipelines, materials;
    std::vector<const Record*> best;
    best.reserve(session.size());
    for (const auto& pair : session) {
        const auto& r = pair.second;
        const auto& votes = r.classVotes;
        auto winner = std::max_element(votes.begin(), votes.end()) - votes.begin();
        ++counts[winner];
        assert(r.summarySlot.winner == winner);
        pipelines.insert(r.pipelineId);
        materials.insert(r.materialId);
        best.push_back(&r);
    }
    const auto n = std::min<std::size_t>(10, best.size());
    std::partial_sort(best.begin(), best.begin() + n, best.end(),
        [](const Record* a, const Record* b) {
            if (a->framesSeen != b->framesSeen) return a->framesSeen > b->framesSeen;
            if (a->draws != b->draws) return a->draws > b->draws;
            return a->elementId < b->elementId;
        });
    assert(counts == summary.classCounts && pipelines.size() == summary.pipelineIds.size());
    for (auto id : pipelines) assert(summary.pipelineIds.forId(id).count(id) == 1);
    assert(materials.size() == summary.materialIds.size() && summary.count == n);
    for (auto id : materials) assert(summary.materialIds.forId(id).count(id) == 1);
    for (std::size_t i = 0; i < best.size(); ++i) {
        if (i < n) assert(best[i] == summary.candidates[i]);
        assert(best[i]->summarySlot.rank == std::min(i, n));
    }
}

static void checkCrowdedSession()
{
    using namespace rmgxr::tracker_storage;
    struct Tile { std::uint32_t address{}, fields[15]{}; std::uint16_t width{}, height{}; };
    struct State {
        unsigned kind{}, textureImageAddress{}, textureImageFormat{}, textureImageSize{}, textureImageWidth{};
        Tile tiles[2]{};
        unsigned colourImageAddress{}, depthImageAddress{};
    };
    struct Entry { State state; std::uint64_t pipelineId{}, elementId{}; };
    IdTables<std::unordered_map<std::uint64_t, Entry>> records;
    TriangleCache<Entry> cache;
    std::uint64_t pipeline = 17;
    State state{};
    unsigned lookups = 0;
    auto resolve = [&]() -> Entry* {
        return &cache.resolve(pipeline, state, [&]() -> Entry& {
            const auto id = ++lookups;
            return records.forId(id).try_emplace(id, Entry{state,pipeline,id}).first->second;
        });
    };
    Entry* first = resolve();
    // Session-table growth must preserve references held by the frame,
    // summary and material cache, including rehash of the first partition.
    for (std::uint64_t id = 1000; id < 101000; ++id)
        records.forId(id).try_emplace(id, Entry{state, pipeline, id});
    assert(records.size() == 100001);
    for (const auto& part : records.parts()) assert(part.size() < 1600);
    for (std::uint64_t id = 1000; id < 101000; ++id)
        assert(records.forId(id).at(id).elementId == id);
    for (unsigned i=0; i<1000; ++i) {
        state.colourImageAddress = i%3;
        state.depthImageAddress = i%2;
        assert(resolve() == first);
    }
    assert(lookups == 1 && first == &records.forId(1).at(1));
    auto miss = [&]{
        const auto before = lookups;
        auto* current = resolve();
        assert(resolve() == current && lookups == before+1);
    };
    // Colliding hints may not conflate any material or pipeline input.
    pipeline += 128; miss();
    state.textureImageAddress += 1024; miss();
    ++state.textureImageSize; miss();
    ++state.textureImageFormat; miss();
    ++state.textureImageWidth; miss();
    for (auto& tile : state.tiles) {
        ++tile.address; miss();
        for (auto& field : tile.fields) { ++field; miss(); }
        ++tile.width; miss(); ++tile.height; miss();
    }
    cache.clear();
    records.clear();
    assert(records.size()==0);
    miss();
}

int main()
{
    checkCrowdedSession();
    Summary summary;
    Session session;
    auto merge = [&](unsigned id, unsigned vote, unsigned draws) {
        auto& record = session[id];
        record.elementId = id;
        record.pipelineId = id % 12;
        record.materialId = id / 2;
        record.draws += draws;
        ++record.framesSeen;
        summary.merge(record, vote);
    };

    check(session, summary);
    for (unsigned id = 25; id-- > 0;) {
        merge(id, 4, 1);
        check(session, summary); // score ties, cut-off, rehash
    }
    merge(22, 1, 2);
    merge(23, 3, 3);
    check(session, summary);
    merge(22, 4, 1);
    check(session, summary); // old winners lose and regain a tied vote
    std::mt19937 rng(42);
    for (unsigned frame = 1; frame <= 601; ++frame) {
        for (int i = 0; i < 100; ++i)
            merge(rng() % 2000, rng() % 5, 1 + rng() % 1000);
        if (frame % 30 == 0) check(session, summary);
    }
    check(session, summary); // final, off-interval report
    // A very long session must not force a scan over historic records on
    // each candidate refresh. Retain age 120, expire 121, re-admit on sight.
    summary.expire(120);
    assert(summary.recent.size() == session.size());
    session.at(22).lastSeenFrame = 1;
    summary.expire(121);
    assert(summary.recent.size() == 1 && summary.recent.front() == &session.at(22));
    session.at(23).lastSeenFrame = 122;
    merge(23, 4, 1);
    merge(23, 4, 1);
    summary.expire(122);
    assert(summary.recent.size() == 1 && summary.recent.front() == &session.at(23));
    check(session, summary);
    summary.clear();
    assert(summary.recent.empty());
    session.clear();
    check(session, summary);
    merge(22, 2, 4);
    check(session, summary);
    return 0;
}
