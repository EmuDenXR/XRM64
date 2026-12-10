#pragma once

#include <cstdint>

// 0.7A.8-R2 result produced synchronously on GLideN64's owning OpenGL thread.
// The probe performs no draw, clear, framebuffer bind, viewport, shader,
// texture, buffer, or vertex-array change. It temporarily toggles only the
// depth-write mask, restores it immediately, and verifies the restored value.
struct RMGXRRenderThreadProbeResult
{
    std::uint32_t structSize = sizeof(RMGXRRenderThreadProbeResult);
    std::uint32_t success = 0;
    std::uint32_t usedCommandQueue = 0;
    std::uint32_t glContextValid = 0;

    std::uint32_t stateRoundTripAttempted = 0;
    std::uint32_t stateRestored = 0;
    std::uint32_t depthMaskBefore = 0;
    std::uint32_t depthMaskAfter = 0;

    std::uint64_t sequence = 0;
    std::uint64_t callerThreadIdHash = 0;
    std::uint64_t executionThreadIdHash = 0;

    std::int32_t currentProgram = -1;
    std::int32_t drawFramebuffer = -1;
    char glVersion[128]{};
};
