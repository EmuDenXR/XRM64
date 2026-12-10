#pragma once
#include <array>
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <cstdlib>
namespace rmgxr::raster_panorama {
// Original S2DEX command metadata, copied by value into each draw descriptor.
// No game key, decoded asset, retained callback or previous-frame pixels.
struct Command {
    bool copy=false;
    unsigned source=0,width=0,height=0,format=0,size=0,flip=0;
    float x=0,y=0,w=0,h=0,s=0,t=0;
    bool inferred=false;
    float wrapPhase=0;bool wrapPhaseValid=false;
    bool screenStrip=false;float phasePeriod=0,slope0=0,slope1=0;
};
// Explicit original full-raster RGBA COPY provenance, including stripped RDP output.
// Validate each strip's exact source row, never infer a background from draw order.
inline bool FullRasterCopyStrip(const Command&c,unsigned width,unsigned height,unsigned address,unsigned imageWidth,unsigned format,unsigned size,float x0,float y0,float x1,float y1){
    for(float v:{c.x,c.y,c.w,c.h,c.s,c.t,x0,y0,x1,y1})if(!std::isfinite(v))return false;
    if(!c.copy||c.inferred||!c.source||c.flip||c.format!=0||(c.size!=2&&c.size!=3)||format!=c.format||size!=c.size||width<64||height<64||c.width!=width||c.height!=height||imageWidth!=c.width)return false;
    if(std::abs(c.x)>.01f||std::abs(c.y)>.01f||std::abs(c.w-width)>.01f||std::abs(c.h-height)>.01f||std::abs(c.s)>.01f||std::abs(c.t)>.01f)return false;
    if(std::abs(x0)>.01f||std::abs(x1-width)>.01f||y0<0||y1<=y0||y1>height||std::abs(y0-std::round(y0))>.001f||std::abs(y1-std::round(y1))>.001f)return false;
    const std::uint64_t expected=std::uint64_t(c.source)+std::uint64_t(std::lround(y0))*width*(c.size==2?2U:4U);
    return expected<=UINT32_MAX&&address==expected;
}
inline Command current{};
struct CommandScope {
    Command previous;
    explicit CommandScope(const Command& c):previous(current){current=c;}
    ~CommandScope(){current=previous;}
};
struct Tile { Command command{};std::array<float,4> pixels{};bool valid=false;float phase=0,phasePeriod=0,slope0=0,slope1=0; };
inline thread_local Tile drawTile{};
template<class Params> struct DrawScope {
    Tile previous;
    explicit DrawScope(const Params& p):previous(drawTile){
        drawTile={};if(!p.texrect||p.rmgxrCopyPass||!p.rmgxrBackdrop||!p.vertices||p.verticesCount!=4)return;
        drawTile.command=p.rmgxrRasterCommand;
        auto& b=drawTile.pixels;b={1e9f,1e9f,-1e9f,-1e9f};
        for(unsigned i=0;i<4;++i){const auto&v=p.vertices[i];if(!std::isfinite(v.x)||!std::isfinite(v.y))return;
            b[0]=std::min(b[0],v.x);b[1]=std::min(b[1],v.y);b[2]=std::max(b[2],v.x);b[3]=std::max(b[3],v.y);}
        drawTile.valid=true;
        // Numeric horizontal texture motion only; no vertices survive this scope.
        const auto& left=p.vertices[0];unsigned right=0;
        for(unsigned i=1;i<4;++i)if(std::abs(p.vertices[i].x-left.x)>std::abs(p.vertices[right].x-left.x))right=i;
        const auto& rv=p.vertices[right];const float dx=rv.x-left.x,du=rv.s0-left.s0;
        if(std::abs(dx)<1e-5f||std::abs(du)<1e-6f)return;
        const float slope=du/dx,period=std::abs(1.f/slope);
        if(!std::isfinite(period)||period<.25f||period>4096)return;
        for(unsigned i=0;i<4;++i){const auto&v=p.vertices[i];
            if(!std::isfinite(v.s0)||std::abs(v.s0-left.s0-(v.x-left.x)*slope)>.001f)return;}
        const float slope1=(rv.s1-left.s1)/dx;
        for(unsigned i=0;i<4;++i){const auto&v=p.vertices[i];if(!std::isfinite(v.s1)||std::abs(v.s1-left.s1-(v.x-left.x)*slope1)>.001f)return;}
        drawTile.slope0=slope;drawTile.slope1=slope1;
        drawTile.phase=(left.s0+(b[0]-left.x)*slope)/slope;
        if(std::isfinite(drawTile.phase))drawTile.phasePeriod=period;
    }
    ~DrawScope(){drawTile=previous;}
};
inline bool Eligible(const Command& c,unsigned width,unsigned height){
    for(float v:{c.x,c.y,c.w,c.h,c.s,c.t})if(!std::isfinite(v))return false;
    // COPY is unscaled. A complete source period and a large inset frame are
    // required; full-raster menus, small dialogue/HUD and flipped art decline.
    return c.copy&&c.source&&c.format==2&&c.size==1&&!c.flip&&width>=64&&height>=64&&
        c.width>=64&&c.width<=2048&&c.height>=32&&c.height<=2048&&
        std::abs(c.w-c.width)<=.25f&&c.h<=c.height+.25f&&c.h>=c.height*.9f&&
        c.w>=width*.8f&&c.h>=height*.65f&&c.x>=2&&c.y>=2&&
        c.x+c.w<=width-2&&c.y+c.h<=height-2&&
        std::abs(c.x*2+c.w-width)<=2&&c.s>=0&&c.s<2048&&c.t>=0&&c.t<2048;
}
// Direct RDP COPY streams need not contain any S2DEX background command.
// Learn only numeric layout: complete adjoining rows, one whole image width,
// contiguous CI8 source-row addresses, and an actual native-world frame.
// Two matching completed frames qualify; every new row/piece revalidates the
// prefix. No image, vertex array, callback or texture handle is retained here.
class RowStream {
    Command work{},known{};
    std::uint64_t scope=0;
    unsigned screenW=0,screenH=0,stable=0,phaseStable=0,rows=0,pieces=0;
    float rowY=0,rowBottom=0,cursor=0;
    bool active=false,bad=false,complete=false;
    static bool Near(float a,float b){return std::abs(a-b)<=.01f;}
    static bool Same(const Command&a,const Command&b){return a.source==b.source&&a.width==b.width&&a.height==b.height&&Near(a.x,b.x)&&Near(a.y,b.y)&&Near(a.w,b.w)&&Near(a.h,b.h);}
    void ClearWork(){work={};rows=pieces=0;rowY=rowBottom=cursor=0;active=bad=complete=false;}
public:
    void Reset(){ClearWork();known={};scope=0;screenW=screenH=stable=phaseStable=0;}
    bool Observe(std::uint64_t key,unsigned w,unsigned h,unsigned address,unsigned imageWidth,const std::array<float,4>& b){
        if(scope!=key||screenW!=w||screenH!=h){Reset();scope=key;screenW=w;screenH=h;}
        for(float v:b)if(!std::isfinite(v)){bad=true;return false;}
        if(bad)return false;
        if(!active){
            const float left=(float(w)-imageWidth)*.5f;
            if(!address||imageWidth<64||imageWidth>2048||imageWidth<w*.8f||left<2||!Near(b[0],left)||b[1]<2||b[3]>h-2||b[3]<=b[1]||b[3]-b[1]>32){bad=true;return false;}
            active=true;work={true,address,imageWidth,0,2,1,0,left,b[1],float(imageWidth),0,0,0,true};
            rowY=b[1];rowBottom=b[3];cursor=left;
        }
        if(complete){rowY=rowBottom;rowBottom=b[3];cursor=work.x;pieces=0;complete=false;}
        const float delta=rowY-work.y;
        const std::uint64_t expected=std::uint64_t(work.source)+std::uint64_t(std::lround(delta))*work.width;
        if(imageWidth!=work.width||expected!=address||!Near(delta,std::round(delta))||
           !Near(b[0],cursor)||!Near(b[1],rowY)||!Near(b[3],rowBottom)||b[2]<=b[0]||
           b[2]>work.x+work.w+.01f||b[3]-b[1]<=0||b[3]-b[1]>32||++pieces>2){bad=true;return false;}
        if(pieces==1){const float phase=work.x+work.w-b[2];
            if(rows==0){work.wrapPhase=phase;work.wrapPhaseValid=true;}
            else if(!Near(phase,work.wrapPhase))work.wrapPhaseValid=false;
        }
        cursor=b[2];
        if(Near(cursor,work.x+work.w)){complete=true;work.h=rowBottom-work.y;++rows;}
        return true;
    }
    bool Current(Command& out,unsigned lastAddress)const{
        if(!active||bad||stable<2||work.source!=known.source||work.width!=known.width||!Near(work.x,known.x)||!Near(work.y,known.y)||rowBottom>known.y+known.h+.01f||
           std::uint64_t(known.source)+std::uint64_t(known.width)*known.height>std::uint64_t(lastAddress)+1)return false;
        out=known;out.wrapPhase=work.wrapPhase;out.wrapPhaseValid=phaseStable>=2&&work.wrapPhaseValid;return true;
    }
    void Finish(bool nativeWorld,unsigned lastAddress){
        if(active&&!bad&&complete&&rows>=4&&nativeWorld&&Near(work.h,std::round(work.h))){
            work.height=unsigned(std::lround(work.h));
            if(Eligible(work,screenW,screenH)&&std::uint64_t(work.source)+std::uint64_t(work.width)*work.height<=std::uint64_t(lastAddress)+1){
                const bool same=Same(work,known);stable=same?std::min(stable+1,3u):1;phaseStable=work.wrapPhaseValid?(same?std::min(phaseStable+1,3u):1):0;known=work;ClearWork();return;
            }
        }
        stable=phaseStable=0;known={};ClearWork();
    }
    std::array<unsigned,4> Status()const{return {stable,rows,unsigned(bad),unsigned(active)};}
};
inline RowStream stream{};
struct Plan {
    std::array<float,4> frame{},tile{}; // left,bottom,right,top, source NDC
    float vertical=0,offset=0;
    unsigned repeats=0;
};
inline bool MakePlan(const Tile& tile,unsigned width,unsigned height,const std::array<float,16>& inverse,Plan& out){
    const auto&c=tile.command;if(!tile.valid||!Eligible(c,width,height))return false;
    for(float v:inverse)if(!std::isfinite(v))return false;
    if(inverse[0]<=0||inverse[5]<=0||inverse[14]>=-.00001f)return false;
    const auto&b=tile.pixels;
    if(b[0]<c.x-.5f||b[2]>c.x+c.w+.5f||b[1]<c.y-.5f||b[3]>c.y+c.h+.5f||b[2]<=b[0]||b[3]<=b[1]||b[3]-b[1]>32)return false;
    out.frame={2*c.x/width-1,1-2*(c.y+c.h)/height,2*(c.x+c.w)/width-1,1-2*c.y/height};
    out.tile={2*b[0]/width-1,1-2*b[3]/height,2*b[2]/width-1,1-2*b[1]/height};
    out.vertical=inverse[5]/-inverse[14];out.offset=inverse[13]/-inverse[14];
    const float half=std::atan(inverse[0]/-inverse[14]*c.w/width);
    out.repeats=unsigned(std::clamp(std::floor(3.14159265359f/std::max(.01f,half)+.5f),1.f,32.f));
    return out.vertical>.00001f;
}
using Vertex=std::array<float,3>;
inline std::vector<Vertex> Mesh(const Plan& p){
    constexpr float pi=3.14159265359f;
    std::vector<Vertex> out;
    const float period=2*pi/p.repeats;
    const float a=(p.tile[0]-p.frame[0])/(p.frame[2]-p.frame[0])-.5f;
    const float b=(p.tile[2]-p.frame[0])/(p.frame[2]-p.frame[0])-.5f;
    const bool bottom=p.tile[1]<=p.frame[1]+.00001f,top=p.tile[3]>=p.frame[3]-.00001f;
    auto point=[&](float angle,bool upper)->Vertex{
        if(upper&&top)return {0,1,0};if(!upper&&bottom)return {0,-1,0};
        const float y=(upper?p.tile[3]+.002f:p.tile[1]-.002f)*p.vertical+p.offset;
        return {std::sin(angle),y,-std::cos(angle)};
    };
    const unsigned steps=std::max(1u,unsigned(std::ceil((b-a)*period/.05f)));
    out.reserve(p.repeats*steps*6);
    for(unsigned copy=0;copy<p.repeats;++copy)for(unsigned i=0;i<steps;++i){
        const float l=a*period-.001f+((b-a)*period+.002f)*float(i)/steps+copy*period;
        const float r=a*period-.001f+((b-a)*period+.002f)*float(i+1)/steps+copy*period;
        const Vertex bl=point(l,false),br=point(r,false),tl=point(l,true),tr=point(r,true);
        out.insert(out.end(),{bl,br,tl,tl,br,tr});
    }
    return out;
}
}
