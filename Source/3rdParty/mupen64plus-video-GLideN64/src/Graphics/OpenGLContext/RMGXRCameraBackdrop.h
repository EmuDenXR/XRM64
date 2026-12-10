#pragma once
#include "RMGXRNativeCameraMath.h"
#include <array>
#include <algorithm>
#include <cmath>
namespace rmgxr::camera_backdrop {
struct Point {float x=0,y=0,z=0,w=0,alpha=0;unsigned modified=0;};
// Camera-slot artwork: canonical perspective and a depth-only translated,
// unscaled model; broad opaque upper cover, substantial reciprocal-W range.
// This proof is not a generic rule for all depth-disabled/native-layer draws.
inline bool Cover(const float*p,const float*mv,const Point*points,unsigned count,float requiredTop=1.f){
 if(!std::isfinite(requiredTop)||requiredTop<.7f||requiredTop>1||!p||!mv||!points||count<6||count>96||count%3)return false;
 camera::Matrix inverse;if(!camera::InversePerspective(p,inverse))return false;
 for(unsigned i=0;i<16;++i){if(!std::isfinite(mv[i]))return false;const float expected=(i==0||i==5||i==10||i==15)?1.f:0.f;if(i!=14&&std::abs(mv[i]-expected)>.00002f)return false;}
 const float nearDistance=std::abs(p[14]/(p[10]-1));
 if(!std::isfinite(nearDistance)||nearDistance<=0||mv[14]>-8*nearDistance)return false;
 float left=1e30f,right=-1e30f,bottom=1e30f,top=-1e30f,nearW=1e30f,farW=0;
 for(unsigned i=0;i<count;++i){const auto&v=points[i];for(float x:{v.x,v.y,v.z,v.w,v.alpha})if(!std::isfinite(x))return false;
  if(v.modified||v.w<8*nearDistance||v.alpha<.999f||v.alpha>1.001f)return false;
  const float x=v.x/v.w,y=v.y/v.w,z=v.z/v.w;if(z<.8f||z>=1)return false;
  left=std::min(left,x);right=std::max(right,x);bottom=std::min(bottom,y);top=std::max(top,y);nearW=std::min(nearW,v.w);farW=std::max(farW,v.w);
 }
 return left<=-1&&right>=1&&right-left>=3&&bottom>=-.05f&&bottom<1&&top>=requiredTop&&farW>=3*nearW;
}
// Source clip XY/W is unchanged. Removing only Z places camera-slot artwork
// on exactly the same projective plane as the original RDP background pixels.
inline camera::Matrix Plane(const camera::Matrix&plane){camera::Matrix flatten{};flatten[0]=flatten[5]=flatten[15]=1;return camera::Multiply(plane,flatten);}
}
