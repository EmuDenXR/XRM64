#pragma once
#include <array>
#include <cassert>
#include <cmath>
// These offscreen fixtures don't start a ROM or a dialogue tracker. Check
// the source mapping at the production observer boundary during HUD draws.
inline void ObservePaperDialogueHud(const std::array<float,4>& source) {
    for (float value : source) assert(std::isfinite(value));
}
#include "NativeHudDraw.inl"
