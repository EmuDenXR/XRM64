#pragma once
#include "RMGXRRasterPanorama.h"
namespace rmgxr::flat_repeat {
using Vertex=std::array<float,4>; // planar source NDC x/y, scratch u/v
struct Plan { std::array<float,4> tile{};std::vector<Vertex> mesh; };
inline bool SourceSafe(const raster_panorama::Command&c,unsigned width,unsigned height,unsigned color,unsigned size,unsigned depth){
    if(size>3)return false;
    const std::uint64_t begin=c.source,end=begin+std::uint64_t(c.width)*c.height,pixels=std::uint64_t(width)*height;
    const auto overlap=[&](std::uint64_t target,std::uint64_t bytes){return begin<target+bytes&&target<end;};
    return !overlap(color,(pixels*(1u<<size)+1)/2)&&!overlap(depth,pixels*2);
}
inline bool Valid(const raster_panorama::Tile&t,unsigned width,unsigned height){
    const auto&c=t.command;const auto&b=t.pixels;
    if(!t.valid)return false;
    if(c.screenStrip){
        if(!c.source||width<64||height<64||c.format>4||c.size>3||c.x<0||c.y<0||c.w<width*.8f||c.h<height*.5f||
           c.x+c.w>width+.01f||c.y+c.h>height+.01f||!c.wrapPhaseValid||c.phasePeriod<=0||!std::isfinite(c.phasePeriod))return false;
        if(std::abs(b[0]-c.x)>.01f||std::abs(b[2]-c.x-c.w)>.01f)return false;
    }else if(!c.inferred||!raster_panorama::Eligible(c,width,height))return false;
    for(float v:b)if(!std::isfinite(v))return false;
    return b[0]>=c.x-.01f&&b[2]<=c.x+c.w+.01f&&b[1]>=c.y-.01f&&b[3]<=c.y+c.h+.01f&&b[2]>b[0]&&b[3]>b[1]&&b[3]-b[1]<=(c.screenStrip?64:32);
}
// Only numeric phase is retained; all pieces/eyes share one source-frame value.
class PhaseControl {
    raster_panorama::Command identity{};std::uint64_t owner=0,serial=0;float raw=0,offset=0;bool ready=false;
    static bool Same(const raster_panorama::Command&a,const raster_panorama::Command&b){if(a.screenStrip&&b.screenStrip)return a.source==b.source&&a.format==b.format&&a.size==b.size&&a.phasePeriod==b.phasePeriod&&a.slope0==b.slope0&&a.slope1==b.slope1;return a.source==b.source&&a.width==b.width&&a.height==b.height&&a.x==b.x&&a.y==b.y&&a.w==b.w&&a.h==b.h&&a.screenStrip==b.screenStrip&&a.phasePeriod==b.phasePeriod;}
public:
    void Reset(){*this={};}
    float Update(std::uint64_t frame,std::uint64_t scope,const raster_panorama::Command&c,float speed){
        const bool same=ready&&owner==scope&&Same(identity,c);
        if(same&&frame==serial)return offset;
        if(!c.wrapPhaseValid||!std::isfinite(c.wrapPhase)||c.width<1){Reset();return 0;}
        speed=std::isfinite(speed)?std::clamp(speed,0.f,3.f):1.f;
        if(!same||frame<serial){Reset();ready=true;owner=scope;identity=c;raw=c.wrapPhase;serial=frame;return 0;}
        // Native speed is an explicit return to the authored image, including static intros.
        if(speed==1.f){offset=0;raw=c.wrapPhase;serial=frame;return 0;}
        const float delta=std::remainder(c.wrapPhase-raw,c.phasePeriod>0?c.phasePeriod:float(c.width));
        offset=std::remainder(offset+(1-speed)*delta,c.screenStrip?c.phasePeriod:float(c.width));raw=c.wrapPhase;serial=frame;return offset;
    }
};
class StripPhases {
    struct Slot { raster_panorama::Command c{};float top=0,bottom=0;std::uint64_t frame=0;PhaseControl phase; };
    std::array<Slot,16> entries{};
public:
    void Reset(){entries={};}
    float Update(std::uint64_t frame,std::uint64_t owner,const raster_panorama::Tile&t,float speed){
        Slot* slot=nullptr;for(auto& s:entries)if(s.frame&&s.c.source==t.command.source&&s.c.format==t.command.format&&s.c.size==t.command.size){slot=&s;break;}
        if(!slot){slot=&*std::min_element(entries.begin(),entries.end(),[](const Slot&a,const Slot&b){return a.frame<b.frame;});*slot={};}
        if(frame>slot->frame+2)slot->phase.Reset();
        slot->c=t.command;slot->top=t.pixels[1];slot->bottom=t.pixels[3];slot->frame=frame;
        return slot->phase.Update(frame,owner,t.command,speed);
    }
};
inline bool Make(const raster_panorama::Tile&t,unsigned width,unsigned height,Plan&out,unsigned copies=0,float shiftPixels=0){
    out={};if(!Valid(t,width,height)||!std::isfinite(shiftPixels))return false;
    const auto&c=t.command;const auto&b=t.pixels;copies=std::min(copies,16u);
    out.tile={2*b[0]/width-1,1-2*b[3]/height,2*b[2]/width-1,1-2*b[1]/height};
    const float period=2*c.w/width,shift=2*std::remainder(shiftPixels,c.w)/width;
    const float bandL=2*c.x/width-1-copies*period,bandR=2*(c.x+c.w)/width-1+copies*period;
    out.mesh.reserve((2*copies+3)*6);
    for(int copy=-int(copies)-1;copy<=int(copies)+1;++copy){
        const float originalL=out.tile[0]+copy*period+shift,originalR=out.tile[2]+copy*period+shift;
        const float l=std::max(originalL,bandL),r=std::min(originalR,bandR),lo=out.tile[1],hi=out.tile[3];
        if(r-l<=.000001f)continue;
        const float u=(l-originalL)/(originalR-originalL),v=(r-originalL)/(originalR-originalL);
        out.mesh.insert(out.mesh.end(),{{l,lo,u,0},{r,lo,v,0},{l,hi,u,1},{l,hi,u,1},{r,lo,v,0},{r,hi,v,1}});
    }
    return !out.mesh.empty();
}
}
