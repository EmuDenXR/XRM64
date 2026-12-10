#pragma once
#include <array>
#include <cmath>
#include <cstdint>
namespace rmgxr::resident_raster {
// Owned by the actual framebuffer allocation. A VI swap does not erase pixels
// or their provenance. Only a verified complete source clear can establish it;
// any geometry, depth writer, feedback or external upload revokes it.
struct Surface {
 unsigned width=0,height=0,writes=0;bool defined=false;
 std::array<float,4> strip{};
 unsigned stripRows=0;
 bool paperLogo=false;
 void Reset(){*this={};}
 // Original draws during Paper Mario's logo pass can include curtain models.
 // Keep this proof tied to the written buffer until it is cleared or reused.
 void ObservePaperLogo(bool logoMode,bool fullClear){
  if(fullClear||!logoMode)paperLogo=logoMode&&fullClear;
 }
 void InvalidateRaster(){const bool logo=paperLogo;Reset();paperLogo=logo;}
 void Clear(unsigned w,unsigned h){Reset();if(w>=64&&w<=2048&&h>=64&&h<=1024){width=w;height=h;defined=true;}}
 void Rect(unsigned w,unsigned h,const std::array<float,4>&r,bool textured,bool safe){
  if(!safe||w!=width||h!=height){InvalidateRaster();return;}
  if(!defined||!textured)return;
  for(float v:r)if(!std::isfinite(v)){InvalidateRaster();return;}
  if(r[0]<0||r[1]<0||r[2]>w||r[3]>h||r[2]<=r[0]||r[3]<=r[1]){InvalidateRaster();return;}
  if(writes<65535)++writes;
  // Short title cards often arrive as one wide image split into horizontal
  // strips. Only count adjacent rows from the already initialized surface.
  if(stripRows&&std::abs(r[0]-strip[0])<=.5f&&std::abs(r[2]-strip[2])<=.5f&&
     std::abs(r[1]-strip[3])<=.5f){
   strip[3]=r[3];
   ++stripRows;
  }else{
   strip=r;
   stripRows=1;
  }
 }
 bool TitleCard(unsigned w,unsigned h)const{
  return defined&&width==w&&height==h&&stripRows>=6&&strip[2]-strip[0]>=w*.35f&&
      strip[3]-strip[1]>=h*.18f&&strip[0]<=w*.4f&&strip[2]>=w*.6f&&
      strip[1]<=h*.43f&&strip[3]>=h*.57f;
 }
 bool Complete(unsigned w,unsigned h)const{
  return (defined&&width==w&&height==h&&writes>=16)||TitleCard(w,h);
 }
};
}
