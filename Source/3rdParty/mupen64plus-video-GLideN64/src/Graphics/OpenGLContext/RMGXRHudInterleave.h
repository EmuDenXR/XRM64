#pragma once
#include "RMGXRNativeCameraMath.h"
#include <cstdint>
namespace rmgxr::hud_interleave {
// A provisional raster-only segment remains ordinary HUD unless live world
// geometry follows it in the same source frame. Never retain game callbacks.
inline bool QuarterPixelCamera(const float*p,unsigned width,unsigned height){
 if(!width||!height)return false;
 for(unsigned i=0;i<16;++i)if(!std::isfinite(p[i]))return false;
 if(std::abs(p[15]-1)>1e-5f||std::abs(p[0]*width-.5f)>.01f||std::abs(p[5]*height+.5f)>.01f||
    std::abs(p[12]+1)>1e-5f||std::abs(p[13]-1)>1e-5f)return false;
 for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,11U,14U})if(std::abs(p[i])>1e-6f)return false;
 return std::abs(p[10])>1e-8f&&std::abs(p[10])<.01f;
}
struct Segment {
 std::uint64_t serial=0,count=0;bool pending=false;camera::Matrix lens{};
 void Reset(){*this={};}
 void Observe(std::uint64_t frame,std::uint64_t before,bool candidate,const camera::Matrix*inverse){
  if(!before){Reset();serial=frame;if(candidate&&inverse){lens=*inverse;pending=true;count=1;}return;}
  if(!pending||serial!=frame||count!=before||!candidate){Reset();return;}
  ++count;
 }
 bool Adopt(std::uint64_t frame,std::uint64_t draws,const camera::Matrix&inverse){
  if(!draws)return false;for(float value:inverse)if(!std::isfinite(value))return false;
  serial=frame;count=draws;lens=inverse;pending=true;return true;
 }
 bool Ready(std::uint64_t frame,std::uint64_t draws)const{return pending&&serial==frame&&count==draws&&draws!=0;}
};
inline bool(*beforeBackdrop)(const camera::Matrix&inverse)=nullptr;
inline bool(*beforeBackdropPlanes)(const camera::Matrix&inverse,const std::array<camera::Matrix,2>&planes)=nullptr;
inline void(*pixelProbe)(unsigned stage,int program,bool ndc)=nullptr;
inline void(*observe)(bool ndc,bool naturalAlpha,bool sourceDepth)=nullptr;
}
