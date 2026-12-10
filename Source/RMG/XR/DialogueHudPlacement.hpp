#pragma once
#include "WorldRotation.hpp"

namespace rmgxr::dialogue_hud {

inline bool Place(const XrPosef& world, float metresPerUnit,
                  const std::array<float,3>& speaker, const std::array<float,2>& tail,
                  float widthToDistance, const XrVector3f& head,
                  XrPosef& plane, XrExtent2Df& size) {
    if (!std::isfinite(metresPerUnit) || metresPerUnit <= 0 ||
        !std::isfinite(widthToDistance) || widthToDistance <= 0)
        return false;
    const XrVector3f point{speaker[0]*metresPerUnit, speaker[1]*metresPerUnit, speaker[2]*metresPerUnit};
    const float width = std::hypot(point.x, point.y, point.z) * widthToDistance;
    if (!std::isfinite(width) || width <= 0) return false;
    const float height = width * .75f;

    // Place the tail at the speaker in the same coordinates used by both
    // world eyes, while keeping the original texture and its proportions.
    const auto roomFromWorld = projection::PoseMatrix(world);
    const XrVector3f anchor{
        roomFromWorld[0]*point.x + roomFromWorld[4]*point.y + roomFromWorld[8]*point.z + roomFromWorld[12],
        roomFromWorld[1]*point.x + roomFromWorld[5]*point.y + roomFromWorld[9]*point.z + roomFromWorld[13],
        roomFromWorld[2]*point.x + roomFromWorld[6]*point.y + roomFromWorld[10]*point.z + roomFromWorld[14]};
    const XrVector3f eye{head.x-anchor.x, head.y-anchor.y, head.z-anchor.z};
    if(eye.x*eye.x+eye.y*eye.y+eye.z*eye.z<1e-6f) return false;
    // Keep the text level in the room even when the tabletop itself is tilted.
    // The direction to the viewer determines yaw and pitch, with zero roll.
    const float horizontal=std::hypot(eye.x,eye.z);
    const float yaw=std::atan2(eye.x,eye.z)*.5f, pitch=-std::atan2(eye.y,horizontal)*.5f;
    const XrQuaternionf facing=projection::QuaternionProduct(
        {0,std::sin(yaw),0,std::cos(yaw)}, {std::sin(pitch),0,0,std::cos(pitch)});
    // Keep the gap in game units. HUD scaling only moves artwork around the tail.
    const float clearance=12.f*metresPerUnit;
    const XrVector3f centre{-tail[0]*width*.5f,clearance-tail[1]*height*.5f,0};
    const auto room = projection::PoseMatrix({facing,anchor});
    const XrVector3f position{
        room[0]*centre.x + room[4]*centre.y + room[8]*centre.z + room[12],
        room[1]*centre.x + room[5]*centre.y + room[9]*centre.z + room[13],
        room[2]*centre.x + room[6]*centre.y + room[10]*centre.z + room[14]};
    if (!std::isfinite(position.x) || !std::isfinite(position.y) || !std::isfinite(position.z))
        return false;

    plane = {facing, position};
    size = {width, height};
    return true;
}

}
