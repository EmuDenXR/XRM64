#pragma once

namespace rmgxr::camera_lock {
// Persisted in GameCameraLock and passed through the direct-eye bridge.
// 0–2 are normal, rotation lock and full lock. 3 is Paper Mario Tabletop.
inline constexpr int FollowYaw = 4;
}
