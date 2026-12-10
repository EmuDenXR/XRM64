#pragma once
#include "RMGXRNativeCameraMath.h"
#include <cstdint>
namespace rmgxr::camera {
// Some object banks bake a power-of-two model scale into the projection slot.
// A previously observed unit world lens disambiguates this from homogeneous
// scaling: angular lens/depth slope match after scale removal, depth offset
// stays unchanged. Whole-matrix homogeneous scaling fails that offset proof.
inline bool WorldLensScale(const Matrix&current,const Matrix&reference,Matrix&out){
 // Reject the common already-unit path before matrix scans or logarithms.
 if(!std::isfinite(current[14])||!std::isfinite(reference[14])||current[14]>=-1e-8f||reference[14]>=-1e-8f)return false;
 const float scale=-1/current[14],unit=-1/reference[14];
 if(std::abs(unit-1)>.002f||scale<1.f/64||scale>64||std::abs(scale-1)<.002f)return false;
 for(const auto*m:{&current,&reference})for(float v:*m)if(!std::isfinite(v))return false;
 for(const auto*m:{&current,&reference}){
  for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,10U})if(std::abs((*m)[i])>1e-6f)return false;
  if((*m)[0]<=0||(*m)[5]<=0||(*m)[11]>=-1e-8f||(*m)[14]>=-1e-8f)return false;
 }
 const float power=std::exp2(std::round(std::log2(scale)));
 if(std::abs(scale-power)>power*.002f)return false;
 const auto close=[](float a,float b,float relative){return std::abs(a-b)<=relative*std::max(std::abs(a),std::abs(b))+1e-6f;};
 if(!close(current[0]*scale,reference[0],.005f)||!close(current[5]*scale,reference[5],.005f)||
    !close(current[11],reference[11],.08f)||!close(current[15],reference[15],.08f)||
    std::abs(current[12]*scale-reference[12])>.001f||std::abs(current[13]*scale-reference[13])>.001f)return false;
 out=current;for(unsigned c=0;c<4;++c)for(unsigned r=0;r<3;++r)out[c*4+r]*=scale;
 return true;
}
// World scale references are independent of the latest background/UI lens.
// Four small matrices, no geometry; expire after eight actual source updates.
class UnitWorldLensHistory {
 struct Entry {Matrix lens{};unsigned age=8;};
 std::array<Entry,4> entries{};uint64_t identity=0;unsigned width=0,height=0,next=0;
 void Scope(uint64_t key,unsigned w,unsigned h){if(identity!=key||width!=w||height!=h){Reset();identity=key;width=w;height=h;}}
public:
 void Reset(){entries={};identity=0;width=height=next=0;}
 void EndFrame(bool source){if(source)for(auto&e:entries)if(e.age<8)++e.age;}
 void Observe(uint64_t key,unsigned w,unsigned h,const Matrix&lens){
  Scope(key,w,h);if(w<64||h<64||!std::isfinite(lens[14])||std::abs(lens[14]+1)>.002f)return;
  for(float v:lens)if(!std::isfinite(v))return;
  for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,10U})if(std::abs(lens[i])>1e-6f)return;
  if(lens[0]<=0||lens[5]<=0||lens[11]>=-1e-8f||lens[15]<=0)return;
  for(auto&e:entries){bool same=e.age<8;for(unsigned i=0;i<16&&same;++i)same=std::abs(e.lens[i]-lens[i])<=1e-5f*std::max(1.f,std::abs(lens[i]));if(same){e.lens=lens;e.age=0;return;}}
  entries[next]={lens,0};next=(next+1)%entries.size();
 }
 bool Normalize(uint64_t key,unsigned w,unsigned h,const Matrix&lens,Matrix&out){
  Scope(key,w,h);for(unsigned i=0;i<entries.size();++i){const auto&e=entries[(next+entries.size()-1-i)%entries.size()];if(e.age<8&&WorldLensScale(lens,e.lens,out))return true;}return false;
 }
};
}
