#pragma once
#include <cstdint>
#include "../3rdParty/mupen64plus-video-GLideN64/src/Graphics/OpenGLContext/RMGXRCameraModes.h"

namespace rmgxr::paper_tabletop {

// The dialogue adapter reads the US release's event and message layout.
constexpr bool Supported(std::uint32_t crc1, std::uint32_t crc2) {
    return crc1 == 0x65eee53aU && crc2 == 0xed7d733cU;
}

constexpr bool Enabled(int mode, bool supported) {
    return supported && IsTabletop(mode);
}

} // namespace rmgxr::paper_tabletop
