#pragma once
#include <array>
#include <cmath>
#include <cstdint>
namespace rmgxr::frame_base {
// Scalar current-source-frame metadata only; no draw callback or retained image.
class Pending {
 bool valid=false;uint32_t target=0;std::array<float,4>rgba{};
 bool staged=false;uint32_t stagedTarget=0;std::array<float,4>stagedRgba{};
public:
 bool Queue(uint32_t address,const std::array<float,4>&color){
  for(float c:color)if(!std::isfinite(c)||c<0||c>1)return false;
  if(color[3]<.999f)return false;target=address;rgba=color;valid=true;return true;
 }
 bool Stage(uint32_t address,const std::array<float,4>&color){
  for(float c:color)if(!std::isfinite(c)||c<0||c>1)return false;
  if(color[3]<.999f)return false;stagedTarget=address;stagedRgba=color;staged=true;return true;
 }
 bool Staged(uint32_t address)const{return staged&&stagedTarget==address;}
 bool ConfirmBackdrop(uint32_t address){
  if(!Staged(address))return false;
  const bool accepted=Queue(address,stagedRgba);staged=false;return accepted;
 }
 bool Matches(uint32_t address)const{return valid&&target==address;}
 std::array<float,4> Color(uint32_t address)const{return Matches(address)?rgba:std::array<float,4>{0,0,0,0};}
 void Reset(){valid=staged=false;target=stagedTarget=0;rgba={};stagedRgba={};}
};
inline Pending current;
}
