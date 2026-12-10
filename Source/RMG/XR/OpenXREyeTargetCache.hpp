#pragma once
#include <array>
#include <cstdint>
namespace rmgxr::eye_target {
// Application-owned FBO metadata. Caller must acquire and wait for the
// runtime image before touching this cache; no texture read/write here.
struct ImageKey {
 std::uint32_t color=0,depth=0,width=0,height=0;
 bool Valid()const{return color&&depth&&width&&height;}
 bool operator==(const ImageKey& b)const{
  return color==b.color&&depth==b.depth&&width==b.width&&height==b.height;
 }
};
class Cache{
 struct Entry{ImageKey key{};std::uint32_t fbo=0;};
 std::array<Entry,8> entries{};
public:
 static constexpr unsigned Capacity=8;
 template<class Build,class Destroy>
 std::uint32_t Get(unsigned index,const ImageKey& key,Build&& build,Destroy&& destroy){
  if(index>=entries.size()||!key.Valid())return 0;
  auto& slot=entries[index];
  if(slot.fbo&&slot.key==key)return slot.fbo;
  if(slot.fbo){destroy(slot.fbo);slot={};}
  if(const auto fbo=build(key)){slot={key,fbo};return fbo;}
  return 0; // No poisoned entry: caller can use the existing fallback.
 }
 template<class Destroy>void Reset(Destroy&& destroy){
  for(auto& slot:entries){if(slot.fbo)destroy(slot.fbo);slot={};}
 }
};
}
