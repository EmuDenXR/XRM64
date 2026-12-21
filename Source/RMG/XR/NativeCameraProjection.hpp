#pragma once
#include "DirectEyeProjection.hpp"
#include "WorldRotation.hpp"
namespace rmgxr::projection {
inline bool HeadPose(const std::array<XrView,2>& views,XrPosef& head){
    auto a=views[0].pose.orientation,b=views[1].pose.orientation;
    if(!Normalize(a)||!Normalize(b))return false;
    const float sign=a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w<0?-1.f:1.f;
    head.orientation={a.x+sign*b.x,a.y+sign*b.y,a.z+sign*b.z,a.w+sign*b.w};
    if(!Normalize(head.orientation))return false;
    head.position={(views[0].pose.position.x+views[1].pose.position.x)*.5f,
                   (views[0].pose.position.y+views[1].pose.position.y)*.5f,
                   (views[0].pose.position.z+views[1].pose.position.z)*.5f};
    return std::isfinite(head.position.x)&&std::isfinite(head.position.y)&&std::isfinite(head.position.z);
}
struct WorldPlacement{float scale=1,x=0,y=0,depth=0,yaw=0,pitch=0,roll=0;};
inline WorldPlacement ClampWorld(WorldPlacement p){
 const auto bounded=[](float v,float lo,float hi,float fallback){return std::isfinite(v)?std::clamp(v,lo,hi):fallback;};
 return {bounded(p.scale,.01f,32.f,1),bounded(p.x,-20,20,0),bounded(p.y,-20,20,0),bounded(p.depth,-80,80,0),bounded(p.yaw,-180,180,0),bounded(p.pitch,-180,180,0),bounded(p.roll,-180,180,0)};
}
inline XrPosef PlaceWorld(const XrPosef&anchor,WorldPlacement placement){
 const auto p=ClampWorld(placement);auto out=anchor;const auto m=PoseMatrix(anchor);
 // Scale about a fixed point one metre forward, rather than the camera.
 // T(pivot) S T(-pivot) keeps that reference distance fixed while objects
 // grow visibly. Billboards and camera-free planes use this same origin.
 constexpr float focusMetres=1.f;
 const float forward=p.depth+(1.f-p.scale)*focusMetres;
 out.position.x+=m[0]*p.x+m[4]*p.y-m[8]*forward;
 out.position.y+=m[1]*p.x+m[5]*p.y-m[9]*forward;
 out.position.z+=m[2]*p.x+m[6]*p.y-m[10]*forward;
 out.orientation=QuaternionProduct(anchor.orientation,WorldRotation(p.yaw,p.pitch,p.roll));
 return out;
}
// Each draw's P_game^-1 recovers game camera coordinates. These matrices map
// those coordinates through the initial head anchor into each current XR eye.
inline bool BuildNative(const std::array<XrView,2>& input,const XrPosef& anchor,
                        float unitsPerMeter,std::array<Matrix,2>& output,float worldScale=1){
    if(!std::isfinite(unitsPerMeter)||unitsPerMeter<1||unitsPerMeter>10000)return false;
    if(!std::isfinite(worldScale)||worldScale<.01f||worldScale>32)return false;
    Matrix scale{};scale[0]=scale[5]=scale[10]=worldScale/unitsPerMeter;scale[15]=1;
    auto origin=anchor;if(!Normalize(origin.orientation))return false;
    const auto localFromGameView=Multiply(PoseMatrix(origin),scale);
    for(unsigned eye=0;eye<2;++eye){
        auto view=input[eye];if(!Normalize(view.pose.orientation))return false;
        const auto f=view.fov;const float l=std::tan(f.angleLeft),r=std::tan(f.angleRight),
            d=std::tan(f.angleDown),u=std::tan(f.angleUp);
        if(!std::isfinite(l)||!std::isfinite(r)||!std::isfinite(d)||!std::isfinite(u)||r-l<1e-5f||u-d<1e-5f)return false;
        constexpr float nearZ=.05f,farZ=500.f;
        Matrix p{};p[0]=2/(r-l);p[5]=2/(u-d);p[8]=(r+l)/(r-l);p[9]=(u+d)/(u-d);
        p[10]=-(farZ+nearZ)/(farZ-nearZ);p[11]=-1;p[14]=-2*farZ*nearZ/(farZ-nearZ);
        output[eye]=Multiply(p,Multiply(InversePose(view.pose),localFromGameView));
        for(float x:output[eye])if(!std::isfinite(x))return false;
    }
    return true;
}
// Same fixed origin as the native world, in metres, for camera-free artwork.
inline bool BuildAnchoredPlane(const std::array<XrView,2>&views,const XrPosef&anchor,float width,float distance,std::array<Matrix,2>&output){
 if(!std::isfinite(width)||!std::isfinite(distance)||width<=0||distance<=0)return false;
 std::array<Matrix,2>eye{};if(!BuildNative(views,anchor,1,eye))return false;
 Matrix plane{};plane[0]=width*.5f;plane[5]=width*.375f;plane[10]=1;plane[14]=-distance;plane[15]=1;
 for(unsigned i=0;i<2;++i)output[i]=Multiply(eye[i],plane);return true;
}
// Source-camera stereo window: scale changes width, placement changes pose.
// Keep its base viewing distance independent of world scaling.
inline constexpr float StereoWindowDistance=2.5f;
inline bool BuildStereoWindow(const std::array<XrView,2>&views,const XrPosef&anchor,WorldPlacement placement,std::array<Matrix,2>&output){
 const auto p=ClampWorld(placement);auto pose=p;pose.scale=1;
 return BuildAnchoredPlane(views,PlaceWorld(anchor,pose),2.f*p.scale,StereoWindowDistance,output);
}
// Independent width/height with HUD-style screen-axis offsets. Anchor is either
// the current predicted head or the recentered fixed-room origin.
inline bool BuildScreenPlane(const std::array<XrView,2>&views,const XrPosef&anchor,float width,float height,float distance,float x,float y,std::array<Matrix,2>&output,
                            XrQuaternionf rotation={0,0,0,1}){
 if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(distance)||!std::isfinite(width)||!std::isfinite(height)||width<=0||height<=0)return false;
 auto placed=anchor;const auto m=PoseMatrix(anchor);
 placed.position.x+=m[0]*x+m[4]*y-m[8]*distance;
 placed.position.y+=m[1]*x+m[5]*y-m[9]*distance;
 placed.position.z+=m[2]*x+m[6]*y-m[10]*distance;
 placed.orientation=QuaternionProduct(anchor.orientation,rotation);
 if(!BuildNative(views,placed,1,output))return false;
 for(auto& eye:output)for(unsigned r=0;r<4;++r){eye[r]*=width*.5f;eye[4+r]*=height*.5f;}
 return true;
}
} // namespace rmgxr::projection
