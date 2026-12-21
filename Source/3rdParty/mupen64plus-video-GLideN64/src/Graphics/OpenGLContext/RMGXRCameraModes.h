#pragma once

namespace rmgxr::camera_lock {
// Persisted in GameCameraLock and passed through the direct-eye bridge.
// 0–2 are normal, rotation lock and full lock.
inline constexpr int FollowYaw = 4;
}

namespace rmgxr::tabletop {
inline constexpr int FixedCamera = 2;
inline constexpr int Mode = 3;
inline constexpr int Hybrid = 5;

constexpr bool IsTabletop(int mode) {
    return mode == Mode || mode == Hybrid;
}

constexpr int CameraLock(int mode) {
    return IsTabletop(mode) ? FixedCamera : mode;
}
}

// The Paper Mario adapter uses the same persisted ids and supplies its
// own shot detection and stage geometry only for the supported revision.
namespace rmgxr::paper_tabletop {
using tabletop::FixedCamera;
using tabletop::Mode;
using tabletop::Hybrid;
using tabletop::IsTabletop;
using tabletop::CameraLock;
}
