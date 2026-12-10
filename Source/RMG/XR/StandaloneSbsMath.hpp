#pragma once
#include "NativeCameraProjection.hpp"
namespace rmgxr::sbs {
inline bool Views(float depth,float convergence,std::array<XrView,2>&views){
 if(!std::isfinite(depth)||!std::isfinite(convergence))return false;
 depth=std::clamp(depth,0.f,2.f);convergence=std::clamp(convergence,.25f,20.f);
 constexpr float y=.57735026919f,x=y*4.f/3.f;
 for(unsigned e=0;e<2;++e){auto&v=views[e];v={XR_TYPE_VIEW};v.pose.orientation.w=1;v.pose.position.x=(e?.032f:-.032f)*depth;
  const float shift=v.pose.position.x/convergence;
  v.fov={std::atan(-x-shift),std::atan(x-shift),std::atan(y),std::atan(-y)};
 }return true;
}
}
