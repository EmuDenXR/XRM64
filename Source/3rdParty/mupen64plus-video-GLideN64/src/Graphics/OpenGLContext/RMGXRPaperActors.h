#pragma once
#include "RMGXRNativeEyeCull.h"
#include "RMGXRPaperTabletopHide.h"
#include <cstdint>

namespace rmgxr::paper_tabletop {

// Paper Mario keeps drawing some actors after their scripted exit. The new
// tabletop view can see them even though they have left the game camera.
// Match sprite and shadow materials, not textures, draw order or room IDs.
inline bool OffstageActor(std::uint64_t mode, std::uint64_t mux, unsigned geometry,
                          float heightAbovePlayer,
                          const eye_cull::Batch* batch = eye_cull::current,
                          const MailCarrier* carrier = nullptr, const float* translation = nullptr)
{
    const bool sprite = mode == 0x8acff00551238ULL && mux == 0x38fffffffffcf279ULL && geometry == 0x200005;
    const bool shadow = mode == 0x82cff00504f50ULL && mux == 0x38ffb3ffff2fffffULL && geometry == 5;
    if ((!sprite && !shadow) || !batch || !batch->vertices || batch->mode != 4 || batch->references != 6 ||
        (batch->indices && batch->indexType != 0x1401 && batch->indexType != 0x1403)) return false;

    // Match the carrier as a whole. Neither the original clip plane nor
    // the distance from Mario distinguishes actual flight from waiting.
    if (carrier && carrier->Matches(shadow, translation)) return carrier->parked;

    // Keep actors around Mario's elevation even if perspective pushes them
    // far off screen. The village exit is over 500 units above Mario and
    // unused NPCs are below the ground at -1000. Use relative height here
    // so maps with elevated floors keep their residents.
    if (!std::isfinite(heightAbovePlayer) || std::abs(heightAbovePlayer) < 200.f) return false;
    // Also require the entire quad beyond the corresponding original clip
    // plane, with a quarter screen of overscan. Do not test the headset view.
    const float direction = heightAbovePlayer > 0.f ? 1.f : -1.f;
    for (unsigned i = 0; i < batch->references; ++i) {
        const unsigned index = !batch->indices ? i : batch->indexType == 0x1401
            ? static_cast<const unsigned char*>(batch->indices)[i]
            : static_cast<const unsigned short*>(batch->indices)[i];
        if (index >= batch->count) return false;
        const auto& v = batch->vertices[index];
        if (v.modify || !std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.z) ||
            !std::isfinite(v.w) || v.w <= 0.f) return false;
        if (direction * v.y <= 1.5f * v.w) return false;
    }
    return true;
}

} // namespace rmgxr::paper_tabletop
