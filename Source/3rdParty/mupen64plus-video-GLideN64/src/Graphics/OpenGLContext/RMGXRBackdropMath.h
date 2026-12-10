#pragma once
#include "RMGXRNativeCameraMath.h"
#include <cstdint>
namespace rmgxr::backdrop {
struct LensCache{
 camera::Matrix inverse{};uint64_t identity=0;bool valid=false;
 void Reset(){inverse={};identity=0;valid=false;}
 void Observe(uint64_t key,const camera::Matrix&lens){identity=key;inverse=lens;valid=true;}
 bool Get(uint64_t key,camera::Matrix&out){if(identity!=key){Reset();return false;}if(!valid)return false;out=inverse;return true;}
};
// Invert the live 2D projective map (source X,Y,1 -> eye X,Y,W).
// Extend only vertices on authored screen edges; interior features do not move.
inline bool CoverBounds(const camera::Matrix&m,std::array<float,4>&out){
 double a[3][6]{};const unsigned rows[]={0,1,3},cols[]={0,1,3};
 for(unsigned r=0;r<3;++r){for(unsigned c=0;c<3;++c)a[r][c]=m[cols[c]*4+rows[r]];a[r][r+3]=1;}
 for(unsigned c=0;c<3;++c){unsigned pivot=c;for(unsigned r=c+1;r<3;++r)if(std::abs(a[r][c])>std::abs(a[pivot][c]))pivot=r;
  if(!std::isfinite(a[pivot][c])||std::abs(a[pivot][c])<1e-9)return false;
  for(unsigned k=0;k<6;++k)std::swap(a[c][k],a[pivot][k]);const double d=a[c][c];for(unsigned k=0;k<6;++k)a[c][k]/=d;
  for(unsigned r=0;r<3;++r)if(r!=c){const double f=a[r][c];for(unsigned k=0;k<6;++k)a[r][k]-=f*a[c][k];}
 }
 out={-1,1,-1,1};
 for(float x:{-1.f,1.f})for(float y:{-1.f,1.f}){
  const double w=a[2][3]*x+a[2][4]*y+a[2][5];if(!std::isfinite(w)||w<=1e-6)return false;
  const double sx=(a[0][3]*x+a[0][4]*y+a[0][5])/w,sy=(a[1][3]*x+a[1][4]*y+a[1][5])/w;
  if(!std::isfinite(sx)||!std::isfinite(sy)||std::abs(sx)>64||std::abs(sy)>64)return false;
  out[0]=std::min(out[0],float(sx)-.02f);out[1]=std::max(out[1],float(sx)+.02f);
  out[2]=std::min(out[2],float(sy)-.02f);out[3]=std::max(out[3],float(sy)+.02f);
 }
 return true;
}
// Source raster NDC -> game-view ray -> runtime eye clip. Rays have w=0,
// so head translation and IPD never add parallax to a distant backdrop.
inline bool RotationOnly(const camera::Matrix&inverseLens,const camera::Matrix&eye,camera::Matrix&out){
 for(float v:inverseLens)if(!std::isfinite(v))return false;
 for(float v:eye)if(!std::isfinite(v))return false;
 camera::Matrix rays{};
 for(unsigned r=0;r<3;++r){rays[r]=inverseLens[r];rays[4+r]=inverseLens[4+r];rays[12+r]=inverseLens[12+r];}
 if(std::abs(rays[0])<1e-8f||std::abs(rays[5])<1e-8f||std::abs(rays[14])<1e-8f)return false;
 out=camera::Multiply(eye,rays);return true;
}
}
