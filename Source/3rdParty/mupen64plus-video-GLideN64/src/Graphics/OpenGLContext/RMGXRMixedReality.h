#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "../../RMGXRFlatRepeat.h"
namespace rmgxr::mixed_reality {
// PC VDXR path: the headset's VR Passthrough keys this explicit clear color.
// No claim of native camera access or alpha-environment support.
inline unsigned ClampMode(unsigned mode){return mode<=2?mode:0;}
// Older hosts send 1 even when MR is off. Never hide a native sky unless
// the host explicitly requested it, independently of the 3D MR preference.
inline constexpr unsigned HideMrBackdrop = 1u;
inline constexpr unsigned HideNativeSky = 2u;
inline bool Hide(unsigned mode,unsigned flags){
 return mode==1 ? (flags&HideMrBackdrop)!=0 : mode==0&&(flags&HideNativeSky)!=0;
}
// Paper Mario's CI8 COPY sky is a 296 x 200 inset in the source raster.
// Each row may be split by horizontal scrolling. Match both pieces even
// before the generic row learner has observed two complete world frames.
inline bool PaperSkyStrip(unsigned width,const std::array<float,4>& p){
 if(width!=296||!(p[0]>=12&&p[2]<=308&&p[2]>p[0]&&(p[0]==12||p[2]==308)))return false;
 return p[1]>=20&&p[1]<220&&std::fmod(p[1]-20,6.f)==0&&p[3]==std::min(p[1]+6,220.f);
}
// Only an explicit inset COPY or a row layout verified by two previous
// world frames can start a split sky. A wide scrolling texture alone is
// insufficient. Recheck the current strip and exclude framebuffer reads.
inline bool SharedSkyStrip(const raster_panorama::Tile& tile,bool previousWorld,bool backgroundOnly,
                           unsigned width,unsigned height,unsigned imageAddress,unsigned imageWidth,
                           unsigned color,unsigned size,unsigned depth){
 const auto& c=tile.command;
 if(!previousWorld||!backgroundOnly||!tile.valid||c.screenStrip||imageWidth!=c.width||
    !raster_panorama::Eligible(c,width,height)||!flat_repeat::SourceSafe(c,width,height,color,size,depth))return false;
 if(imageAddress<c.source||imageAddress-c.source>=c.width*c.height)return false;
 const auto& p=tile.pixels;
 for(float v:p)if(!std::isfinite(v))return false;
 return p[0]>=c.x-.01f&&p[2]<=c.x+c.w+.01f&&p[1]>=c.y-.01f&&p[3]<=c.y+c.h+.01f&&
        p[2]>p[0]&&p[3]>p[1]&&p[3]-p[1]<=32.f;
}
inline constexpr std::uint32_t DefaultKeyRgb=0xff00ff;
inline constexpr std::uint32_t KeyRgb(int rgb){return rgb>=0&&rgb<=0xffffff?std::uint32_t(rgb):DefaultKeyRgb;}
inline constexpr std::array<float,4> ClearColor(unsigned mode,std::uint32_t rgb=DefaultKeyRgb){
 return mode?std::array<float,4>{float((rgb>>16)&255)/255,float((rgb>>8)&255)/255,float(rgb&255)/255,1}
            :std::array<float,4>{0,0,0,1};
}
inline bool Skip(unsigned mode,unsigned flags,bool background,bool environment,bool veil,bool skyStrip=false){
 if(mode==2)return true;
 if(!Hide(mode,flags))return false;
 // Ordinary VR keeps fades, resolved scenes and full-screen UI.
 return environment || (mode==1 ? background||veil : background&&skyStrip);
}
// Source evidence precedes MR suppression. A complete cleared, rect-only menu
// must still reach final-frame presentation even when its tiles were hidden.
struct RasterMenu {
 unsigned target=0,rects=0;bool clear=false,geometry=false,mixed=false;
 unsigned skyStrips=0;
 void Observe(unsigned color,bool main,bool copy,bool rectangle,bool full,bool skyStrip=false){
  if(!main||copy)return;
  if(!target)target=color;else if(target!=color)mixed=true;
  if(rectangle){++rects;clear|=full;if(skyStrip)++skyStrips;}else geometry=true;
 }
 // Only a background-only prefix on a different buffer may wait one VI.
 bool PendingSky(unsigned displayed)const{
  return target&&target!=displayed&&skyStrips&&skyStrips==rects&&!clear&&!geometry&&!mixed;
 }
 bool Seen()const{return target!=0;}
 bool Complete()const{return clear&&rects>=2&&!geometry&&!mixed;}
};
inline bool FullPixelRect(float x0,float y0,float x1,float y1,unsigned w,unsigned h){
 for(float v:{x0,y0,x1,y1})if(!std::isfinite(v))return false;
 return w>=64&&h>=64&&std::min(x0,x1)>=-1&&std::min(y0,y1)>=-1&&std::min(x0,x1)<=1&&std::min(y0,y1)<=1&&std::max(x0,x1)>=w-1&&std::max(x0,x1)<=w+1&&std::max(y0,y1)>=h-1&&std::max(y0,y1)<=h+4;
}
}
