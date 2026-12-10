#pragma once
#include <openxr/openxr.h>
#include <array>
#include <cmath>
#include <algorithm>

namespace rmgxr::projection {
using Matrix = std::array<float,16>;
inline Matrix Multiply(const Matrix& a,const Matrix& b) {
    Matrix m{};
    for(int c=0;c<4;++c) for(int r=0;r<4;++r)
        for(int k=0;k<4;++k) m[c*4+r]+=a[k*4+r]*b[c*4+k];
    return m;
}
inline bool Normalize(XrQuaternionf& q) {
    const float n=std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w);
    if(!std::isfinite(n)||n<1e-6f)return false;
    q.x/=n;q.y/=n;q.z/=n;q.w/=n;return true;
}
inline Matrix PoseMatrix(const XrPosef& p) {
    const auto q=p.orientation; const float x=q.x,y=q.y,z=q.z,w=q.w;
    return {1-2*(y*y+z*z),2*(x*y+w*z),2*(x*z-w*y),0,
            2*(x*y-w*z),1-2*(x*x+z*z),2*(y*z+w*x),0,
            2*(x*z+w*y),2*(y*z-w*x),1-2*(x*x+y*y),0,
            p.position.x,p.position.y,p.position.z,1};
}
inline Matrix InversePose(const XrPosef& p) {
    auto m=PoseMatrix(p); Matrix v{};
    for(int c=0;c<3;++c)for(int r=0;r<3;++r)v[c*4+r]=m[r*4+c];
    for(int r=0;r<3;++r)v[12+r]=-(v[r]*p.position.x+v[4+r]*p.position.y+v[8+r]*p.position.z);
    v[15]=1;return v;
}
// Map canonical game NDC onto one COMMON headlocked 4:3 plane, then project
// through each runtime eye. Supports asymmetric FOV, eye offsets and cant.
// This is display alignment; it does not inject pose into the N64 camera.
inline bool Build(const std::array<XrView,2>& input,float width,float distance,
                  std::array<Matrix,2>& output) {
    if(!std::isfinite(width)||!std::isfinite(distance)||width<=0||distance<=0)return false;
    auto views=input;
    for(auto& v:views) {
        if(!Normalize(v.pose.orientation))return false;
        if(!std::isfinite(v.pose.position.x)||!std::isfinite(v.pose.position.y)||!std::isfinite(v.pose.position.z))return false;
    }
    const auto a=views[0].pose.orientation,b=views[1].pose.orientation;
    const float sign=a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w<0?-1.f:1.f;
    XrPosef head{};
    head.orientation={a.x+sign*b.x,a.y+sign*b.y,a.z+sign*b.z,a.w+sign*b.w};
    if(!Normalize(head.orientation))return false;
    head.position={(views[0].pose.position.x+views[1].pose.position.x)*0.5f,
                   (views[0].pose.position.y+views[1].pose.position.y)*0.5f,
                   (views[0].pose.position.z+views[1].pose.position.z)*0.5f};
    Matrix plane{};plane[0]=width*0.5f;plane[5]=width*0.375f;plane[10]=1;
    plane[14]=-distance;plane[15]=1;
    const Matrix localFromPlane=Multiply(PoseMatrix(head),plane);
    for(unsigned eye=0;eye<2;++eye) {
        const auto f=views[eye].fov;
        const float l=std::tan(f.angleLeft),r=std::tan(f.angleRight),
                    d=std::tan(f.angleDown),u=std::tan(f.angleUp);
        if(!std::isfinite(l)||!std::isfinite(r)||!std::isfinite(d)||!std::isfinite(u)||r-l<1e-5f||u-d<1e-5f)return false;
        Matrix p{};p[0]=2/(r-l);p[5]=2/(u-d);p[8]=(r+l)/(r-l);p[9]=(u+d)/(u-d);
        p[10]=-1.0002f;p[11]=-1;p[14]=-0.020002f;
        output[eye]=Multiply(p,Multiply(InversePose(views[eye].pose),localFromPlane));
        for(float value:output[eye])if(!std::isfinite(value))return false;
    }
    return true;
}
} // namespace rmgxr::projection
