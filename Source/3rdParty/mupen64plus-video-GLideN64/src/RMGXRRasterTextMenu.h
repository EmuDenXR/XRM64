#pragma once
#include <array>
#include <bitset>
#include <cmath>
#include <algorithm>
#include <cstdint>
namespace rmgxr::raster_text_menu {
// Screen layout proof, independent of the stale RSP lens. This enables the
// existing FINAL desktop-frame presentation path, never replays game draws.
struct Evidence {
 std::uint64_t scope=0;unsigned glyphs=0,images=0,bars=0,rasterWrites=0;bool blocked=false,top=false,bottom=false,initialization=false;
 std::bitset<192>glyphCells,imageCells;
 void Observe(std::uint64_t key,unsigned width,unsigned height,const std::array<float,4>&r,unsigned kind){
  if(!key||width<64||height<64||kind>2)return;
  for(float v:r)if(!std::isfinite(v)){blocked=true;return;}
  if(r[0]<0||r[1]<0||r[2]>width||r[3]>height||r[2]<=r[0]||r[3]<=r[1])return;
  if(scope&&scope!=key){blocked=true;return;}scope=key;
  const float w=r[2]-r[0],h=r[3]-r[1];
  if(kind==2){if(w>=width*.55f&&h<=height/16.f&&r[1]<=height*.25f)++bars;return;}
  if(kind==0){if(w>width*.3f||h>height/8.f)return;++glyphs;top|=r[1]<height*.2f;bottom|=r[3]>height*.8f;}
  else {if(w<width/12.f||h<height/16.f)return;++images;}
  auto&cells=kind==0?glyphCells:imageCells;
  const int l=std::clamp(int(std::floor(r[0]*16/width)),0,15),rr=std::clamp(int(std::ceil(r[2]*16/width)),0,16),t=std::clamp(int(std::floor(r[1]*12/height)),0,11),b=std::clamp(int(std::ceil(r[3]*12/height)),0,12);
  for(int y=t;y<b;++y)for(int x=l;x<rr;++x)cells.set(y*16+x);
 }
 bool ClearOnly()const{return initialization&&rasterWrites==0;}
 bool Dense()const{return !blocked&&glyphs>=64&&images>=8&&bars&&top&&bottom&&glyphCells.count()>=8&&imageCells.count()>=16;}
};
struct History {
 std::uint64_t game=0;unsigned width=0,height=0,streak=0;bool active=false;
 void Reset(){*this={};}
 bool EndFrame(bool sourceDraws,std::uint64_t id,unsigned w,unsigned h,const Evidence&e,bool world){
  if(game!=id||width!=w||height!=h){Reset();game=id;width=w;height=h;}
  if(world||e.blocked){streak=0;active=false;return false;}
  if(!sourceDraws||e.ClearOnly())return active; // Initialization/resolve cannot demote or establish a menu.
  if(active&&e.glyphs&&(e.top||e.bottom))return true; // Partial updates still use completed final RGB.
  if(e.Dense()){if(streak<3)++streak;active=streak>=3;}else{streak=0;active=false;}
  return active;
 }
};
}
