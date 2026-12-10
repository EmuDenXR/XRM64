#pragma once
#include <array>
#include <cmath>
#include <algorithm>
namespace rmgxr::backdrop_screen {
// Per-source-frame value snapshot from the host. No image or callback ownership.
struct State { bool enabled=false;std::array<std::array<float,16>,2> clip{};unsigned copies=0;float parallax=1; };
inline State current{};
inline void Set(bool enabled,const float (&clip)[2][16],unsigned copies=0,float parallax=1){
    current={};current.copies=std::min(copies,16u);current.parallax=std::isfinite(parallax)?std::clamp(parallax,0.f,3.f):1.f;if(!enabled)return;
    for(unsigned e=0;e<2;++e){bool nonzero=false;for(unsigned i=0;i<16;++i){
        if(!std::isfinite(clip[e][i]))return;
        current.clip[e][i]=clip[e][i];nonzero|=clip[e][i]!=0;
    }if(!nonzero)return;}
    current.enabled=true;
}
}
