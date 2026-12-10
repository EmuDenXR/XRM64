#pragma once
#include "DirectEyeProjection.hpp"
namespace rmgxr::projection {
inline XrQuaternionf QuaternionProduct(XrQuaternionf a,XrQuaternionf b){
 return {a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w,a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z};
}
// Authored controls: yaw about Y, then pitch about X, then roll about Z.
inline XrQuaternionf WorldRotation(float yaw,float pitch,float roll){
 constexpr float halfDegrees=.00872664625997165f;
 const auto q=[](float a,int axis){XrQuaternionf v{0,0,0,std::cos(a)};if(axis==0)v.x=std::sin(a);if(axis==1)v.y=std::sin(a);if(axis==2)v.z=std::sin(a);return v;};
 return QuaternionProduct(QuaternionProduct(q(yaw*halfDegrees,1),q(pitch*halfDegrees,0)),q(roll*halfDegrees,2));
}
inline std::array<float,3> WorldAngles(const Matrix&m){
 constexpr float degrees=57.29577951308232f;
 const float pitch=std::asin(std::clamp(-m[9],-1.f,1.f));
 if(std::abs(m[9])>.999999f)return {std::atan2(-m[2],m[0])*degrees,std::copysign(90.f,-m[9]),0};
 return {std::atan2(m[8],m[10])*degrees,pitch*degrees,std::atan2(m[1],m[5])*degrees};
}
}
