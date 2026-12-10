#pragma once
#include <algorithm>
#include <bitset>
#include <cmath>
#include <cstdint>
namespace rmgxr::retained_menu {
// Positive screen-UI evidence; never a fallback from draws==0 alone.
struct Evidence {
 std::uint64_t scope=0;unsigned draws=0,fills=0;bool panel=false,blocked=false,screen=false;std::bitset<192>cells;
 void Reset(){*this={};}
 void Observe(std::uint64_t key,float w,float h,float x0,float y0,float x1,float y1,const float*clip,bool screenSpace=true){
  for(float v:{w,h,x0,y0,x1,y1})if(!std::isfinite(v))return;
  if(!key||w<64||h<64||x1<=x0||y1<=y0)return;
  if(scope&&scope!=key){blocked=true;return;}scope=key;
  for(unsigned i=0;i<4;++i)if(!std::isfinite(clip[i])){blocked=true;return;}
  const float l=std::max({0.f,x0,clip[0]}),t=std::max({0.f,y0,clip[1]}),r=std::min({w,x1,clip[2]}),b=std::min({h,y1,clip[3]});
  if(r<=l||b<=t)return;
  screen=screen||screenSpace;
  if(draws<4096)++draws;
  panel=panel||(r-l>=w*.7f&&b-t>=h/32&&std::abs((l+r)*.5f-w*.5f)<=w*.1f);
  const int left=std::clamp(int(std::ceil(l*16/w-.5f)),0,16),right=std::clamp(int(std::ceil(r*16/w-.5f)),0,16);
  const int top=std::clamp(int(std::ceil(t*12/h-.5f)),0,12),bottom=std::clamp(int(std::ceil(b*12/h-.5f)),0,12);
  for(int y=top;y<bottom;++y)for(int x=left;x<right;++x)cells.set(y*16+x);
 }
 bool Dense()const{return !blocked&&screen&&panel&&draws>=32&&cells.count()>=48;}
};
struct History {
 std::uint64_t identity=0;unsigned width=0,height=0,streak=0;bool active=false;
 void Reset(){*this={};}
 bool EndFrame(bool sourceDraws,std::uint64_t game,unsigned w,unsigned h,const Evidence&e,bool complete,bool world,std::uint64_t currentScope){
  if(!sourceDraws)return active; // Empty VI/resolve updates do not change mode.
  if(identity!=game||width!=w||height!=h){Reset();identity=game;width=w;height=h;}
  if(world||!complete||e.blocked||!e.draws||e.scope!=currentScope){streak=0;active=false;return false;}
  if(active)return true; // Same live screen camera/target, even after smaller UI updates.
  if(e.Dense()){if(streak<4)++streak;active=streak>=4;}else streak=0;
  return active;
 }
};
}
