// Compare the hot path to the byte-at-a-time rules used by GLideN64.
#include "CRC.h"
#include "convert.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <random>

static u32 reference(u64 seed, const u8 *p, unsigned count)
{
    u32 c = u32(seed);
    for (unsigned i = 0; i < count; ++i) {
        c ^= p[i];
        for (unsigned n = 0; n < 8; ++n)
            c = (c >> 1) ^ ((c & 1) ? 0xedb88320U : 0U);
    }
    return c ^ u32(seed);
}

int main()
{
    CRC_Init();
    std::mt19937 rng(6480);
    std::array<u8, 8192> input{};
    for (auto &b : input) b = u8(rng());
    for (unsigned i = 0; i < 4096; ++i) {
        const unsigned len = i < 128 ? i : rng() % 4097;
        const unsigned src = rng() % 128, dst = rng() % 8192;
        const unsigned mask = i % 3 == 0 ? 2047 : i % 3 == 1 ? 4095 : 0xbef;
        const u64 seed = i & 1 ? ~u64(0) : rng();
        assert(CRC_Calculate(seed, input.data()+src, len) == reference(seed, input.data()+src, len));
        auto expected = input, actual = input;
        for (unsigned n = 0; n < len; ++n)
            expected[(dst+n)&mask] = input[(src+n)^3U];
        UnswapCopyWrap(input.data(), src, actual.data(), dst, mask, len);
        assert(actual == expected);
        std::array<u32,1024> original;
        for (unsigned n=0; n<original.size(); ++n) original[n]=n;
        auto interleaved=original;
        for (unsigned n=0; n<len/8; ++n)
            std::swap(original[(dst+2*n)&1023], original[(dst+2*n+1)&1023]);
        DWordInterleaveWrap(interleaved.data(),dst,1023,len/8);
        assert(interleaved == original);
    }
    std::puts("Texture keys, RDRAM/TMEM transfers and interleave PASS");
}
