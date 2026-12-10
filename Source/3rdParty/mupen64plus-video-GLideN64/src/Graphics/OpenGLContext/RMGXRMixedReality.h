#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace rmgxr::mixed_reality {
// PC VDXR path: the headset's VR Passthrough keys this explicit clear color.
// No claim of native camera access or alpha-environment support.
inline unsigned ClampMode(unsigned mode){return mode<=2?mode:0;}
inline bool Hide(unsigned mode,bool hide){return mode==1&&hide;}
inline constexpr std::uint32_t DefaultKeyRgb=0xff00ff;
inline constexpr std::uint32_t KeyRgb(int rgb){return rgb>=0&&rgb<=0xffffff?std::uint32_t(rgb):DefaultKeyRgb;}
inline constexpr std::array<float,4> ClearColor(unsigned mode,std::uint32_t rgb=DefaultKeyRgb){
 return mode?std::array<float,4>{float((rgb>>16)&255)/255,float((rgb>>8)&255)/255,float(rgb&255)/255,1}
            :std::array<float,4>{0,0,0,1};
}
inline bool Skip(unsigned mode,bool hide,bool background,bool environment,bool veil){return mode==2||(Hide(mode,hide)&&(background||environment||veil));}
// Source evidence precedes MR suppression. A complete cleared, rect-only menu
// must still reach final-frame presentation even when its tiles were hidden.
struct RasterMenu {
 unsigned target=0,rects=0;bool clear=false,geometry=false,mixed=false;
 void Observe(unsigned color,bool main,bool copy,bool rectangle,bool full){
  if(!main||copy)return;
  if(!target)target=color;else if(target!=color)mixed=true;
  if(rectangle){++rects;clear|=full;}else geometry=true;
 }
 bool Seen()const{return target!=0;}
 bool Complete()const{return clear&&rects>=2&&!geometry&&!mixed;}
};
inline bool FullPixelRect(float x0,float y0,float x1,float y1,unsigned w,unsigned h){
 for(float v:{x0,y0,x1,y1})if(!std::isfinite(v))return false;
 return w>=64&&h>=64&&std::min(x0,x1)>=-1&&std::min(y0,y1)>=-1&&std::min(x0,x1)<=1&&std::min(y0,y1)<=1&&std::max(x0,x1)>=w-1&&std::max(x0,x1)<=w+1&&std::max(y0,y1)>=h-1&&std::max(y0,y1)<=h+4;
}
}
