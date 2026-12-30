#pragma once

#include <cstdint>

// Queue sizes are measured in source PCM frames, before SDL device conversion.
// Keep this state private to the producer and reset it with the audio stream.
struct AudioQueue
{
    uint64_t lastDrain, sampleTime, duration, total;
    unsigned reserve;
    int correction;

    void reset()
    {
        *this = {};
        reserve = 32;
    }

    void drained(uint64_t now)
    {
        // One 30 Hz DMA block can consume the entire initial reserve. Leave
        // another VI of margin after a real drain, two for recurring drains.
        reserve = lastDrain && now - lastDrain < 3000 ? 64 : 48;
        lastDrain = now;
        sampleTime = duration = total = 0;
        correction = 0;
    }

    // Both Banjo games split a ~33 ms audio update into a large first
    // block and two short fragments. Starting on just that update leaves
    // no margin for the next device callback. Small, frequent packets keep
    // the normal low-latency startup. Never pause an already running stream.
    void notePacket(unsigned frames, unsigned frequency)
    {
        if (frequency && reserve < 48 && uint64_t(frames) * 1000 >= uint64_t(frequency) * 20)
            reserve = 48;
    }

    unsigned target(unsigned frequency) const
    {
        return static_cast<unsigned>(uint64_t(frequency) * reserve / 1000);
    }

    int observe(uint64_t now, unsigned frames, unsigned frequency)
    {
        // A DMA can arrive in many small fragments on a single emulation
        // tick. Weight by elapsed time so a burst cannot skew the estimate.
        const uint64_t elapsed = now - sampleTime;
        if (elapsed == 0 || frequency == 0)
            return correction;
        sampleTime = now;
        if (elapsed > 100) {
            duration = total = 0;
            return correction;
        }
        total += elapsed * frames;
        duration += elapsed;
        if (duration < 250)
            return correction;

        // Leave a wide neutral band for device callback jitter. Slew by at
        // most 0.1% per quarter second, capped at 0.5% in either direction.
        const auto ms = total * 1000 / (duration * frequency);
        duration = total = 0;
        if (ms < 36 && correction > -5)
            --correction;
        else if (ms > 68 && correction < 5)
            ++correction;
        else if (ms >= 40 && ms <= 64 && correction != 0)
            correction += correction < 0 ? 1 : -1;
        return correction;
    }
};
