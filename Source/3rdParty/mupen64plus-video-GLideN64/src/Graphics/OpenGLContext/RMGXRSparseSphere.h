#pragma once
#include "RMGXRNativeCameraMath.h"
#include "RMGXRSparseMotion.h"
namespace rmgxr::sparse_sphere {
using Vector=std::array<float,3>;
struct Basis{Vector d{},x{},y{};};
// Concentric square -> disk has constant area Jacobian pi/4. Mapping the disk
// with z=1-r^2 gives hemisphere area Jacobian 2: no longitude pole crowding.
inline Basis Hemisphere(float x,float y,unsigned symmetry){
 float dx=0,dy=0;if(std::abs(x)>1e-8f||std::abs(y)>1e-8f){float r,theta;if(std::abs(x)>std::abs(y)){r=x;theta=.785398163397f*y/x;}else{r=y;theta=1.57079632679f-.785398163397f*x/y;}dx=r*std::cos(theta);dy=r*std::sin(theta);}
 const float r2=std::clamp(dx*dx+dy*dy,0.f,1.f),k=std::sqrt(2-r2);Vector d{dx*k,dy*k,1-r2};const float length=std::sqrt(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]);for(float&v:d)v/=length;
 const float a=1/(1+d[2]);Basis b{d,{1-d[0]*d[0]*a,-d[0]*d[1]*a,-d[0]},{-d[0]*d[1]*a,1-d[1]*d[1]*a,-d[1]}};
 for(auto*v:{&b.d,&b.x,&b.y}){if(symmetry==1){(*v)[0]=-(*v)[0];(*v)[2]=-(*v)[2];}else if(symmetry==2){(*v)[1]=-(*v)[1];(*v)[2]=-(*v)[2];}else if(symmetry==3){(*v)[0]=-(*v)[0];(*v)[1]=-(*v)[1];}}
 return b;
}
inline Basis Sample(float u,float v,unsigned side,unsigned copy){
 u-=std::floor(u);v-=std::floor(v);const unsigned tile=copy/4;
 return Hemisphere(2*(u+tile%side)/side-1,2*(v+tile/side)/side-1,copy%4);
}
inline std::array<float,2> Pan(const sparse_motion::Pose&p,float width,float height){const float x=p.x-width*.5f,y=p.y-height*.5f;return {p.c*x+p.s*y+width*.5f,-p.s*x+p.c*y+height*.5f};}
inline camera::Matrix Rotation(const sparse_motion::Pose&p,float width,float height,unsigned columns,unsigned rows){
 const auto pan=Pan(p,width,height);const float yaw=pan[0]*6.28318530718f/(width*columns),pitch=-pan[1]*3.14159265359f/(height*rows),cy=std::cos(yaw),sy=std::sin(yaw),cx=std::cos(pitch),sx=std::sin(pitch);
 const camera::Matrix y{cy,0,sy,0,0,1,0,0,-sy,0,cy,0,0,0,0,1},x{1,0,0,0,0,cx,sx,0,0,-sx,cx,0,0,0,0,1},z{p.c,-p.s,0,0,p.s,p.c,0,0,0,0,1,0,0,0,0,1};return camera::Multiply(z,camera::Multiply(x,y));
}
}
