#pragma once
#include "RMGXR2DSemantics.h"
namespace rmgxr::late_rows {
// A current-frame scanline image beginning at the top of the visible raster.
// No previous-frame pixels, callbacks, ROM names or image contents are retained.
struct Sequence {
    bool active=false;
    std::uint64_t scope=0,source=0;
    unsigned imageWidth=0;
    float left=0,right=0,bottom=0;
    void Reset(){*this={};}
    bool Observe(const two_d::UiTarget&t,std::uint64_t targetScope,std::uint64_t image,unsigned width,
                 bool eligible,float x0,float y0,float x1,float y1,const float*uv){
        auto decline=[&]{Reset();return false;};
        if(!eligible||!targetScope||!image||!uv||two_d::SourceRasterGate(t)!=two_d::UiGate::Eligible)return decline();
        const float w=t.width,h=two_d::LogicalHeight(t.height),span=x1-x0,lines=y1-y0;
        for(float v:{x0,y0,x1,y1})if(!std::isfinite(v))return decline();
        for(unsigned i=0;i<8;++i)if(!std::isfinite(uv[i]))return decline();
        if(width<w*.45f||width>w||x0<0||x0>w/32||std::abs(span-w)>1||x1>w+w/32||
           y0<0||y1>h+h/32||lines<=0||lines>h/8)return decline();
        const float du=uv[2]-uv[0],dv=uv[5]-uv[1],sx=span/du,sy=lines/dv;
        if(uv[0]<0||uv[0]>1||uv[1]<0||uv[1]>1||du<=0||dv<=0||std::abs(du-width)>1||
           std::abs(uv[4]-uv[0])>.001f||std::abs(uv[6]-uv[2])>.001f||std::abs(uv[3]-uv[1])>.001f||std::abs(uv[7]-uv[5])>.001f||
           !std::isfinite(sx)||!std::isfinite(sy)||sx<1||sx>4||std::abs(sx-sy)>.001f)return decline();
        const bool next=active&&scope==targetScope&&source==image&&imageWidth==width&&
            std::abs(x0-left)<.01f&&std::abs(x1-right)<.01f&&std::abs(y0-bottom)<.01f;
        if(!next&&y0>h/32)return decline();
        active=true;scope=targetScope;source=image;imageWidth=width;left=x0;right=x1;bottom=y1;return true;
    }
};
}
