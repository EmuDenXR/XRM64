#pragma once
#include "NativeCameraProjection.hpp"
namespace XR {
// For movement relative to the live game camera. The player sees the
// locked camera through the rotated world. Express viewer-right in the game's
// control axes and take its perpendicular for forward. Neither depends on
// where the level origin happens to be, nor on the miniature's size.
inline bool CameraRelativeTabletopInput(const std::array<XrView,2>& views, XrPosef world,
    const std::array<float,16>& current, const std::array<float,16>& reference,
    std::array<float,4>& out) {
    using namespace rmgxr::projection;
    XrPosef head{};
    if (!HeadPose(views,head) || !Normalize(world.orientation)) return false;
    const auto visible=Multiply(InversePose(head),Multiply(PoseMatrix(world),reference));
    const float cameraLength=std::hypot(current[0],current[8]);
    const float groundLength=std::hypot(visible[0],visible[8]);
    if (!std::isfinite(cameraLength) || !std::isfinite(groundLength) ||
        cameraLength<.001f || groundLength<.02f) return false;
    const float x=current[0]/cameraLength, z=current[8]/cameraLength;
    const float right=(visible[0]*x+visible[8]*z)/groundLength;
    const float forward=(visible[0]*z-visible[8]*x)/groundLength;
    out={right,-forward,forward,right};
    return true;
}
// Invert the visible ground-plane basis at the authored world origin. The
// center-to-head ray includes translation; quaternion placement includes tilt
// and roll. The Core bridge preserves stick magnitude after this direction map.
inline bool FixedWorldInput(const std::array<XrView,2>&views,const XrPosef&world,float scale,float units,const std::array<float,16>&current,const std::array<float,16>&reference,std::array<float,4>&out){
 using namespace rmgxr::projection;
 XrPosef head;if(!HeadPose(views,head)||!std::isfinite(scale)||!std::isfinite(units)||units<=0||scale<=0)return false;
 const auto wm=PoseMatrix(world),headInverse=InversePose(head);
 const auto rotate=[](const Matrix&m,std::array<float,3>v){return std::array<float,3>{m[0]*v[0]+m[4]*v[1]+m[8]*v[2],m[1]*v[0]+m[5]*v[1]+m[9]*v[2],m[2]*v[0]+m[6]*v[1]+m[10]*v[2]};};
 const auto dot=[](auto a,auto b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];};
 const auto normalize=[&](std::array<float,3>&v){float n=std::sqrt(dot(v,v));if(!std::isfinite(n)||n<1e-5f)return false;for(auto&x:v)x/=n;return true;};
 auto center=rotate(wm,{reference[12]*scale/units,reference[13]*scale/units,reference[14]*scale/units});
 auto centerHead=rotate(headInverse,{center[0]+world.position.x-head.position.x,center[1]+world.position.y-head.position.y,center[2]+world.position.z-head.position.z});const float depth=-centerHead[2];if(!std::isfinite(depth)||depth<.05f)return false;
 std::array<float,3>gameRight{current[0],0,current[8]};if(!normalize(gameRight))return false;std::array<float,3>gameForward{gameRight[2],0,-gameRight[0]};
 auto a=rotate(headInverse,rotate(wm,rotate(reference,gameRight))),b=rotate(headInverse,rotate(wm,rotate(reference,gameForward)));
 const float xx=a[0]+centerHead[0]/depth*a[2],xy=b[0]+centerHead[0]/depth*b[2],yx=a[1]+centerHead[1]/depth*a[2],yy=b[1]+centerHead[1]/depth*b[2],det=xx*yy-xy*yx;
 if(!std::isfinite(det)||std::abs(det)<.02f)return false; // edge-on ground has no stable inverse
 out={yy/det,-xy/det,-yx/det,xx/det};for(float v:out)if(!std::isfinite(v))return false;return true;
}
}
