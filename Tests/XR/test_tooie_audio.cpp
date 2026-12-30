#include "../../Source/RMG-Audio/TooieAudio.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>

int main()
{
    TooieAudio audio{};
    // Stereo periodic test signal with a known 80-sample period. Both
    // channels must use the same overlap even across opposite polarities.
    std::array<int16_t, 1800> samples{};
    for (unsigned i=0; i<900; ++i) {
        samples[2*i] = int16_t(int(i%80)*700 - 27000);
        samples[2*i+1] = int16_t(-samples[2*i]);
    }
    const auto source = samples;
    uint64_t now = 100;
    auto burst = [&](unsigned ms, unsigned queued, bool priming = false) {
        const unsigned n = audio.process(now, 22047, queued, priming, samples.data(), 598);
        assert(!audio.process(now, 22047, queued, priming, samples.data(), 22));
        assert(!audio.process(now+1, 22047, queued, priming, samples.data(), 116));
        now += ms;
        return n;
    };
    for (int i=0;i<120;++i)
        assert(!burst(i%3 ? 33 : 34, 200)); // low queue alone is insufficient
    unsigned extended=0;
    for (int i=0;i<120;++i) {
        const unsigned n = burst(38, 440);
        if (!n) continue;
        ++extended;
        assert(n==80 || n==160);
        assert(std::memcmp(audio.output, source.data(), (598+n)*4)==0);
        assert(samples==source);
    }
    assert(extended>110);
    assert(!burst(38, 900));  // already buffered
    assert(!burst(38, 0, true)); // never pad a priming stream
    for (int i=0;i<12;++i) burst(33,200);
    assert(!burst(33,200));
    for (int i=0;i<12;++i) burst(60,200);
    assert(!burst(60,200)); // extreme stalls cannot be hidden
    audio.reset();
    assert(!burst(38,200));
    assert(!audio.process(now,22047,10,false,nullptr,600));
    assert(!audio.process(now,22047,10,false,samples.data(),901));
    assert(!audio.process(now,48000,10,false,samples.data(),600));

    // Bounds and saturation at the supported rates and packet limits.
    for (unsigned hz : {20000U,22047U,25000U}) {
        for (unsigned size : {hz/50+1U,900U}) {
            for (unsigned i=0; i<size*2; ++i)
                samples[i] = i%3 ? INT16_MIN : INT16_MAX;
            audio.reset();
            audio.shortfall=300;
            const unsigned n=audio.process(101,hz,40,false,samples.data(),size);
            assert(n && n<=hz*9/1000 && size+n<=1152);
            assert(!std::memcmp(audio.output,samples.data(),4));
            assert(!std::memcmp(audio.output+2*(size+n-1),samples.data()+2*(size-1),4));
        }
    }
    std::puts("Tooie stereo overlap, timing recovery, priming and bypass PASS");
}
