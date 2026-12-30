#pragma once
#include "RMGXRBanjoStaticMap.h"
#include <cmath>
// Exact USA Spiral Mountain translucent asset. No guest writes or retained draws.
namespace rmgxr { namespace banjo_water {
using banjo_map::extra;
struct WaterPlan:banjo_map::Plan {
 bool pending=false;std::array<double,3>camera{};unsigned sorts=0;
 float f(unsigned a)const{float v;unsigned u=w(a);std::memcpy(&v,&u,4);return v;}
 // Called only after WalkWater validated this branch. Accept a single
 // display list, optionally wrapped in one spatial bound, with no siblings.
 bool PlainLeaf(unsigned p)const{
  if(w(p)==13 && !w(p+4))p+=unsigned(h(p+20));
  return w(p)==3 && !w(p+4);
 }
 bool WalkWater(unsigned p,unsigned depth,std::vector<unsigned>&out){
  if(depth>32)return false;
  for(;;){
   if(p<geo||p+10>model+0xd614||(p&3))return false;
   unsigned key=(p-geo)/4;if(key>=visited.size()||visited[key]||++visitedCount>128)return false;visited.set(key);
   const unsigned op=w(p),next=w(p+4);std::array<int,2>offs{};unsigned n=1;bool emit=true;
   if(op==3){int index=h(p+8);if(index<0||index>=742||leaves[index])return false;leaves.set(index);out.push_back(base+unsigned(index)*8);}
   else {
    const auto start=out.size();bool uncertain=false;
    if(op==13)offs[0]=h(p+20);
    else if(op==1){
     if(h(p+32)!=0)return false; // Only stock two-branch ordering, never side selection.
     double dot=0,uncertainty=.01;
     for(unsigned i=0;i<3;++i){double a=f(p+8+4*i),v=double(f(p+20+4*i))-a;if(!std::isfinite(a)||!std::isfinite(v))return false;dot-=v*(a-camera[i]);uncertainty+=2*std::abs(v);}
     if(!std::isfinite(dot))return false;
     uncertain=std::abs(dot)<=uncertainty;
     offs={h(p+34),int(w(p+36))};if(dot<0)std::swap(offs[0],offs[1]);n=2;++sorts;
    }else if(op==15){
     if(byte(p+10)!=1||byte(p+11)!=1||byte(p+12)!=0)return false;
     const unsigned area=model+0xd020;if(byte(area)!=1)return false;bool inside=true;
     if(!CameraBox(area+2,camera,inside,uncertain))return false;
     emit=!inside;offs[0]=h(p+8);
    }else if(op==8){
     double dist=0;for(unsigned i=0;i<3;++i){const double v=double(f(p+16+4*i))-camera[i];if(!std::isfinite(v))return false;dist+=v*v;}dist=std::sqrt(dist);
     const double lo=f(p+12),hi=f(p+8);if(!std::isfinite(lo)||!std::isfinite(hi)||lo<0||lo>=hi)return false;
     uncertain=std::abs(dist-lo)<=2||std::abs(dist-hi)<=2;
     emit=dist>lo&&dist<=hi;offs[0]=int(w(p+28));
    }else return false;
    bool purePair=uncertain&&op==1&&offs[0]&&offs[1];
    for(unsigned i=0;i<n;++i)if(offs[i]){
     if(offs[i]<8||(offs[i]&3))return false;
     std::vector<unsigned>child;if(!WalkWater(p+unsigned(offs[i]),depth+1,child))return false;
     if(purePair)purePair=child.size()==1&&PlainLeaf(p+unsigned(offs[i]));
     if(uncertain||emit)out.insert(out.end(),child.begin(),child.end());
    }
    // Spiral Mountain's garden fence crosses a sort plane at Y=62.5.
    // A pure sort always draws both leaves. Use the plane sign unless
    // the submitted pair already determines their order.
    if(purePair&&(!witness[(out[start]-base)/8]||!witness[(out[start+1]-base)/8]))uncertain=false;
    if(uncertain&&!KeepSubmitted(out,start))return false;
   }
   if(out.size()>32)return false;
   if(!next)return true;if(next<8||(next&3)||next>0x5e4||p+next>=model+0xd614)return false;p+=next;
  }
 }
 bool Prepare(const unsigned char*r,unsigned size,unsigned task,unsigned length){
  *this=WaterPlan{};ram=r;bytes=size;root=task;rootBytes=length;
  if(!r||size<0x400000||(task&7)||(length&7)||!length||length>29600||task>size||length>size-task)return false;
  if(w(0x382350+0x28)!=0x8036abe0||h(0x36abe0)!=1||h(0x36abe4)!=0x14d0||w(0x36abf4)!=0x3f800000)return false;
  model=w(0x382350+0x1c)&0x1fffffff;
  if(model<0x10000||model+0xd614>bytes||w(model)!=0xb||w(model+4)!=0xd030||w(model+8)!=0x00380002||w(model+12)!=0x7d00||w(model+16)!=0x9438||w(model+32)!=0xd020||w(model+40)||w(model+44)||w(model+48)!=0x017102a0)return false;
  base=model+0x7d08;geo=model+0xd030;
  const int bounds[6]={2200,-500,4000,5300,100,7000};if(byte(model+0xd020)!=1)return false;for(unsigned i=0;i<6;++i)if(h(model+0xd022+2*i)!=bounds[i])return false;
  if(w(base-8)!=742||Hash(r+base,742*8)!=0xda312f0a3e0ac8b0ULL||Hash(r+geo,0x5e4)!=0x3b0b56639bf34a9aULL||w(model+0x3c)!=0x000a0000)return false;
  // Bind the complete retail map setup, push and matching pop, including an
  // empty leaf span. Passing this setup preserves top-level distance/hide gates.
  unsigned candidates=0;
  for(unsigned p=root;p+64<=root+length;p+=8){
   if(w(p)!=0xbc000406||w(p+4)!=model+0x9450||w(p+8)!=0xbc000806||w(p+12)!=model+0xe0)continue;
   if(w(p+16)!=0xb7000000||w(p+20)!=1||w(p+24)!=0x06000000||w(p+28)!=0x80370368||w(p+32)!=0xfb000000||w(p+36)!=0xffffffff||w(p+40)!=0xbc000c06||w(p+48)!=0x06000000||w(p+52)!=0x80370928||w(p+56)!=0x01060040)return false;
   if(++candidates!=1)return false;first=p+64;unsigned a=first;
   while(a+8<=root+length&&w(a)==0x06000000){unsigned call=w(a+4);if(call<base||call>=base+742*8||(call&7)||original.size()>=32)return false;unsigned ix=(call-base)/8;if(witness[ix])return false;witness.set(ix);original.push_back(call);a+=8;}
   if(a+8>root+length||w(a)!=0xbd000000||w(a+4))return false;end=a;
  }
  if(candidates!=1)return false;pending=valid=true;return true;
 }
 bool BindMatrix(const float*m){
  pending=false;valid=false;
  for(unsigned i=0;i<16;++i)if(!std::isfinite(m[i]))return false;
  for(unsigned i=0;i<16;++i)if(i<12||i==15){const float expected=i%5==0?1.f:0.f;if(std::abs(m[i]-expected)>.00002f)return false;}
  for(unsigned i=0;i<3;++i){camera[i]=-double(m[12+i]);if(std::abs(camera[i])>17000)return false;}
  if(!WalkWater(geo,0,expanded)||leaves.count()!=32)return false;
  std::vector<unsigned>ordered;for(auto a:expanded)if(witness[(a-base)/8])ordered.push_back(a);if(ordered!=original)return false;
  unsigned cursor=0;std::vector<unsigned>pendingCalls;
  for(auto a:expanded){if(cursor<original.size()&&a==original[cursor]){if(!pendingCalls.empty()){groups[groupCount++]={first+cursor*8,std::move(pendingCalls)};pendingCalls.clear();}++cursor;}else{pendingCalls.push_back(a);if(++extraCount>32)return false;}}
  if(!pendingCalls.empty())groups[groupCount++]={end,std::move(pendingCalls)};
  originalCount=unsigned(original.size());valid=groupCount>0;return valid;
 }
};
inline WaterPlan current;
}}
