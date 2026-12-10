#pragma once
#include <array>
#include <cstdint>
namespace rmgxr::surface_upload {
// Passive upload evidence only. Never use this bounded diagnostic history
// as proof that a surface still contains these pixels or for draw routing.
struct Event {
 std::uint64_t sequence=0;
 unsigned start=0,end=0,width=0,height=0,lines=0;
 bool fullAlpha=false,selected=false,sparse=false,cfb=false,depth=false;
};
struct History {
 std::array<Event,64> events{};std::uint64_t sequence=0;
 void Record(Event e){e.sequence=++sequence;events[(sequence-1)%events.size()]=e;}
 const Event* Last(unsigned start,unsigned width)const{
  const Event* found=nullptr;
  for(const auto&e:events)if(e.sequence&&e.start==start&&e.width==width&&(!found||e.sequence>found->sequence))found=&e;
  return found;
 }
 void Reset(){events={};sequence=0;}
};
inline History history;
}
