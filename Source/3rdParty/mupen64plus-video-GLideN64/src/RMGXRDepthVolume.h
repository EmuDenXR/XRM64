#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <algorithm>
namespace rmgxr::depth_volume {
struct Tag {std::uint64_t key=0;float alpha=0;};
inline thread_local Tag current{};
template<class P> Tag Describe(const P&p,bool enabled){
 Tag out;if(!enabled||!p.vertices||!p.verticesCount)return out;
 const unsigned count=p.elements?p.elementsCount:p.verticesCount;
 if(count<12||count>4096||count%3||(p.elements&&unsigned(p.elementsType)!=0x1401&&unsigned(p.elementsType)!=0x1403))return out;
 float lo=1e30f,hi=0;std::uint64_t hash=1469598103934665603ULL;
 for(unsigned i=0;i<count;++i){
  const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401?static_cast<const std::uint8_t*>(p.elements)[i]:static_cast<const std::uint16_t*>(p.elements)[i];if(j>=p.verticesCount)return {};
  const auto&v=p.vertices[j];if(v.modify||v.r!=0||v.g!=0||v.b!=0||!std::isfinite(v.a)||v.a<=0||v.a>=1)return {};
  if(i&&std::abs(v.a-out.alpha)>1e-6f)return {};out.alpha=v.a;
  for(float value:{v.x,v.y,v.z,v.w}){if(!std::isfinite(value))return {};std::uint32_t bits=0;std::memcpy(&bits,&value,4);hash^=bits;hash*=1099511628211ULL;}
  lo=std::min(lo,v.w);hi=std::max(hi,v.w);
 }
 if(lo<=0||hi<lo*8)return {};out.key=hash?hash:1;return out;
}
struct Scope {Tag previous;explicit Scope(Tag t):previous(current){current=t;}~Scope(){current=previous;}};
class Pair {
 std::uint64_t key=0,frame=0,owner=0;float alpha=0;
public:
 void Reset(){key=frame=owner=0;alpha=0;}
 void Begin(Tag t,std::uint64_t serial,std::uint64_t scope){key=t.key;alpha=t.alpha;frame=serial;owner=scope;}
 bool Matches(Tag t,std::uint64_t serial,std::uint64_t scope)const{return key&&key==t.key&&frame==serial&&owner==scope&&alpha==t.alpha;}
};
}
