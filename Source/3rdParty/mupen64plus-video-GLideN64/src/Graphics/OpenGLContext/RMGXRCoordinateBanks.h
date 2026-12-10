#pragma once
#include "RMGXRNativeCameraMath.h"
#include <cstdint>
namespace rmgxr::coordinate_banks {
using camera::Matrix;
inline bool Same(const Matrix&a,const Matrix&b){for(unsigned i=0;i<16;++i)if(std::abs(a[i]-b[i])>1e-5f*std::max(1.f,std::abs(a[i])))return false;return true;}
inline bool Translation(const Matrix&m){for(unsigned i=0;i<16;++i){if(!std::isfinite(m[i]))return false;if(i>=12&&i<=14)continue;if(std::abs(m[i]-(i%5==0?1.f:0.f))>.0001f)return false;}return true;}
// Quantized proper rigid camera motion may include yaw, pitch and roll.
// Both coordinate banks must carry the same basis.
inline bool Rigid(const Matrix&m){
 for(float v:m)if(!std::isfinite(v))return false;
 for(unsigned i:{3U,7U,11U})if(std::abs(m[i])>.0001f)return false;
 if(std::abs(m[15]-1)>.0001f)return false;
 for(unsigned a=0;a<3;++a)for(unsigned b=a;b<3;++b){float dot=0;for(unsigned i=0;i<3;++i)dot+=m[a*4+i]*m[b*4+i];if(std::abs(dot-(a==b?1.f:0.f))>.005f)return false;}
 const float det=m[0]*(m[5]*m[10]-m[6]*m[9])-m[4]*(m[1]*m[10]-m[2]*m[9])+m[8]*(m[1]*m[6]-m[2]*m[5]);return det>.99f;
}
struct PlaneEvidence {
 float lo[3]{1e30f,1e30f,1e30f},hi[3]{-1e30f,-1e30f,-1e30f};
 void Add(const Matrix&p,const Matrix&m,float x,float y,float w){
  const float view[3]{x/p[0]-m[12],y/p[5]-m[13],w-m[14]};
  for(unsigned axis=0;axis<3;++axis){float v=0;for(unsigned j=0;j<3;++j)v+=m[axis*4+j]*view[j];lo[axis]=std::min(lo[axis],v);hi[axis]=std::max(hi[axis],v);}
 }
 bool Ground()const{return hi[0]-lo[0]>1&&hi[2]-lo[2]>1&&hi[1]-lo[1]<=std::max(.01f,.002f*std::max(hi[0]-lo[0],hi[2]-lo[2]));}
};
inline bool SameBasis(const Matrix&a,const Matrix&b){for(unsigned i=0;i<12;++i)if(std::abs(a[i]-b[i])>.0001f)return false;return true;}
inline bool Lens(const Matrix&p){for(float x:p)if(!std::isfinite(x))return false;for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,12U,13U,15U})if(std::abs(p[i])>.0001f)return false;return p[0]>0&&std::abs(p[5])>.01f&&std::abs(p[11]-1)<.0001f&&p[14]<0;}
// A planar world and a differently sized object bank may use identical angular
// lenses but independent clipping ranges. Clipping distances alone are never
// evidence of units. Require a shared anchor consistent across source updates.
inline bool Angular(const Matrix&a,const Matrix&b){if(!Lens(a)||!Lens(b))return false;for(unsigned i:{0U,5U,11U})if(std::abs(a[i]-b[i])>.0001f)return false;return true;}
class History {
 struct Relation {uint64_t key=0;Matrix reference{},bank{};float scale=0;bool valid=false;};
 std::array<Relation,8> relations{};unsigned relationNext=0;
 void Forget(uint64_t key,const Matrix&reference){for(auto&r:relations)if(r.valid&&r.key==key&&Same(r.reference,reference))r.valid=false;}
 void Remember(uint64_t key,const Matrix&reference,const Matrix&bank,float scale){for(auto&r:relations)if(r.valid&&r.key==key&&Same(r.reference,reference)&&Angular(r.bank,bank)){r={key,reference,bank,scale,true};return;}relations[relationNext]={key,reference,bank,scale,true};relationNext=(relationNext+1)%relations.size();}

 struct Entry {uint64_t key=0,frame=0,proofFrame=0;Matrix reference{},base{},bank{},last{};float scale=0,residual=0;unsigned hits=0;bool present=false,seed=false;};
 std::array<Entry,4> entries{};unsigned next=0;
 Entry& Get(uint64_t key){for(auto&e:entries)if(e.present&&e.key==key)return e;auto&e=entries[next];next=(next+1)%entries.size();e={};e.present=true;e.key=key;return e;}
public:
 void Reset(){entries={};relations={};next=relationNext=0;}
 void Observe(uint64_t key,uint64_t frame,const Matrix&p,const Matrix&m,bool ground,bool anchor){
  if(!Lens(p)||!Rigid(m))return;auto&e=Get(key);
  if(ground){if(e.frame!=frame){if(!Same(e.reference,p)||frame-e.frame>4){e.hits=0;e.seed=false;e.scale=0;for(const auto&r:relations)if(r.valid&&r.key==key&&Same(r.reference,p)){e.bank=r.bank;e.scale=r.scale;e.hits=3;e.seed=true;break;}}e.reference=p;e.base=m;e.frame=frame;}return;}
  if(!anchor||!SameBasis(e.base,m)||e.frame!=frame||Same(e.reference,p)||e.base[14]<1)return;
  if(std::abs(p[0]-e.reference[0])>.0001f||std::abs(p[5]-e.reference[5])>.0001f)return;
  const float ratio=m[14]/e.base[14];if(ratio<2||ratio>64)return;const float scale=std::exp2(std::round(std::log2(ratio)));
  const float delta[3]{m[12]/scale-e.base[12],m[13]/scale-e.base[13],m[14]/scale-e.base[14]};float local[3]{};
  for(unsigned axis=0;axis<3;++axis)for(unsigned j=0;j<3;++j)local[axis]+=e.base[axis*4+j]*delta[j];
  if(std::abs(local[0])>.08f||std::abs(local[2])>.08f)return;
  const float residual=local[1];
  if(e.seed&&(!Angular(e.bank,p)||e.scale!=scale||(e.hits<3&&std::abs(e.residual-residual)>.125f))){Forget(key,e.reference);e.hits=0;e.seed=false;}
  if(!e.seed){e.bank=p;e.scale=scale;e.residual=residual;e.last=e.base;e.proofFrame=frame;e.seed=true;e.hits=1;return;}
  if(frame==e.proofFrame)return;
  e.proofFrame=frame;
  e.hits=std::min(e.hits+1,3U);e.last=e.base;e.proofFrame=frame;if(e.hits>=3)Remember(key,e.reference,p,e.scale);
 }
 float Scale(uint64_t key,uint64_t frame,const Matrix&p,float minW)const{for(const auto&e:entries)if(e.present&&e.key==key&&e.frame==frame&&e.hits>=3&&Angular(e.bank,p)&&!Same(e.reference,p)&&minW/e.scale>e.base[14]*.25f)return 1/e.scale;return 1;}
};
inline void ScaleView(Matrix&inverse,float scale){for(unsigned c=0;c<4;++c)for(unsigned r=0;r<3;++r)inverse[c*4+r]*=scale;}
}
