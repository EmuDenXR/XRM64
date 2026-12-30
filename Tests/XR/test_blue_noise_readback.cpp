#include "BufferCopy/RMGXRBlueNoise16.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <iostream>

using rmgxr::blue_noise_16::tryCopy;

// Independent scalar RGBA5551 oracle. The texture indexes x before y.
static u16 pack(const u8* pixel, const BlueNoiseItem& noise)
{
    auto quantize = [](int value) { return std::clamp(value, 0, 255) / 8; };
    return u16((quantize(pixel[0] + noise.r) << 11) |
               (quantize(pixel[1] + noise.g) << 6) |
               (quantize(pixel[2] + noise.b) << 1) | (pixel[3] != 0));
}

int main()
{
    Config cfg{};
    cfg.generalEmulation.rdramImageDitheringMode = Config::bdmBlueNoise;
    constexpr u32 width = 72, height = 65, count = width * height;
    std::array<u8, count * 4 + 16> src{};
    std::array<u8, count * 2 + 16> dst{}, expected{};
    constexpr u32 base = 0x123400;
    // Cover both tile seams, phase wrap, and every byte value in each
    // channel at every noise texel. Exercise unaligned loads and stores.
    for (u32 phase = 5; phase < 13; ++phase) {
        for (u32 v = 0; v < 256; ++v) {
            const u32 in = v & 15, out = v >> 4;
            dst.fill(0xa5);
            expected.fill(0xa5);
            for (u32 i = 0; i < count; ++i) {
                auto* pixel = src.data() + in + 4 * i;
                pixel[0] = u8(v + i);
                pixel[1] = u8(3 * v + i / width);
                pixel[2] = u8(255 - v + 5 * i);
                pixel[3] = u8(v ^ i);
                const auto& noise = blueNoiseTex[phase % 8][i % width % 64][i / width % 64];
                const u16 color = pack(pixel, noise);
                const u32 offset = out + 2 * (i ^ 1);
                expected[offset] = u8(color);
                expected[offset + 1] = u8(color >> 8);
            }
            assert(tryCopy(cfg, src.data() + in, dst.data() + out, width, height, count, base, base, phase));
            assert(dst == expected);
        }
    }

    // Ineligible copies must leave the original destination untouched.
    dst.fill(0xa5);
    expected = dst;
    auto reject = [&](u32 w, u32 h, u32 n, u32 offset) {
        assert(!tryCopy(cfg, src.data(), dst.data(), w, h, n, base + offset, base, 0));
        assert(dst == expected);
    };
    reject(8, 2, 16, 2);
    reject(8, 2, 15, 0);
    reject(9, 2, 18, 0);
    reject(0, 2, 0, 0);
    assert(!tryCopy(cfg, dst.data(), dst.data() + 2, 8, 2, 16, base, base, 0));
    cfg.generalEmulation.hacks = hack_paper_mario_subscreen;
    reject(8, 2, 16, 0);
    cfg.generalEmulation.hacks = 0;
    cfg.generalEmulation.enableDitheringPattern = 1;
    cfg.frameBufferEmulation.nativeResFactor = 1;
    reject(8, 2, 16, 0);
    cfg.generalEmulation.enableDitheringPattern = 0;
    for (auto mode : {Config::bdmDisable, Config::bdmBayer, Config::bdmMagicSquare}) {
        cfg.generalEmulation.rdramImageDitheringMode = mode;
        reject(8, 2, 16, 0);
    }
    std::cout << "Blue-noise RGBA5551 readback passed all phases, channels and scalar fallbacks\n";
}
