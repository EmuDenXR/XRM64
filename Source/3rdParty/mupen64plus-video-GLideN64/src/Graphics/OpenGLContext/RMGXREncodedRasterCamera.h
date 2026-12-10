#pragma once
#include <cmath>
#include <initializer_list>
namespace rmgxr::encoded_raster {
// A canonical +W / reflected-Y lens with an affine homogeneous model bank.
// Recover its source-screen contract without inferring UI from a game name.
inline bool Camera(const float*p,const float*m){
 if(!p||!m||!(p[11]>0)||!(p[5]<0)||!(m[15]>=2)||p[15]!=0)return false;for(unsigned i=0;i<16;++i)if(!std::isfinite(p[i])||!std::isfinite(m[i]))return false;
 for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,12U,13U,15U})if(std::abs(p[i])>1e-5f)return false;
 if(p[0]<=0||p[5]>=0||p[11]<=0||p[10]<=p[11]||p[14]>=0)return false;
 return std::abs(m[3])+std::abs(m[7])+std::abs(m[11])<1e-5f&&m[15]>=2&&m[15]<=65536;
}
struct MenuEvidence{
 unsigned draws=0;bool blocked=false,cleared=false;
 void Reset(){*this={};}
 void Begin(){Reset();cleared=true;}
 void Observe(bool camera,bool depth){++draws;blocked|=!camera||depth;}
 bool Complete(bool depthWorld)const{return cleared&&draws>=4&&!blocked&&!depthWorld;}
};
}
