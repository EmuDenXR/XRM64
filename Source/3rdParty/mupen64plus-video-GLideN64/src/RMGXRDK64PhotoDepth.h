#pragma once
#include <cstdint>
#include <cstring>

namespace rmgxr::dk64_photo {
// Word-swapped plugin memory. RDRAMSize is the last valid byte, not a length.
inline std::uint32_t Word(const std::uint8_t* p, std::uint32_t offset)
{
    std::uint32_t result;
    std::memcpy(&result, p + offset, sizeof(result));
    return result;
}

// DK64 tests visibility under the reticle BEFORE the shutter. Consult the
// current player every display list, without latching buttons or changing
// the user's readback setting across pause, save loads or ROM switches.
inline bool Active(const std::uint8_t* header, const std::uint8_t* ram, std::uint32_t last)
{
    if (!header || !ram || last < 0x7fffffU) return false;
    const auto crc = (std::uint64_t(Word(header, 0x10)) << 32) | Word(header, 0x14);
    const bool pal = crc == 0x11936d8c6f2c4b43ULL;
    if (!pal && crc != 0xec58eabfad7c7169ULL) return false;
    if ((Word(ram, pal ? 0x74fb98 : 0x755318) >> 24) != 6 ||
        (Word(ram, pal ? 0x73ec3c : 0x7444ec) >> 24) != 0) return false;

    const auto player = Word(ram, pal ? 0x7fba6c : 0x7fbb4c);
    if (player < 0x80000000U || player > 0x80800000U - 0x158U || (player & 3U))
        return false;
    const auto offset = player - 0x80000000U;
    const auto actor = Word(ram, offset + 0x58);
    if (actor < 2 || actor > 6) return false;
    const auto action = Word(ram, offset + 0x154) >> 24;
    return action == 4 || action == 5 ||       // Fairy viewfinder, land / underwater
           action == 100 || action == 101;    // Taking the photograph
}
} // namespace rmgxr::dk64_photo
