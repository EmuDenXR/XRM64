#pragma once
#include "RMGXRCoordinateBanks.h"
#include <cstring>

namespace rmgxr::tooie_puzzle {
inline constexpr std::uint64_t UsRom=0xc2e9aa9a475d70aaULL;
inline constexpr std::uint64_t HandMode=0x0098ac3f0c184270ULL;

// The board and hand share screen coordinates, but Tooie bakes an extra
// scale into the cursor's projection. Their W row norms are 0.5 and 0.09.
// Treating the hand as a new camera puts it over five times too far away.
inline bool NormalizeHand(std::uint64_t rom, const std::uint8_t* ram, unsigned last,
                          camera::Matrix& inverse)
{
    if (rom!=UsRom || !ram || last<0x132dc3) return false;
    constexpr float boardW=.5f, handW=.09f;
    const float reciprocal=-inverse[14];
    if (!(std::abs(reciprocal*handW-1.f)<.01f)) return false;
    // Each Jiggywiggy challenge runs its own background demo. Use its
    // destination instead of hard-coding the first puzzle's map (0xc5).
    // The same locations also occur in gameplay and in attract demos.
    std::uint32_t room,phase,demo,destination;
    std::memcpy(&room,ram+0x132dc0,4);
    std::memcpy(&phase,ram+0x127630,4);
    std::memcpy(&demo,ram+0x127760,4);
    std::memcpy(&destination,ram+0x127764,4);
    const auto map=destination&0xffffU;
    if (phase!=5 || (demo>>24)!=1 || !map || room!=(0x20000U|map)) return false;
    coordinate_banks::ScaleView(inverse,1.f/(boardW*reciprocal));
    return true;
}

// The original game clears just the cursor's depth rectangle before its
// mesh. That source rectangle cannot be scissored into either tracked eye.
// Map the cursor's clip depth into the front half instead, retaining its
// self-occlusion, projected XY, eye separation and head-motion parallax.
inline void Foreground(camera::Matrix& clip)
{
    for (unsigned c=0;c<16;c+=4) clip[c+2]=.5f*(clip[c+2]-clip[c+3]);
}
}
