#pragma once

#include <Config.h>
#include "BlueNoiseTexture.h"
#include <cstdint>

#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#include <emmintrin.h>

namespace rmgxr::blue_noise_16 {

// Transpose [x][y] once so four neighboring pixels share two SSE2 loads.
// Every signed threshold has either a positive or a negative component, never both.
struct alignas(16) FourPixels {
	u8 add[16], sub[16];

	void channel(unsigned i, int delta) {
		add[i] = u8(delta > 0 ? delta : 0);
		sub[i] = u8(delta < 0 ? -delta : 0);
	}
};

struct Pattern {
	FourPixels rows[8][64][16];

	Pattern() {
		for (unsigned phase = 0; phase < 8; ++phase)
			for (unsigned y = 0; y < 64; ++y)
				for (unsigned x = 0; x < 64; ++x) {
					const auto& noise = blueNoiseTex[phase][x][y];
					auto& out = rows[phase][y][x / 4];
					unsigned i = (x & 3) * 4;
					out.channel(i, noise.r);
					out.channel(i + 1, noise.g);
					out.channel(i + 2, noise.b);
					// Saturating alpha + 254 is 254 for zero, 255 otherwise.
					// Its low bit is the original nonzero-alpha test.
					out.channel(i + 3, 254);
				}
	}
};

inline __m128i convert(const u8* src, const FourPixels& noise) {
	const auto raw = _mm_loadu_si128(reinterpret_cast<const __m128i*>(src));
	const auto plus = _mm_load_si128(reinterpret_cast<const __m128i*>(noise.add));
	const auto minus = _mm_load_si128(reinterpret_cast<const __m128i*>(noise.sub));
	const auto c = _mm_subs_epu8(_mm_adds_epu8(raw, plus), minus);
	// Place RGBA5551 in the upper half of each little-endian 32-bit lane.
	const auto r = _mm_and_si128(_mm_slli_epi32(c, 24), _mm_set1_epi32(-134217728)); // 0xf8000000
	const auto g = _mm_and_si128(_mm_slli_epi32(c, 11), _mm_set1_epi32(0x07c00000));
	const auto b = _mm_and_si128(_mm_srli_epi32(c, 2), _mm_set1_epi32(0x003e0000));
	const auto a = _mm_and_si128(_mm_srli_epi32(c, 8), _mm_set1_epi32(0x00010000));
	const auto rgba = _mm_or_si128(_mm_or_si128(r, g), _mm_or_si128(b, a));
	// Sign-extension makes packs_epi32 lossless, including bit 15. Swap x^1.
	return _mm_shuffle_epi32(_mm_srai_epi32(rgba, 16), _MM_SHUFFLE(2, 3, 0, 1));
}

// Only full, contiguous rows beginning at the image origin. Leave clipping,
// partial pages, odd widths and special conversions to writeToRdram.
inline bool tryCopy(const Config& cfg, const void* source, void* target, u32 width, u32 height,
                    u32 count, u32 start, u32 origin, u32 phase) {
	const auto& emu = cfg.generalEmulation;
	if (!source || !target || !width || !height || (width & 7) || start != origin ||
	    u64(width) * height != count || count > SIZE_MAX / 4 ||
	    emu.rdramImageDitheringMode != Config::bdmBlueNoise ||
	    (emu.enableDitheringPattern && cfg.frameBufferEmulation.nativeResFactor == 1) ||
	    (emu.hacks & hack_paper_mario_subscreen))
		return false;
	const auto srcAddr = reinterpret_cast<std::uintptr_t>(source);
	const auto dstAddr = reinterpret_cast<std::uintptr_t>(target);
	if (srcAddr <= dstAddr ? dstAddr - srcAddr < u64(count) * 4 : srcAddr - dstAddr < u64(count) * 2)
		return false;

	static const Pattern pattern;
	const auto& rows = pattern.rows[phase & 7];
	auto src = static_cast<const u8*>(source);
	auto dst = static_cast<u8*>(target);
	for (u32 y = 0; y < height; ++y) {
		const auto& row = rows[y & 63];
		for (u32 x = 0; x < width; x += 8) {
			const unsigned j = (x & 63) >> 2;
			const auto lo = convert(src, row[j]);
			const auto hi = convert(src + 16, row[j + 1]);
			_mm_storeu_si128(reinterpret_cast<__m128i*>(dst), _mm_packs_epi32(lo, hi));
			src += 32;
			dst += 16;
		}
	}
	return true;
}

} // namespace rmgxr::blue_noise_16
#else
namespace rmgxr::blue_noise_16 {
inline bool tryCopy(const Config&, const void*, void*, u32, u32, u32, u32, u32, u32) {
	return false;
}
}
#endif
