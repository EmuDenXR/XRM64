#pragma once
#include "RMGXRScreenGeometryMath.h"
#include "CachedStereoPolicy.h"
#include <cstdint>
namespace rmgxr::primitive_raster {
// A bounded same-source-frame depth neighborhood. Raster-only sprites have
// no recoverable physical W: use the nearby ground object's focus plane as
// an explicit approximation, never an arbitrary UI/global last-object depth.
struct Anchor {
 bool valid=false;std::uint64_t frame=0;unsigned color=0,depth=0;
 camera::Matrix projection{};std::array<camera::Matrix,2>clip{};
 std::array<float,6>viewport{};float x=0,y=0,z=0,primitive=0;
 void Observe(std::uint64_t f,unsigned c,unsigned d,const float*p,const float*origin,
              const float*scale,const float*translate,const std::array<float,3>&coeff,float sourceDepth,const std::array<camera::Matrix,2>&eyes){
  valid=false;if(!coeff[2]||!origin||!p||c==d||origin[3]<=.001f)return;
  for(unsigned i=0;i<4;++i)if(!std::isfinite(origin[i]))return;
  const float xx=origin[0]/origin[3],yy=origin[1]/origin[3],zz=coeff[0]+coeff[1]/origin[3];
  if(!std::isfinite(zz)||std::abs(xx)>1||std::abs(yy)>1||std::abs(zz)>=1||!std::isfinite(sourceDepth))return;
  x=xx*scale[0]+translate[0];y=translate[1]-yy*scale[1];z=zz;primitive=sourceDepth;
  for(unsigned i=0;i<3;++i){if(!std::isfinite(scale[i])||!std::isfinite(translate[i]))return;viewport[i]=scale[i];viewport[i+3]=translate[i];}
  frame=f;color=c;depth=d;std::copy(p,p+16,projection.begin());clip=eyes;valid=true;
 }
 bool Resolve(std::uint64_t f,unsigned c,unsigned d,const float*p,const float*scale,const float*translate,
              const std::array<float,4>&rect,float sourceDepth,std::array<camera::Matrix,2>&out)const{
  if(!valid||f!=frame||c!=color||d!=depth||!cached_color_depth::SameProjection(projection,p)||!std::isfinite(sourceDepth)||std::abs(sourceDepth-primitive)>1.f/512)return false;
  for(unsigned i=0;i<3;++i)if(!std::isfinite(scale[i])||!std::isfinite(translate[i])||scale[i]!=viewport[i]||translate[i]!=viewport[i+3])return false;
  for(float v:rect)if(!std::isfinite(v))return false;
  const float w=rect[2]-rect[0],h=rect[3]-rect[1],dx=(rect[0]+rect[2])*.5f-x,dy=(rect[1]+rect[3])*.5f-y;
  if(w<1||h<1||w>64||h>64||dx*dx+dy*dy>64*64)return false;
  camera::Matrix plane;if(!screen_geometry::RasterPlaneAtDepth(scale,translate,z,plane))return false;
  for(unsigned eye=0;eye<2;++eye)out[eye]=camera::Multiply(clip[eye],plane);
  return true;
 }
};
}
