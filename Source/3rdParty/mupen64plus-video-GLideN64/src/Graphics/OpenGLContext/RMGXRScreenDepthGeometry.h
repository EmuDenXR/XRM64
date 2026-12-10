#pragma once
#include "RMGXRNativeCameraMath.h"
#include <array>
#include <cstdint>
namespace rmgxr::screen_depth {
struct Scene {
 bool valid=false;std::uint64_t frame=0,game=0;unsigned color=0,depth=0;
 std::array<camera::Matrix,2>clip{};camera::Matrix inverse{};
 bool Matches(std::uint64_t f,std::uint64_t g,unsigned c,unsigned d)const{return valid&&f==frame&&g==game&&c==color&&d==depth;}
};
inline bool Viewport(const float*s,const float*t,std::array<float,4>&out){
 for(unsigned i=0;i<2;++i)if(!std::isfinite(s[i])||!std::isfinite(t[i])||s[i]<=.001f)return false;
 out={1/s[0],-1/s[1],-t[0]/s[0],t[1]/s[1]};return true;
}
struct Point {float x,y,z,w;unsigned modified;};
inline std::array<Point,6>diagnosticPoints{};
inline bool Quad(const Point*points,unsigned count,unsigned xyMask,unsigned zMask){
 if(!points||count!=6)return false;float depth=0,minX=1e30f,maxX=-1e30f,minY=1e30f,maxY=-1e30f;
 for(unsigned i=0;i<count;++i){const auto&v=points[i];for(float n:{v.x,v.y,v.z,v.w})if(!std::isfinite(n))return false;
  if(!(v.modified&xyMask)||(v.modified&zMask)||v.w<=.00001f||v.w>1e9f||std::abs(v.x)>32768||std::abs(v.y)>32768)return false;
  minX=std::min(minX,v.x);maxX=std::max(maxX,v.x);minY=std::min(minY,v.y);maxY=std::max(maxY,v.y);
  const float current=v.z/v.w;if(current<-.9999f||current>.9999f)return false;
  if(!i)depth=current;else if(std::abs(current-depth)>.00002f)return false;
 }
 return maxX>minX&&maxY>minY;
}
inline bool SameLens(const camera::Matrix&a,const camera::Matrix&b){for(unsigned i=0;i<16;++i)if(!std::isfinite(a[i])||!std::isfinite(b[i])||std::abs(a[i]-b[i])>std::max(1.f,std::max(std::abs(a[i]),std::abs(b[i])))*.0002f)return false;return true;}
}
