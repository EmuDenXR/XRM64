#pragma once
#include <cstdint>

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
