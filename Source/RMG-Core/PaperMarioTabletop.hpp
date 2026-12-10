#pragma once
#include <cstdint>

namespace rmgxr::paper_tabletop {

inline constexpr int FixedCamera = 2;
inline constexpr int Mode = 3;

// The dialogue adapter reads the US release's event and message layout.
constexpr bool Supported(std::uint32_t crc1, std::uint32_t crc2) {
    return crc1 == 0x65eee53aU && crc2 == 0xed7d733cU;
}

constexpr int CameraLock(int mode) {
    return mode == Mode ? FixedCamera : mode;
}

constexpr bool Enabled(int mode, bool supported) {
    return supported && mode == Mode;
}

} // namespace rmgxr::paper_tabletop
