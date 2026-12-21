#pragma once
#include "RMGXRHunterProfile.h"
#include <array>
namespace rmgxr::manual_draw {
struct Parameters { unsigned mode=0;float distance=1.5f,scale=1.f,offsetX=0.f,offsetY=0.f; };
struct State { bool active=false; Parameters rule{}; bool sourceOnly=false; };
inline thread_local State pending{},current{};
inline void Cancel(){pending={};}
// A hidden XR border still clears the game's color buffer. Only explicit
// Hunter exclusions suppress the source draw too. Scope consumes this flag once.
inline RMGXRHunterDrawRoute Route(bool skip, bool sourceOnly) {
    pending.sourceOnly=sourceOnly&&!skip;
    return skip ? RMGXR_HUNTER_DRAW_SKIP : RMGXR_HUNTER_DRAW_DEFAULT;
}
inline void Arm(const hunter_profile::Rule&rule){pending={true,{rule.mode,rule.distance,rule.scale,rule.offsetX,rule.offsetY}};}
class Scope { State previous; public: Scope():previous(current){current=pending;pending={};} ~Scope(){current=previous;} Scope(const Scope&)=delete; Scope&operator=(const Scope&)=delete; };
inline std::array<float,16> WorldTransform(const Parameters&r,float units){std::array<float,16>m{};m[0]=m[5]=m[10]=r.scale;m[15]=1;m[12]=r.offsetX*units;m[13]=r.offsetY*units;m[14]=-(r.distance-1.5f)*units;return m;}
// The anchored raster plane is 4:3; its first two columns already include its half-extents.
inline std::array<float,16> RoomPlane(std::array<float,16> plane,const Parameters& rule,float width,float distance){
    for(unsigned r=0;r<4;++r){
        const float right=plane[r]*(2.f/width);
        const float up=plane[4+r]*(8.f/(3.f*width));
        if(rule.offsetX!=0||rule.offsetY!=0)plane[12+r]+=right*rule.offsetX+up*rule.offsetY;
        plane[12+r]+=plane[8+r]*(distance-rule.distance);
        plane[r]*=2.f/width*rule.scale;
        plane[4+r]*=2.f/width*rule.scale;
    }
    return plane;
}
inline bool ManualClass(unsigned mode){return mode>=8&&mode<=10;}
}
