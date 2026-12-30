#pragma once
#include "RMGXRBanjoStaticMap.h"
#include "RMGXRBanjoLevelProfiles.h"
#include <cmath>
namespace rmgxr { namespace banjo_levels {
using banjo_map::extra;using banjo_map::Group;
struct LevelPlan:banjo_map::Plan {
 static constexpr unsigned clampDL=0x3708d0,wrapDL=0x370928;
 std::vector<unsigned>program,sourceEvents,originalPC,eventPositions;
 std::array<unsigned,1025>groupBegin{},groupEnd{};
 std::array<std::bitset<41>,42>selectorEvidence{};unsigned selectorNodes=0;
 // A box used to choose an interior also selects a different exterior.
 // Never expand such alternatives, transparent passes, or wrap-state programs.
 std::bitset<256> interiorBoxes;
 bool extendExterior=false;
 bool Leaf(unsigned a)const{return a>=base&&a<base+profile->gfxCount*8&&!(a&7);}
 const Profile*profile=nullptr;unsigned kind=0,mapID=0,asset=0,failure=0,sorts=0;bool pending=false;double scale=1;std::array<double,3>camera{};
 std::array<Group,1025>groups{};std::bitset<8192>visited;std::bitset<16384>witness,leaves;
 float f(unsigned a)const{float v;unsigned u=w(a);std::memcpy(&v,&u,4);return v;}
 bool CameraInside(unsigned id,bool&inside,bool&uncertain)const{
  return id<profile->camCount&&CameraBox(model+profile->cam+2+14*id,camera,inside,uncertain);
 }
 bool WalkLevel(unsigned p,unsigned depth,std::vector<unsigned>&out,bool collect=false){
  if(depth>32)return false;
  for(;;){
   if(p<geo||p+8>geo+profile->geoBytes||(p&3))return false;
   unsigned key=(p-geo)/4;if(key>=visited.size()||visited[key]||++visitedCount>4096)return false;visited.set(key);
   unsigned op=w(p),next=w(p+4);std::array<int,41>offs{};unsigned n=0;bool emit=true;int selected=-1;unsigned selectorKey=0;
   if(op==3||op==7){int index=h(p+(op==3?8:10));if(index<0||unsigned(index)>=profile->gfxCount||leaves[index])return false;leaves.set(index);out.push_back(base+unsigned(index)*8);}
   else if(op==16){unsigned mode=w(p+8);if(mode!=1&&mode!=2)return false;out.push_back(mode==1?clampDL:wrapDL);}
   else {
    const auto start=out.size();bool uncertain=false;
    if(op==13){offs[0]=h(p+20);n=1;}
    else if(op==6){offs[0]=int(w(p+8));n=1;}
    else if(op==1){
     const int flags=h(p+32);if(flags&~1)return false;double dot=0,uncertainty=.01;
     for(unsigned i=0;i<3;++i){double a=f(p+8+4*i),v=double(f(p+20+4*i))-a;if(!std::isfinite(a)||!std::isfinite(v))return false;dot-=v*(a-camera[i]);uncertainty+=2*std::abs(v);}
     if(!std::isfinite(dot))return false;
     uncertain=std::abs(dot)<=uncertainty;
     offs[0]=h(p+34);offs[1]=int(w(p+36));n=2;
     if(flags&1)selected=dot>=0?1:0;else if(dot<0)std::swap(offs[0],offs[1]);++sorts;
    }else if(op==15){
     n=1;offs[0]=h(p+8);unsigned count=byte(p+10),flags=byte(p+11);if(!count||(flags&~3))return false;bool found=false;
     bool exterior=extendExterior && flags==1;
     for(unsigned i=0;i<count;++i){
      const unsigned id=byte(p+12+i);
      if(id>=profile->camCount)return false;
      if(collect&&(flags&2))interiorBoxes.set(id);
      if(interiorBoxes[id])exterior=false;
     }
     if(!collect&&!exterior){
      for(unsigned i=0;i<count;++i){bool in=false;if(!CameraInside(byte(p+12+i),in,uncertain))return false;found|=in;}
     }
     emit=collect||exterior||(!found&&(flags&1))||(found&&(flags&2));
    }else if(op==8){
     n=1;offs[0]=int(w(p+28));double distance=0;
     for(unsigned i=0;i<3;++i){double v=(double(f(p+16+4*i))-camera[i])*scale;if(!std::isfinite(v))return false;distance+=v*v;}distance=std::sqrt(distance);
     double lo=f(p+12),hi=f(p+8);if(!std::isfinite(lo)||!std::isfinite(hi)||lo<0||lo>=hi)return false;
     uncertain=std::abs(distance-lo)<=2||std::abs(distance-hi)<=2;
     emit=distance>lo&&distance<=hi;
    }else if(op==12){int count=h(p+8),index=h(p+10);if(count<1||count>41||index<1||index>41)return false;n=unsigned(count);selectorKey=unsigned(index);++selectorNodes;for(unsigned i=0;i<n;++i)offs[i]=int(w(p+12+4*i));}
    // REFPOINT has CPU side effects but emits no graphics. Do not rerun them.
    else if(op!=4&&op!=9&&op!=10&&op!=11)return false;
    if(uncertain&&profile->wrapNodes)return false; // Never drop state changes.
    for(unsigned i=0;i<n;++i)if(offs[i]){
     if(offs[i]<8||(offs[i]&3))return false;std::vector<unsigned>child;
     if(!WalkLevel(p+unsigned(offs[i]),depth+1,child,collect))return false;
     const bool local=std::any_of(child.begin(),child.end(),[&](unsigned a){return Leaf(a)&&witness[(a-base)/8];});
     if(collect&&op==12&&local)selectorEvidence[selectorKey].set(i);
     const bool selector=op!=12||local||(!collect&&selectorEvidence[selectorKey][i]);
     if(uncertain||(emit&&selector&&(selected<0||unsigned(selected)==i)))out.insert(out.end(),child.begin(),child.end());
    }
    if(uncertain&&!KeepSubmitted(out,start))return false;
   }
   if(out.size()>2048)return false;if(!next)return true;if(next<8||(next&3)||next>profile->geoBytes||p+next>=geo+profile->geoBytes)return false;p+=next;
  }
 }
 bool Prepare(const unsigned char*r,unsigned size,unsigned task,unsigned length,unsigned pass){
  *this=LevelPlan{};kind=pass;ram=r;bytes=size;root=task;rootBytes=length;failure=1;
  if(!r||pass>1||size<0x400000||(task&7)||(length&7)||!length||length>29600||task>size||length>size-task)return false;
  unsigned descriptor=w(0x382350+0x28)&0x1fffffff;
  if(descriptor<0x36abe0||descriptor>=0x36abe0+sizeof(maps)/sizeof(Map)*24||(descriptor-0x36abe0)%24)return false;
  const Map&entry=maps[(descriptor-0x36abe0)/24];for(unsigned i=0;i<6;++i)if(w(descriptor+4*i)!=entry.words[i])return false;
  mapID=unsigned(h(descriptor));failure=2;if(mapID==1)return false; // Preserve user-confirmed B3/B4 implementation.
  asset=unsigned(h(descriptor+(kind?4:2)));if(!asset)return false;
  for(const auto&candidate:profiles)if(candidate.asset==asset){profile=&candidate;break;}if(!profile)return false;
  failure=3;model=w(0x382350+0x18+4*kind)&0x1fffffff;
  if(model<0x10000||model>size||profile->size>size-model||profile->gfxCount>16384||profile->leaves>1024||Hash(r+model,56)!=profile->headerHash)return false;
  base=model+profile->gfx+8;geo=model+profile->geo;
  if(Hash(r+base,profile->gfxCount*8)!=profile->gfxHash||Hash(r+geo,profile->geoBytes)!=profile->geoHash)return false;
  std::uint64_t cameraHash=1469598103934665603ULL;const auto add=[&](unsigned byteValue){cameraHash=(cameraHash^byteValue)*1099511628211ULL;};add(profile->camCount);
  if(profile->camCount){if(byte(model+profile->cam)!=profile->camCount)return false;for(unsigned i=0;i<profile->camCount;++i)for(unsigned j=0;j<12;++j)add(byte(model+profile->cam+2+14*i+j));}
  if(cameraHash!=profile->camHash)return false;
  scale=f(descriptor+20);if(!std::isfinite(scale)||scale<=0||scale>4)return false;
  failure=4;unsigned candidates=0;
  for(unsigned p=root;p+64<=root+length;p+=8){
   if(w(p)!=0xbc000406||w(p+4)!=model+profile->vtx+24||w(p+8)!=0xbc000806||w(p+12)!=model+profile->texData)continue;
   unsigned at=p+16,animated=0;std::bitset<16>seenSegments;
   while(at+8<=root+length){unsigned segment=(w(at)>>10)&15;if(segment<11||w(at)!=(0xbc000006U|(segment<<10)))break;if(!w(model+44)||seenSegments[segment]||++animated>5)return false;seenSegments.set(segment);at+=8;}
   if(at+32>root+length||w(at)!=0xb7000000||w(at+4)!=1||w(at+8)!=0x06000000||w(at+12)!=0x80370368||w(at+16)!=0xfb000000||(w(at+20)&255)!=255||w(at+24)!=0xbc000c06)return false;
   at+=32;if(profile->geoType&2){if(at+8>root+length||w(at)!=0x06000000||w(at+4)!=0x80370928)return false;at+=8;}
   if(profile->geoType&4){if(at+16>root+length||w(at)!=0x03840010||w(at+8)!=0x03820010)return false;unsigned look=w(at+4)&0x1fffffff;if(look>bytes||bytes-look<32||(w(at+12)&0x1fffffff)!=look+16)return false;at+=16;}
   if(at+8>root+length||w(at)!=0x01060040||++candidates!=1)return false;first=at+8;at=first;
   while(at+8<=root+length&&w(at)==0x06000000){
    unsigned call=w(at+4)&0x1fffffff;if(sourceEvents.size()>=2048)return false;
    if(Leaf(call)){if(original.size()>=1024)return false;unsigned index=(call-base)/8;if(witness[index])return false;witness.set(index);original.push_back(call);originalPC.push_back(at);}
    else if(!profile->wrapNodes||(call!=clampDL&&call!=wrapDL))return false;
    sourceEvents.push_back(call);at+=8;
   }
   if(at+8>root+length||w(at)!=0xbd000000||w(at+4))return false;end=at;
  }
  if(candidates!=1)return false;failure=0;pending=valid=true;return true;
 }
 bool BindMatrix(const float*m){
  pending=false;valid=false;failure=5;
  for(unsigned i=0;i<16;++i){if(!std::isfinite(m[i]))return false;if(i<12||i==15){float expected=i%5==0?(i==15?1.f:float(scale)):0.f;if(std::abs(m[i]-expected)>.00002f)return false;}}
  for(unsigned i=0;i<3;++i){camera[i]=-double(m[12+i])/scale;if(std::abs(m[12+i])>17000||std::abs(camera[i])>30000)return false;}
  failure=6;std::vector<unsigned>evidence;
  if(!WalkLevel(geo,0,evidence,true)||leaves.count()!=profile->leaves)return false;
  // Stateful branches require fully known activation. Current certified wrap
  // assets have no selectors; do not guess unknown state-changing branches.
  if(profile->wrapNodes&&selectorNodes)return false;
  extendExterior=!kind && !profile->wrapNodes && !selectorNodes && banjo_map::ExtendedExterior();
  visited.reset();leaves.reset();visitedCount=0;selectorNodes=0;
  if(!WalkLevel(geo,0,program)||leaves.count()!=profile->leaves)return false;
  for(unsigned i=0;i<program.size();++i)if(Leaf(program[i])){expanded.push_back(program[i]);eventPositions.push_back(i);}
  std::vector<unsigned>ordered;for(auto a:expanded)if(witness[(a-base)/8])ordered.push_back(a);failure=7;if(ordered!=original)return false;
  unsigned eventCursor=0;for(auto a:program)if(eventCursor<sourceEvents.size()&&a==sourceEvents[eventCursor])++eventCursor;if(eventCursor!=sourceEvents.size())return false;
  unsigned cursor=0,begin=0,endEvent=0;std::vector<unsigned>pendingCalls;
  for(unsigned i=0;i<expanded.size();++i){const unsigned a=expanded[i];
   if(cursor<original.size()&&a==original[cursor]){
    if(!pendingCalls.empty()){groupBegin[groupCount]=begin;groupEnd[groupCount]=endEvent;groups[groupCount++]={originalPC[cursor],std::move(pendingCalls)};pendingCalls.clear();}++cursor;
   }else{if(pendingCalls.empty())begin=eventPositions[i];pendingCalls.push_back(a);endEvent=eventPositions[i]+1;if(++extraCount>1024)return false;}
  }
  if(!pendingCalls.empty()){groupBegin[groupCount]=begin;groupEnd[groupCount]=endEvent;groups[groupCount++]={end,std::move(pendingCalls)};}
  originalCount=unsigned(original.size());valid=groupCount>0;failure=0;return true;
 }
};
inline LevelPlan current[2];
}}
