#pragma once
#include <cmath>
namespace rmgxr::line_geometry {
// RSP lines carry the same homogeneous clip coordinates as triangles.
// Do not infer HUD from primitive type; retain explicit modified raster lines.
template<class Vertex>inline bool World(const Vertex*v,const float*p){
 if(!v||!p)return false;
 for(unsigned i=0;i<16;++i)if(!std::isfinite(p[i]))return false;
 // An affine/orthographic camera has no perspective denominator.
 if(std::abs(p[3])+std::abs(p[7])+std::abs(p[11])<1e-7f)return false;
 for(unsigned i=0;i<2;++i)if((v[i].modify&0xFFFFU)||!std::isfinite(v[i].x)||!std::isfinite(v[i].y)||!std::isfinite(v[i].z)||!std::isfinite(v[i].w)||std::abs(v[i].w)<1e-7f)return false;
 return true;
}
}
