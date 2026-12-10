#pragma once
#include "RMGXRNativeCameraMath.h"
namespace rmgxr::billboard {
using Vec=std::array<float,3>;
inline bool Normalize(Vec& v){float n=std::sqrt(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);if(!std::isfinite(n)||n<.001f)return false;for(auto&x:v)x/=n;return true;}
inline Vec Cross(Vec a,Vec b){return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};}
// One common orientation for both eyes. Rotate around the ORIGINAL object origin,
// not each triangle's bounds: split trees and split Bob-omb textures stay joined.
inline bool Face(const Vec& center,const Vec& head,float oldCos,float oldSin,bool upright,camera::Matrix& out){
    Vec forward{head[0]-center[0],upright?0:head[1]-center[1],head[2]-center[2]};
    if(!Normalize(forward))return false;
    Vec right=Cross({0,1,0},forward);
    if(!Normalize(right)){right={1,0,0};if(std::abs(forward[0])>.9f)right={0,0,1};right=Cross(right,forward);if(!Normalize(right))return false;}
    Vec up=Cross(forward,right);if(!Normalize(up))return false;
    out={};out[15]=1;
    for(int r=0;r<3;++r){out[r]=right[r]*oldCos-up[r]*oldSin;out[4+r]=right[r]*oldSin+up[r]*oldCos;out[8+r]=forward[r];
        out[12+r]=center[r]-(out[r]*center[0]+out[4+r]*center[1]+out[8+r]*center[2]);}
    return true;
}
} // namespace rmgxr::billboard
