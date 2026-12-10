#pragma once
#ifndef RMGXR_SHARED_2D_SEMANTICS_H
#define RMGXR_SHARED_2D_SEMANTICS_H
#include <cmath>
#include <cstdint>
#include <initializer_list>
namespace rmgxr::two_d {
// Host-independent source semantics, shared by desktop and future Android XR.
// Profile classifiers supply explicit evidence; primitive size never determines
// whether a sprite belongs in the world or on a UI layer.
enum class Role:unsigned{AlreadyDrawn,Resolve,Background,Veil,Ui,World,Unknown,Count};
struct Evidence{unsigned route=0;bool copy=false,stereo=false,rasterWorld=false,background=false,ui=false,veil=false;};
inline Role Resolve(const Evidence&e){
    if(e.route==2)return Role::AlreadyDrawn;
    if(e.copy)return Role::Resolve;
    if(!e.stereo&&e.background)return Role::Background;
    if(e.veil)return Role::Veil;
    if(e.ui)return Role::Ui;
    if(e.stereo||e.rasterWorld)return Role::World;
    return Role::Unknown;
}
// Source-only clipped copies and resolves cannot start a new XR world pass.
inline bool StartsWorldPass(const Evidence&e,bool pixelUi,bool environment=false){
 return !environment&&e.route!=2&&!e.copy&&(e.stereo||e.rasterWorld)&&!e.ui&&!e.background&&!pixelUi;
}
inline const char*Name(Role role){switch(role){
 case Role::AlreadyDrawn:return "already-drawn";case Role::Resolve:return "copy-resolve";
 case Role::Background:return "source-background";case Role::Veil:return "authored-veil";
 case Role::Ui:return "classified-ui";case Role::World:return "world-geometry";default:return "unclassified";}}
inline bool UnitOrigin(float value){return std::abs(value)<.02f||std::abs(std::abs(value)-1)<.02f;}
// VI may crop the bottom of a standard 240/480-line authored raster.
// Bounded to 1/16 of the height; larger crops or arbitrary scales need evidence.
inline unsigned LogicalHeight(unsigned height){
 for(unsigned full:{240U,480U})if(height<=full&&height>=full-full/16)return full;
 return height;
}
inline bool PixelOrtho(const float*p,unsigned width,unsigned height){
    if(!p||width<64||width>2048||height<64||height>2048)return false;
    for(unsigned i=0;i<16;++i)if(!std::isfinite(p[i]))return false;
    for(unsigned i:{1,2,3,4,6,7,8,9,11})if(std::abs(p[i])>.001f)return false;
    if(std::abs(p[15]-1)>.01f||!UnitOrigin(p[12])||!UnitOrigin(p[13]))return false;
    // RSP UI coordinates may use quarter pixels (observed DK64 Dolby scene).
    // Require the same scale on both axes; arbitrary/asymmetric ortho is not UI.
    for(float units:{1.f,4.f}){
        const bool horizontal=std::abs(std::abs(p[0])*width*units-2)<.04f;
        const bool vertical=std::abs(std::abs(p[5])*height*units-2)<.04f||
            (LogicalHeight(height)!=height&&std::abs(std::abs(p[5])*LogicalHeight(height)*units-2)<.04f);
        if(horizontal&&vertical)return true;
    }
    return false;
}
// Extra evidence only for RDP raster role selection. Do not broaden the RSP
// geometry/sky recognizer: that would also change existing backdrop transforms.
inline bool HomogeneousPixelOrtho(const float*p,unsigned width,unsigned height){
 if(!p||!std::isfinite(p[15])||p[15]<=1e-6f)return false;
 if(p[15]==1.f)return PixelOrtho(p,width,height);
 float normalized[16];for(unsigned i=0;i<16;++i)normalized[i]=p[i]/p[15];
 return PixelOrtho(normalized,width,height);
}
inline bool Rect(float x0,float y0,float x1,float y1,unsigned width,unsigned height){
    if(!width||!height||!std::isfinite(x0)||!std::isfinite(y0)||!std::isfinite(x1)||!std::isfinite(y1))return false;
    const unsigned logicalHeight=LogicalHeight(height);
    // Wide text/menu strips are valid; a full-scene rectangle remains ambiguous.
    return x0>=-1&&y0>=-1&&x1<=float(width)+1&&y1<=float(logicalHeight)+1&&x1>x0&&y1>y0&&
        double(x1-x0)*(y1-y0)<double(width)*logicalHeight*.5;
}
// A shared gate reports exclusions without ROM IDs or game RAM offsets.
enum class UiGate:unsigned{Eligible,Disabled,ReservedProfile,InvalidVI,OtherTarget,DepthTarget,CopyOrFill,DepthTest,Projection,Count};
inline const char*GateName(UiGate gate){switch(gate){
 case UiGate::Eligible:return "eligible";case UiGate::Disabled:return "disabled";
 case UiGate::ReservedProfile:return "retained-profile";case UiGate::InvalidVI:return "invalid-vi";
 case UiGate::OtherTarget:return "other-color-target";case UiGate::DepthTarget:return "depth-target";
 case UiGate::CopyOrFill:return "copy-or-clear";case UiGate::DepthTest:return "depth-tested";
 default:return "non-pixel-projection";}}
struct UiTarget{unsigned width=0,height=0,colorWidth=0;bool depthTarget=false;unsigned cycle=0;bool depthCompare=false,depthUpdate=false;};
inline UiGate TargetGate(const UiTarget&t){
 if(t.width<64||t.width>2048||t.height<64||t.height>2048)return UiGate::InvalidVI;
 if(t.colorWidth!=t.width)return UiGate::OtherTarget;
 if(t.depthTarget)return UiGate::DepthTarget;
 if(t.cycle>=2)return UiGate::CopyOrFill; // N64 COPY=2/FILL=3; not host GL enums.
 if(t.depthCompare||t.depthUpdate)return UiGate::DepthTest;
 return UiGate::Eligible;
}
// Original RDP COPY is a texture raster operation, not evidence of an internal
// GLideN64 resolve. Only original texrect callers may use this gate; the explicit
// copyPass descriptor still wins in Resolve(), before every XR draw path.
inline UiGate SourceRasterGate(UiTarget target){
 if(target.cycle==2)target.cycle=0;
 return TargetGate(target);
}
// Auxiliary image producers retain their original raster target. Preclip eye
// halves do nothing; the ordinary or source-after-preclip half executes once.
inline bool SourceOnlyTarget(unsigned mainWidth,unsigned colorWidth,unsigned colorAddress=0,unsigned depthAddress=0){
    return (colorAddress!=0&&colorAddress==depthAddress)||(mainWidth>0&&colorWidth>0&&mainWidth!=colorWidth);
}
template<class DrawFn>inline bool RouteSourceOnlyTarget(unsigned mainWidth,unsigned colorWidth,unsigned route,DrawFn&&draw,unsigned colorAddress=0,unsigned depthAddress=0){
    if(!SourceOnlyTarget(mainWidth,colorWidth,colorAddress,depthAddress))return false;
    if(route!=1)draw();return true;
}
inline bool NaturalAlpha(Role role){return role==Role::Ui;}
}
#endif
