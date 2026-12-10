#pragma once
#include "RMGXRTelephotoFit.h"
#include <vector>
#include <cstdint>
namespace rmgxr::visited_board {
inline bool Enabled(){static const bool value=[] {const char*p=std::getenv("RMG_XR_EXPERIMENTAL_VISITED_BOARD");return p&&p[0]=='1';}();return value;}
using Point=std::array<float,3>;
struct Tile {std::uint64_t key=0;std::array<Point,4> corners{};std::uint64_t age=0;unsigned seen=0;};
inline float Drift(const Tile&a,const Tile&b){float result=0;for(unsigned i=0;i<4;++i){float d=0;for(unsigned k=0;k<3;++k)d+=(a.corners[i][k]-b.corners[i][k])*(a.corners[i][k]-b.corners[i][k]);result=std::max(result,std::sqrt(d));}return result;}
inline bool Valid(const Tile&t){if(!t.key)return false;for(const auto&p:t.corners)for(float v:p)if(!std::isfinite(v))return false;return true;}
struct Result {unsigned matches=0,ambiguous=0,kept=0;float drift=0;bool stable=false,reset=false,overflow=false;};
class Registry {
    std::vector<Tile> history;std::uint64_t owner=0,frame=0;
    void Add(Tile tile){
        for(auto&old:history)if(old.key==tile.key&&Drift(old,tile)<=.75f){tile.seen=std::min(2U,old.seen+unsigned(old.age!=tile.age));old=tile;return;}
        tile.seen=1;
        if(history.size()==128){auto oldest=std::min_element(history.begin(),history.end(),[](const Tile&a,const Tile&b){return a.age<b.age;});*oldest=tile;}
        else history.push_back(tile);
    }
public:
    void Reset(){history.clear();owner=frame=0;}
    const std::vector<Tile>&Entries()const{return history;}
    Result Observe(std::uint64_t scope,std::uint64_t serial,const std::vector<Tile>&tiles,bool overflow=false){
        Result result;
        if(owner!=scope||serial<frame||(frame&&serial>frame+2)){history.clear();owner=scope;result.reset=true;}frame=serial;
        if(overflow||tiles.size()>128){result.overflow=true;history.clear();return result;}
        unsigned valid=0;for(const auto&t:tiles)valid+=Valid(t);
        if(valid<8){result.reset=!history.empty();history.clear();return result;}
        for(const auto&t:tiles){
            if(!Valid(t))continue;
            unsigned current=0,oldCount=0;const Tile*old=nullptr;
            for(const auto&v:tiles)current+=v.key==t.key;
            for(const auto&v:history)if(v.key==t.key){++oldCount;old=&v;}
            if(current!=1||oldCount!=1){result.ambiguous+=current>1||oldCount>1;continue;}
            ++result.matches;result.drift=std::max(result.drift,Drift(t,*old));
        }
        result.stable=result.matches>=3&&result.drift<=.75f;
        if(!history.empty()&&!result.stable){history.clear();result.reset=true;}
        for(auto tile:tiles)if(Valid(tile)){tile.age=serial;Add(tile);}
        result.kept=unsigned(history.size());return result;
    }
};
inline bool Place(const std::array<float,4>&pixels,float width,float height,const camera::Matrix&surface,Tile&tile){
    if(width<=0||height<=0||pixels[2]<=pixels[0]||pixels[3]<=pixels[1])return false;
    for(unsigned i=0;i<4;++i){
        const float x=2*pixels[(i&1)?2:0]/width-1,y=1-2*pixels[(i&2)?3:1]/height;
        float q[4]{};for(unsigned r=0;r<4;++r)q[r]=surface[r]*x+surface[4+r]*y+surface[12+r];
        if(!std::isfinite(q[3])||q[3]<1e-6f)return false;
        for(unsigned k=0;k<3;++k){tile.corners[i][k]=q[k]/q[3];if(!std::isfinite(tile.corners[i][k]))return false;}
    }
    return true;
}
}
