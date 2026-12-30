#pragma once
#include "DirectEyeProjection.hpp"

namespace rmgxr::async_xr {
// Map a ray in the previous OpenGL eye image into the current eye.
// Only rotation is known without per-pixel depth. OpenXR already timewarps
// this component using the pose of whichever real image we submit.
inline bool MotionRotation(const XrPosef& oldPose,const XrPosef& newPose,
                           const XrFovf& fov,std::array<float,9>& map){
    using namespace rmgxr::projection;
    const float l=std::tan(fov.angleLeft),d=std::tan(fov.angleDown);
    const float w=std::tan(fov.angleRight)-l,h=std::tan(fov.angleUp)-d;
    auto a=oldPose,b=newPose;
    if(!(w>1e-5f&&h>1e-5f)||!std::isfinite(w)||!std::isfinite(h)||
       !Normalize(a.orientation)||!Normalize(b.orientation))return false;
    const auto r=Multiply(InversePose(b),PoseMatrix(a));
    // Column-major homography. Input is (u,v,1), eye ray is
    // (l+u*w,d+v*h,-1). Project through the same asymmetric FOV.
    for(int i=0;i<3;++i){
        const float x=i==0?w:(i==2?l:0.f),y=i==1?h:(i==2?d:0.f),z=i==2?-1.f:0.f;
        const float depth=-(r[2]*x+r[6]*y+r[10]*z);
        map[3*i]=(r[0]*x+r[4]*y+r[8]*z-l*depth)/w;
        map[3*i+1]=(r[1]*x+r[5]*y+r[9]*z-d*depth)/h;
        map[3*i+2]=depth;
    }
    return true;
}

struct MotionRotationPair {
    std::array<float,9> forward,reverse;
    std::array<float,4> lens; // principal point in UV and tangent spans
};
// The resolve shader samples either endpoint. Compute both directions
// once per pair so it can compare the same ray without a per-pixel inverse.
inline bool MotionRotation(const XrPosef& oldPose,const XrPosef& newPose,
                           const XrFovf& fov,MotionRotationPair& maps){
    if(!MotionRotation(oldPose,newPose,fov,maps.forward) ||
       !MotionRotation(newPose,oldPose,fov,maps.reverse))return false;
    const float l=std::tan(fov.angleLeft),d=std::tan(fov.angleDown);
    const float w=std::tan(fov.angleRight)-l,h=std::tan(fov.angleUp)-d;
    maps.lens={-l/w,-d/h,w,h};
    return true;
}
}
