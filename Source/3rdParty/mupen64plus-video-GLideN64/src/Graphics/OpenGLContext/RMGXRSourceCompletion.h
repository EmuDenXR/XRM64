#pragma once
#include <cstdint>
namespace rmgxr::source_completion {
// A source clear proves ownership; a successful native world draw proves
// content. A just-cleared source may have only its first COPY/background
// when VI fires; keep that incomplete epoch until its later world arrives.
// VI may still display a different, completed buffer. Never retain
// ambiguous multi-target work or hold more than four desktop publications.
struct Policy {
 std::uint32_t owner=0;unsigned holds=0;bool active=false,world=false,ambiguous=false,held=false;
 void Reset(){*this={};}
 void Begin(std::uint32_t color){Reset();owner=color;active=true;}
 void World(std::uint32_t color){if(!active)return;if(color!=owner)ambiguous=true;else world=true;}
 bool BeforeClear()const{return active&&world&&!ambiguous&&held;}
 bool Defer(bool displayedValid,std::uint32_t displayed){
  if(!active||ambiguous||!displayedValid||owner==displayed||holds>=4){Reset();return false;}
  ++holds;held=true;return true;
 }
};
}
