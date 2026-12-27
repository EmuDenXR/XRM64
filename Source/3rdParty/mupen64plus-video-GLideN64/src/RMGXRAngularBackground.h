#pragma once
#include <array>
#include <cmath>
namespace rmgxr::angular_background {
// Settings defaults are 20m width, 20m distance, width-derived 4:3 height.
// Relative tangent-plane dimensions, independent of eye translation and pose.
inline std::array<float,2> Scale(float width,float height,float distance){
 if(!std::isfinite(width)||!std::isfinite(height)||!std::isfinite(distance)||width<=0||height<=0||distance<=0)return {1,1};
 const float x=width/distance,y=(height/distance)*(4.f/3.f);
 return std::isfinite(x)&&std::isfinite(y)&&x>0&&y>0?std::array<float,2>{x,y}:std::array<float,2>{1,1};
}
// Copy the same authored source aperture in angular space. Source-space
// fragment scissor stays unchanged; adjacent copies meet at the same ray.
using Matrix=std::array<float,16>;
inline Matrix Tile(const Matrix& m,const std::array<float,2>& scale,const std::array<float,4>& aperture,int copy){
 if(scale[0]==1.f&&scale[1]==1.f&&copy==0)return m;
 const float width=aperture[2]-aperture[0],height=aperture[3]-aperture[1];
 if(!std::isfinite(width)||!std::isfinite(height)||width<=0||height<=0||
    !std::isfinite(scale[0])||!std::isfinite(scale[1])||scale[0]<=0||scale[1]<=0)return m;
 const float cx=(aperture[0]+aperture[2])*.5f,cy=(aperture[1]+aperture[3])*.5f;
 const float shiftX=(1.f-scale[0])*cx+copy*width*scale[0],shiftY=(1.f-scale[1])*cy;
 Matrix out=m;
 for(unsigned r=0;r<4;++r){out[r]=m[r]*scale[0];out[4+r]=m[4+r]*scale[1];out[12+r]=m[12+r]+m[r]*shiftX+m[4+r]*shiftY;}
 for(float v:out)if(!std::isfinite(v))return m;
 return out;
}
}