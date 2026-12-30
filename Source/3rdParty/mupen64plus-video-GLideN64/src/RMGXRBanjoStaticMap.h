#pragma once
#include <array>
#include <cstdlib>
#include <vector>
#include <bitset>
#include <cstring>
#include <cstdint>
#include <algorithm>
#include <cmath>
// Narrow opt-in USA 1.0 static-map experiment. No guest code/data writes,
// retained frame geometry, callbacks, actor admission or fade changes.
namespace rmgxr { namespace banjo_map {
// Take one snapshot for the whole task, including water and exterior.
inline int (*readLiveMode)()=nullptr;
inline thread_local int liveMode=-1;
// New game-profile master. Explicit component flags retain diagnostic A/B
// control; the profile and common switches always take priority when disabled.
inline bool VisibilityRequested(const char*component){
 const auto one=[](const char*s){return s&&s[0]=='1'&&!s[1];};
 const char*common=std::getenv("RMG_XR_GAME_VISIBILITY_FIXES");
 const char*profile=std::getenv("RMG_XR_BANJO_WORLD_CULL");
 if((common&&!one(common))||liveMode==0||(liveMode<0&&profile&&!one(profile)))return false;
 const char*specific=std::getenv(component);
 return specific?one(specific):(liveMode>0||one(profile));
}
// Match the existing preparation gate once per task. Non-Banjo tasks
// never own plans, including when the previous ROM was Banjo-Kazooie.
inline bool TaskEligible(const char* rom, bool f3dex) {
 return f3dex && rom && std::strcmp(rom, "Banjo-Kazooie")==0;
}
template<class Map,class Water,class Levels>
inline bool HasAnchors(const Map& map,const Water& water,const Levels& levels) {
 if (map.valid || water.valid || water.pending) return true;
 for (const auto& p:levels) if (p.valid || p.pending) return true;
 return false;
}
// Spiral Mountain's single camera box suppresses distant outdoor
// terrain while the original camera is near the house. An elevated XR
// view can see both at once. Only extend this exact opaque map when
// both terrain and extended-object visibility are enabled.
inline bool ExtendedExterior() {
 const char*props=std::getenv("RMG_XR_KAZOOIE_CULL");
 return (liveMode>0 || (props && !std::strcmp(props,"1"))) && VisibilityRequested("RMG_XR_BANJO_STATIC_MAP");
}
inline bool extra=false;
struct Group {unsigned anchor=0;std::vector<unsigned> calls;};
struct Plan {
 const unsigned char*ram=nullptr;unsigned bytes=0,model=0,base=0,geo=0,first=0,end=0,root=0,rootBytes=0;
 unsigned originalCount=0,extraCount=0,visitedCount=0,groupIndex=0;bool valid=false,cameraOutsideWitness=false,includeExterior=false;
 std::array<Group,301>groups{};unsigned groupCount=0;
 std::vector<unsigned>original,expanded;std::bitset<4096>visited;std::bitset<6791>witness,leaves;
 unsigned w(unsigned a)const{unsigned v=0;if(a<=bytes&&bytes-a>=4)std::memcpy(&v,ram+a,4);return v;}
 int h(unsigned a)const{short v=0;if((a^2)<=bytes&&bytes-(a^2)>=2)std::memcpy(&v,ram+(a^2),2);return v;}
 unsigned byte(unsigned a)const{return (a^3)<bytes?ram[a^3]:0;}
 bool CameraBox(unsigned area,const std::array<double,3>&camera,bool&inside,bool&uncertain)const{
  bool nearEdge=false;
  inside=true;
  for(unsigned i=0;i<3;++i){
   const int lo=h(area+2*i),hi=h(area+6+2*i);
   if(lo>hi||!std::isfinite(camera[i]))return false;
   nearEdge|=std::abs(camera[i]-lo)<=2||std::abs(camera[i]-hi)<=2;
   inside&=camera[i]>=lo-2&&camera[i]<=hi+2;
  }
  // A different axis may already exclude the camera unambiguously.
  uncertain|=inside&&nearEdge;
  return true;
 }
 // Near a camera, ordering or distance boundary, the rounded model
 // matrix cannot decide which side the game chose. Keep only the
 // submitted leaves of that branch, in the game's own order. Siblings
 // still use their normal expansion. Never replay a previous frame.
 bool KeepSubmitted(std::vector<unsigned>&out,std::size_t start)const{
  std::bitset<16384> branch;
  for(auto i=start;i<out.size();++i){
   const unsigned offset=out[i]-base;
   if((offset&7)||offset/8>=branch.size())return false;
   branch.set(offset/8);
  }
  out.resize(start);
  for(unsigned call:original){
   const unsigned offset=call-base;
   if((offset&7)||offset/8>=branch.size())return false;
   if(branch[offset/8])out.push_back(call);
  }
  return true;
 }
 static std::uint64_t Hash(const unsigned char*p,unsigned n){std::uint64_t h=1469598103934665603ULL;for(unsigned i=0;i<n;++i)h=(h^p[i])*1099511628211ULL;return h;}
 bool Walk(unsigned p,unsigned depth,std::vector<unsigned>&out,bool collect=false){
  if(depth>32)return false;
  for(;;){
   if(p<geo||p+32>geo+0x3074+32||(p&3)||p>=bytes)return false;
   const unsigned key=(p-geo)/4;if(key>=visited.size()||visited[key]||++visitedCount>2048)return false;visited.set(key);
   const unsigned op=w(p),next=w(p+4);
   if(op==3){const int index=h(p+8);if(index<0||index>=6791||leaves[index])return false;leaves.set(index);out.push_back(base+unsigned(index)*8);}
   else if(op==13||op==15||op==8||op==12){
    std::array<int,32>offsets{};unsigned n=1;
    if(op==13)offsets[0]=h(p+20);else if(op==15){
     // All CAMERA commands in this hashed opaque asset test the same area 0,
     // OUTSIDE predicate. A retail leaf beneath any one proves this exact
     // predicate for the submitted map draw, without reading mutable CPU globals.
     if(byte(p+10)!=1||byte(p+11)!=1||byte(p+12)!=0)return false;
     offsets[0]=h(p+8);
    }else if(op==8)offsets[0]=int(w(p+28));
    else {const int k=h(p+8);if(k<1||k>32||h(p+10)<1||h(p+10)>41)return false;n=unsigned(k);for(unsigned i=0;i<n;++i)offsets[i]=int(w(p+12+4*i));}
    for(unsigned i=0;i<n;++i)if(offsets[i]){
     if(offsets[i]<8||(offsets[i]&3))return false;
     std::vector<unsigned>child;if(!Walk(p+unsigned(offsets[i]),depth+1,child,collect))return false;
     const bool localWitness=std::any_of(child.begin(),child.end(),[&](unsigned a){return witness[(a-base)/8];});
     if(collect&&op==15&&localWitness)cameraOutsideWitness=true;
     // Spiral Mountain's small grass surface (selector 2) is inside
     // a camera-culled box. The detailed alternative (selector 1) is
     // at the root, so it can already be present outside that box.
     // Fill the gap only in this fingerprinted asset, when neither was
     // submitted. Never combine the two or guess other selector values.
     const bool grass=!collect && includeExterior && op==12 && p==geo+0x2638 &&
        n==1 && h(p+10)==2 && child.size()==1 && child.front()==base+4845*8 &&
        !witness[4845] && !witness[6622];
     const bool proved=op==13||localWitness||grass||(!collect&&op==15&&(cameraOutsideWitness||includeExterior));
     if(proved)out.insert(out.end(),child.begin(),child.end());
    }
   }else return false;
   if(out.size()>512)return false;
   if(!next)return true;
   if(next<8||(next&3)||next>65536||next>bytes-p)return false;p+=next;
  }
 }
 bool Prepare(const unsigned char*r,unsigned size,unsigned task,unsigned length){
  *this=Plan{};ram=r;bytes=size;root=task;rootBytes=length;
  if(!r||size<0x400000||(root&7)||(length&7)||!length||length>29600||root>bytes||length>bytes-root)return false;
  // Real map descriptor, not actor pools or mutable model-render globals.
  if(w(0x382350+0x28)!=0x8036abe0||h(0x36abe0)!=1||h(0x36abe2)!=0x14cf)return false;
  model=w(0x382350+0x18)&0x1fffffff;
  if(model<0x10000||model+0x5e614>bytes||w(model)!=0xb||w(model+4)!=0x5b5a0||w(model+8)!=0x00380006||w(model+12)!=0x2ae90||w(model+16)!=0x382d0||w(model+48)!=0x0c4011d8)return false;
  base=model+0x2ae98;geo=model+0x5b5a0;
  if(w(base-8)!=6791||Hash(r+base,6791*8)!=0xc4886a9428a3d613ULL||Hash(r+geo,0x3074)!=0x6ea7e8072e2c8fe2ULL)return false;
  bool ended=false;
  for(unsigned p=root;p+8<=root+length;p+=8){const unsigned a=w(p),b=w(p+4);
   const bool leaf=a==0x06000000&&b>=base&&b<base+6791*8&&!(b&7);
   if(leaf){if(ended||original.size()>=300)return false;if(original.empty())first=p;end=p+8;const unsigned index=(b-base)/8;if(witness[index])return false;witness.set(index);original.push_back(b);}
   else if(!original.empty())ended=true;
  }
  std::vector<unsigned>evidence;
  if(original.empty()||!Walk(geo,0,evidence,true)||leaves.count()!=300)return false;
  // The hashed tree above contains only area 0 OUTSIDE commands. Do
  // not relax appendage selection or blend in a different map or pass.
  includeExterior=ExtendedExterior() && w(model+32)==0x5b590 &&
     w(model+0x5b590)==0x01000898 && w(model+0x5b594)==0xfe0c0fa0 &&
     w(model+0x5b598)==0x14b40064 && h(model+0x5b59c)==0x1b58;
  visited.reset();leaves.reset();visitedCount=0;
  if(!Walk(geo,0,expanded)||leaves.count()!=300)return false;
  std::vector<unsigned>ordered;for(auto a:expanded)if(witness[(a-base)/8])ordered.push_back(a);if(ordered!=original)return false;
  unsigned cursor=0;std::vector<unsigned>pending;
  for(auto a:expanded){
   if(cursor<original.size()&&a==original[cursor]){
    if(!pending.empty()){groups[groupCount++]={first+cursor*8,std::move(pending)};pending.clear();}++cursor;
   }else{pending.push_back(a);if(++extraCount>300)return false;}
  }
  if(!pending.empty())groups[groupCount++]={end,std::move(pending)};
  originalCount=unsigned(original.size());valid=groupCount>0;return valid;
 }
};
inline Plan current;
}}
