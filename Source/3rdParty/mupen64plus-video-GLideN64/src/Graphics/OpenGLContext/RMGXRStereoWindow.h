#pragma once
#include "RMGXRCameraProjectionFactor.h"
#include <cstdlib>
namespace rmgxr::stereo_window {
inline bool liveOverride=false,liveEnabled=false;inline float liveDepth=2.f;
inline bool Set(unsigned enabled,float depth){if(enabled>1||!std::isfinite(depth)||depth<0||depth>6)return false;liveOverride=true;liveEnabled=enabled!=0;liveDepth=depth;return true;}
inline bool Enabled(){if(liveOverride)return liveEnabled;static const bool enabled=[](){const char*p=std::getenv("RMG_XR_OPENXR_STEREO_WINDOW");return p&&p[0]=='1';}();return enabled;}
inline float Strength(){if(liveOverride)return liveDepth;static const float strength=[](){const char*p=std::getenv("RMG_XR_OPENXR_WINDOW_DEPTH");if(!p)return 1.f;char*end=nullptr;const float x=std::strtof(p,&end);return end!=p&&*end==0&&std::isfinite(x)?std::clamp(x,0.f,6.f):1.f;}();return strength;}
// Parallel source-camera stereo converges on the authored camera's world
// origin when P includes the view, or a lens-relative plane when P is a pure
// perspective lens. Physical head pose moves the complete window, not its layers.
inline std::array<float,4> Parameters(const float*p,bool world,unsigned eye,float strength){
 std::array<float,4>out{0,0,1,0};if(!world||!p||!std::isfinite(strength)||strength<0)return out;
 camera::Matrix inverse;
 const bool lensOnly=p[15]==0.f&&camera::InversePerspective(p,inverse);
 if(!lensOnly&&!camera::InverseCameraProjection(p,inverse,true))return out;
 const float normal=std::sqrt(p[3]*p[3]+p[7]*p[7]+p[11]*p[11]);
 if(!std::isfinite(p[15])||!std::isfinite(normal)||normal<=.000001f||std::abs(inverse[0])<=.000001f||inverse[11]>=0)return out;
 const float nearReciprocal=inverse[15]-inverse[11];
 if(!std::isfinite(nearReciprocal)||nearReciprocal<=0)return out;
 float focus,reciprocal;
 if(!lensOnly){
  // In a combined camera matrix, the world origin's clip W gives its distance.
  // Keep convergence at least twice the near distance as the camera crosses
  // that origin, so the stereo coefficient stays continuous and nonzero.
  const float minimumDepth=2.f/nearReciprocal;
  if(p[15]>=minimumDepth){
   focus=p[14]/p[15];
   reciprocal=inverse[11]*focus+inverse[15];
  }else{
   reciprocal=nearReciprocal*.5f;
   focus=(reciprocal-inverse[15])/inverse[11];
  }
 }else{
  // A canonical lens has P[15]==0: the world origin has no finite camera
  // depth. Use one shared convergence plane at 32 near distances. It depends
  // only on the lens, never the current object's modelview or draw order.
  reciprocal=nearReciprocal/32.f;
  focus=(reciprocal-inverse[15])/inverse[11];
 }
 if(!std::isfinite(focus)||std::abs(focus)>=1||!std::isfinite(reciprocal)||reciprocal<=.000001f)return out;
 const float coefficient=.0128f/reciprocal/std::abs(inverse[0])/normal*inverse[11]*std::clamp(strength,0.f,6.f);
 if(!std::isfinite(coefficient))return out;out[0]=eye?-coefficient:coefficient;out[1]=focus;return out;
}
inline std::array<float,4> Scissor(unsigned width,unsigned height,const std::array<float,4>&r){
 if(!width||!height)return {-1,-1,1,1};return {2*r[0]/width-1,1-2*r[3]/height,2*r[2]/width-1,1-2*r[1]/height};
}
}
