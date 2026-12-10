#pragma once
#include "RMGXR2DSemantics.h"
#include <array>
namespace rmgxr::scene_viewport {
// A reflected, inset scene aperture is a second source camera (e.g. a mirror),
// not a new HMD world. Own it by viewport/scissor rather than material or ROM.
inline bool Reflected(unsigned width,unsigned height,unsigned colorWidth,bool depthTarget,
                      const float*scale,const float*centre,const std::array<float,4>&clip,const float*p){
    if(width<64||height<64||width>2048||height>2048||colorWidth!=width||depthTarget||!scale||!centre||!p)return false;
    if(scale[0]>=0||scale[1]<=0)return false; // Primary views take the cheap path.
    const float w=width,h=two_d::LogicalHeight(height);
    for(unsigned i=0;i<2;++i)if(!std::isfinite(scale[i])||!std::isfinite(centre[i]))return false;
    for(float v:clip)if(!std::isfinite(v))return false;
    for(unsigned i=0;i<16;++i)if(!std::isfinite(p[i]))return false;
    if(scale[0]>=0||scale[1]<=0||std::abs(p[3])+std::abs(p[7])+std::abs(p[11])<.1f)return false;
    const float span=-2*scale[0],tall=2*scale[1],cx=centre[0],cy=centre[1];
    if(span<32||span>w*.5f||tall<16||tall>h*.5f||cx<=0||cx>=w||cy<=0||cy>=h||
       (std::abs(cx-w*.5f)<w*.1f&&std::abs(cy-h*.5f)<h*.1f))return false;
    // A scissor narrows a camera's view; it does not create a new camera.
    // Permit any positive contained subrectangle, including moving horizon bands.
    // Full-scene/depth clears outside this aperture still cannot inherit it.
    if(clip[0]<0||clip[1]<0||clip[2]>w||clip[3]>h||clip[2]<=clip[0]||clip[3]<=clip[1]||
       clip[0]<cx-span*.5f-1||clip[2]>cx+span*.5f+1||
       clip[1]<cy-tall*.5f-1||clip[3]>cy+tall*.5f+1)return false;
    return true;
}
// Some secondary views retain a broad positive viewport and use a tiny
// centered scissor as the camera aperture. A displaced viewport centre plus
// an aperture much smaller than that viewport separates this from ordinary
// main-camera clipping, split-screen, fades and local UI rectangles.
inline bool ClippedInset(unsigned width,unsigned height,unsigned colorWidth,bool depthTarget,
                         const float*scale,const float*centre,const std::array<float,4>&clip,const float*p){
 if(width<64||height<64||width>2048||height>2048||colorWidth!=width||depthTarget||!scale||!centre||!p)return false;
 const float w=width,h=two_d::LogicalHeight(height);
 for(unsigned i=0;i<2;++i)if(!std::isfinite(scale[i])||!std::isfinite(centre[i]))return false;
 for(float v:clip)if(!std::isfinite(v))return false;
 for(unsigned i=0;i<16;++i)if(!std::isfinite(p[i]))return false;
 if(scale[0]<=0||scale[1]<=0||std::abs(p[3])+std::abs(p[7])+std::abs(p[11])<.1f)return false;
 const float cw=clip[2]-clip[0],ch=clip[3]-clip[1],vw=2*scale[0],vh=2*scale[1],cx=centre[0],cy=centre[1];
 if(clip[0]<0||clip[1]<0||clip[2]>w||clip[3]>h||cw<16||ch<16||cw>w*.35f||ch>h*.35f||
    vw<cw*2||vh<ch*2||vw>w*1.01f||vh>h*1.01f||cx<=0||cx>=w||cy<=0||cy>=h)return false;
 if(std::abs((clip[0]+clip[2])*.5f-cx)>1||std::abs((clip[1]+clip[3])*.5f-cy)>1)return false;
 return std::abs(cx-w*.5f)>=w*.12f||std::abs(cy-h*.5f)>=h*.12f;
}
inline bool Secondary(unsigned width,unsigned height,unsigned colorWidth,bool depthTarget,
                      const float*scale,const float*centre,const std::array<float,4>&clip,const float*p){
 return Reflected(width,height,colorWidth,depthTarget,scale,centre,clip,p)||ClippedInset(width,height,colorWidth,depthTarget,scale,centre,clip,p);
}
// Eye-only preclip geometry is deliberately ignored. Normal/source-clipped
// batches draw HUD + source once, with the original source projection/clip.
template<class DrawHud>inline void Dispatch(unsigned route,DrawHud&&hud){if(route!=1)hud();}
}
