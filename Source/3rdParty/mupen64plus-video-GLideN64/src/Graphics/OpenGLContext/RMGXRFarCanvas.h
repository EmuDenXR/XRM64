#pragma once
#include "RMGXRCameraProjectionFactor.h"
namespace rmgxr::environment_mesh {
struct FarCorner {float x,y,z,w,alpha;};
// A camera baked into P can submit a slightly quantized full-screen far quad.
// Prove its actual two-triangle domain, not just a large object bounding box.
inline bool FarCanvas(const float*p,const float*combined,const std::array<FarCorner,6>&v,std::array<float,4>&bounds){
 camera::Matrix inverse;
 if(camera::InversePerspective(p,inverse)||!camera::InverseCameraProjection(p,inverse,true))return false;
 float peak=1;for(unsigned i=0;i<16;++i){if(!std::isfinite(combined[i]))return false;peak=std::max(peak,std::abs(p[i]));}
 for(unsigned i=0;i<16;++i)if(std::abs(p[i]-combined[i])>peak*.00002f)return false;
 float x0=1e20f,x1=-1e20f,y0=1e20f,y1=-1e20f,w0=1e20f,w1=0,z0=1,z1=-1;
 std::array<std::array<float,2>,6>xy{};
 for(unsigned i=0;i<6;++i){const auto&a=v[i];
  for(float f:{a.x,a.y,a.z,a.w,a.alpha})if(!std::isfinite(f))return false;
  if(a.w<=.001f||a.alpha<.999f||a.alpha>1.001f)return false;
  float x=a.x/a.w,y=a.y/a.w,z=a.z/a.w;xy[i]={x,y};
  x0=std::min(x0,x);x1=std::max(x1,x);y0=std::min(y0,y);y1=std::max(y1,y);
  w0=std::min(w0,a.w);w1=std::max(w1,a.w);z0=std::min(z0,z);z1=std::max(z1,z);
 }
 // Independent fixed-point clip Z/W setup can fluctuate by several depth
 // least-significant bits even on the same complete far cover. Keep a bounded
 // 1/16384 slab; all corner, area, W, camera, target and phase proofs still apply.
 if(z0<.999f||z1>=.99999f||z1-z0>1.f/16384.f||w1-w0>w0*.0005f||
    x0>-.98f||x1<.98f||y0>-.98f||y1<.98f||x0< -1.25f||x1>1.25f||y0< -1.25f||y1>1.25f)return false;
 unsigned corners=0;float area=0;const float dx=x1-x0,dy=y1-y0;
 for(auto a:xy){bool right=std::abs(a[0]-x1)<=dx*.0005f,top=std::abs(a[1]-y1)<=dy*.0005f;
  if((!right&&std::abs(a[0]-x0)>dx*.0005f)||(!top&&std::abs(a[1]-y0)>dy*.0005f))return false;
  corners|=1U<<((right?1:0)+(top?2:0));
 }
 for(unsigned i=0;i<6;i+=3)area+=std::abs((xy[i+1][0]-xy[i][0])*(xy[i+2][1]-xy[i][1])-(xy[i+1][1]-xy[i][1])*(xy[i+2][0]-xy[i][0]))*.5f;
 if(corners!=15||std::abs(area-dx*dy)>dx*dy*.001f)return false;
 bounds={x0,x1,y0,y1};return true;
}
}
