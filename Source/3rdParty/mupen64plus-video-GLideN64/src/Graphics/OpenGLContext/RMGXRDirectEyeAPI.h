#pragma once

inline constexpr int RMGXR_MENU_PRESENTATION_OPAQUE_CARD = 3;
inline constexpr int RMGXR_MENU_PRESENTATION_START_SCREEN = 4;
#include <cstdint>
#include "RMGXRMixedReality.h"
// Plain, versioned ABI. Called synchronously on the GLideN64 render thread.
// Runtime color textures and host FBOs are borrowed until the frame boundary.
constexpr std::uint32_t RMGXR_DIRECT_EYE_ABI = 0x01110004U;
struct RMGXRDirectEyeFrame {
    std::uint32_t size = sizeof(RMGXRDirectEyeFrame);
    std::uint32_t version = RMGXR_DIRECT_EYE_ABI;
    std::uint32_t framebuffer[2]{};
    std::uint32_t width = 0, height = 0;
    std::uint64_t serial = 0;
    float clipFromPlane[2][16]{};
    std::uint32_t nativeCamera = 0;
    float clipFromGameView[2][16]{};
    float headPositionGame[3]{};
    std::uint32_t requestHud=0,hudFramebuffer=0,hudWidth=0,hudHeight=0;
    std::uint32_t backgroundScreen=0;
    float clipFromBackground[2][16]{};
    std::uint32_t backgroundCopies=0;
    float backgroundParallax=1.f;
    std::uint32_t requestStateOnly=0;
    // Visibility flags. Legacy 0/1 affects 3D MR only. Bit 1 opts into hiding native skies.
    std::uint32_t mixedRealityMode=0,mixedRealityHideBackdrop=1;
    std::uint32_t gameCameraLock=0;
    float manualPlaneDistance=2.5f,manualPlaneWidth=2.f,manualGameUnitsPerMetre=100.f;
    std::uint32_t mixedRealityKeyRgb=rmgxr::mixed_reality::DefaultKeyRgb;
    // Stable angular resize relative to default 20m wide, 15m high at 20m.
    // Only used by the exact DK64 rotation-only sky; no eye pose dependence.
    float backgroundAngularScaleX=1.f,backgroundAngularScaleY=1.f;
};
using RMGXRBeginDirectEye = int (*)(void*, RMGXRDirectEyeFrame*);
using RMGXRSetDirectEyeBridge = int (*)(std::uint32_t, void*, RMGXRBeginDirectEye);
using RMGXRGetDirectEyeStats = int (*)(std::uint64_t*, std::uint64_t*, std::uint64_t*);
