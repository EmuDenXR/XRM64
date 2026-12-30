#pragma once

#include <cstdint>
#include <cstring>

// Tooie US sends stereo S16 in a long packet followed by two fragments.
// A few late VIs can empty SDL before the next long packet. Measure the
// source clock across complete bursts. Stretch only under sustained load
// and low queue occupancy. Never carry PCM over a discontinuity.
struct TooieAudio {
    uint64_t start;
    unsigned supplied, shortfall;
    int16_t output[2 * 1152];

    void reset() {
        start = 0;
        supplied = shortfall = 0;
    }

    unsigned process(uint64_t now, unsigned hz, unsigned queued, bool priming,
                     const int16_t* pcm, unsigned frames) {
        if (!pcm || hz < 20000 || hz > 25000 || frames > 900 || (start && (now < start || now-start > 500))) {
            reset();
            return 0;
        }
        if (frames * 1000 < hz * 20) {
            if (start) supplied += frames;
            return 0;
        }
        if (!start) start = now;
        const uint64_t elapsed = now - start;
        if (elapsed >= 165) {
            const uint64_t due = elapsed * hz;
            const uint64_t input = uint64_t(supplied) * 1000;
            // Ignore minor drift and callback jitter. Above 25% shortage
            // don't try to hide a stalled game by repeating entire packets.
            shortfall = input * 100 < due * 97 && input * 4 >= due * 3
                ? unsigned((due - input) * 1000 / input) : 0;
            start = now;
            supplied = 0;
        }
        supplied += frames;
        if (priming || !shortfall || queued * 1000 >= hz * 40) return 0;

        // Waveform-similarity overlap-add. Find a short backward shift
        // close to the measured deficit. Both channels must use the same
        // shift. Leave the packet's two outer boundaries untouched.
        const unsigned window = hz * 5 / 1000;
        const unsigned maxLag = hz * 9 / 1000;
        const unsigned minLag = hz * 2 / 1000;
        // Leave headroom for one fragment arriving on the following VI.
        const unsigned requested = hz * shortfall / 30000 + (queued * 1000 < hz * 20 ? hz * 3 / 1000 : 0);
        const unsigned target = requested < minLag ? minLag : requested > maxLag ? maxLag : requested;
        const unsigned radius = hz * 2 / 1000;
        const unsigned first = target > radius + minLag ? target - radius : minLag;
        const unsigned last = target + radius < maxLag ? target + radius : maxLag;
        const unsigned anchor = (frames - window + last) / 2;
        uint64_t best = UINT64_MAX;
        unsigned lag = target;
        for (unsigned n = first; n <= last; ++n) {
            uint64_t cost = 0;
            for (unsigned j = 0; j < window * 2; ++j) {
                const int diff = int(pcm[2*anchor+j]) - pcm[2*(anchor-n)+j];
                cost += uint64_t(int64_t(diff)*diff);
                if (cost > best) break;
            }
            const int delta = int(n) - int(target);
            // Prefer the target on silence or several equally good periods.
            cost += (cost / (radius*radius*3) + 1) * unsigned(delta*delta);
            if (cost < best) { best = cost; lag = n; }
        }
        std::memcpy(output, pcm, anchor * 2 * sizeof(int16_t));
        for (unsigned j = 0; j < window; ++j) {
            const int t = int(j), end = int(window - 1);
            for (unsigned channel = 0; channel < 2; ++channel) {
                const unsigned k = (anchor+j)*2 + channel;
                output[k] = int16_t((pcm[k]*(end-t) + pcm[k-2*lag]*t) / end);
            }
        }
        const unsigned tail = anchor + window;
        std::memcpy(output + 2*tail, pcm + 2*(tail-lag),
                    (frames + lag - tail) * 2 * sizeof(int16_t));
        return lag;
    }
};
