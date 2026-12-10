#pragma once
#include <array>
#include <cmath>
#include <algorithm>
namespace rmgxr::relief_panel {
// Source-camera UI models: horizontal screen axis, vertical screen axis and
// a separate, shallow extrusion axis. No world/view rotation is baked into P.
inline bool Camera(const float*p,const float*m){
 for(unsigned i=0;i<16;++i)if(!std::isfinite(p[i])||!std::isfinite(m[i]))return false;
 for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,12U,13U,15U})if(std::abs(p[i])>1e-5f)return false;
 if(p[0]>=0||p[5]<=0||std::abs(p[11]-1)>1e-5f||p[10]<=1||p[14]>=0)return false;
 for(unsigned i:{1U,2U,3U,4U,7U,8U,11U})if(std::abs(m[i])>1e-5f)return false;
 const float s=-m[0];return s>0&&std::abs(m[15]-1)<1e-5f&&
  std::abs(m[5]-m[10])<s*.001f&&std::abs(m[6]+m[9])<s*.001f&&std::abs(m[5]*m[5]+m[6]*m[6]-s*s)<s*s*.002f;
}
struct State {
 bool ready=false;unsigned target=0;std::array<float,16>projection{},model{};
 void Reset(){*this={};}
 bool Matches(unsigned color,const float*p,const float*m)const{
  return ready&&target==color&&std::equal(projection.begin(),projection.end(),p)&&std::equal(model.begin(),model.end(),m);
 }
 void Seed(unsigned color,const float*p,const float*m){ready=true;target=color;std::copy_n(p,16,projection.begin());std::copy_n(m,16,model.begin());}
};
}
