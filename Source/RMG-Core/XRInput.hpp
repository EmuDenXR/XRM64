#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace rmgxr::input {
// Project back onto the stick gate without changing heading. Rounding two
// axes independently can overshoot the diagonal edge by one unit.
inline void LimitStick(float x, float y, int& outX, int& outY) {
    const float peak = std::max(std::abs(x), std::abs(y));
    const float sum = std::abs(x) + std::abs(y);
    const float scale = std::min(peak > 85.f ? 85.f / peak : 1.f,
                                 sum > 138.f ? 138.f / sum : 1.f);
    outX = std::lround(x * scale);
    outY = std::lround(y * scale);
    if (std::abs(outX) + std::abs(outY) > 138) {
        int& dominant = std::abs(outX) >= std::abs(outY) ? outX : outY;
        dominant -= dominant > 0 ? 1 : -1;
    }
}
}

// One shared bridge in RMG-Core, not a header-local copy in each DLL.
struct CoreXRInputState {
    bool active=false;
    std::uint16_t buttons=0;
    int x=0,y=0;
};
void CoreXRInputSetEnabled(bool enabled);
bool CoreXRInputEnabled();
void CoreXRInputPublish(CoreXRInputState state);
void CoreXRInputClear();
// Player 1 only; returns false for inactive, disabled or stale input.
bool CoreXRInputRead(CoreXRInputState& state);
void CoreXRInputMerge(unsigned control,std::uint32_t& packedKeys);
// Render-thread publication; input reads only a timed CPU snapshot.
void CoreXRInputSetCameraYaw(bool active,float radians);
void CoreXRInputSetCameraBasis(bool active,float xx,float xy,float yx,float yy);
