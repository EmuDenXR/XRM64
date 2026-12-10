#pragma once
#include <cstdint>

namespace rmgxr::readback {
constexpr unsigned CopyCycle = 2;
constexpr unsigned FillCycle = 3;
constexpr bool SoftwareDepthCopyTexture(bool softwareDepth, bool depthImage,
                                       unsigned cycle, unsigned format, unsigned size) {
    return softwareDepth && depthImage && cycle == CopyCycle && format == 0 && size == 2;
}
constexpr unsigned Observe(unsigned mask, unsigned cycle) {
    return mask | (cycle < 4 ? (1u << cycle) : 0x80u);
}
constexpr bool ExactAuxiliaryCopy(bool auxiliary, unsigned mask) {
    constexpr unsigned copy = 1u << CopyCycle;
    constexpr unsigned permitted = copy | (1u << FillCycle);
    return auxiliary && (mask & copy) != 0 && (mask & ~permitted) == 0;
}
constexpr std::uint16_t PackRGBA16(unsigned r, unsigned g, unsigned b, unsigned a) {
    return std::uint16_t(((r >> 3) << 11) | ((g >> 3) << 6) | ((b >> 3) << 1) | (a != 0));
}
}
