#include "../../Source/RMG-Core/VRFixes.hpp"
#include "RMGXRBanjoStaticMap.h"
#include <cassert>
#include <iostream>
static void set(const char*n,const char*v){_putenv_s(n,v);}
int main(){
 using rmgxr::banjo_map::VisibilityRequested;
 using rmgxr::banjo_map::TaskEligible;
 using rmgxr::banjo_map::HasAnchors;
 assert(TaskEligible("Banjo-Kazooie",true));
 assert(!TaskEligible("Banjo-Kazooie",false) && !TaskEligible(nullptr,true));
 assert(!TaskEligible("Banjo-Kazooie 2",true) && !TaskEligible("Kirby64",true));
 struct Plan { bool valid=false,pending=false; };
 for(unsigned mask=0;mask<128;mask++){
   Plan main{bool(mask&1)},water{bool(mask&2),bool(mask&4)};
   Plan levels[2]={{bool(mask&8),bool(mask&16)},{bool(mask&32),bool(mask&64)}};
   assert(HasAnchors(main,water,levels)==(mask!=0));
 }
 const char*component="RMG_XR_BANJO_LEVELS";
 for(const char*n:{"RMG_XR_GAME_VISIBILITY_FIXES","RMG_XR_BANJO_WORLD_CULL",component})set(n,"");
 assert(!VisibilityRequested(component));
 set(component,"1");assert(VisibilityRequested(component));
 set("RMG_XR_GAME_VISIBILITY_FIXES","0");assert(!VisibilityRequested(component));
 set("RMG_XR_GAME_VISIBILITY_FIXES","1");set("RMG_XR_BANJO_WORLD_CULL","0");assert(!VisibilityRequested(component));
 set(component,"");set("RMG_XR_BANJO_WORLD_CULL","1");assert(VisibilityRequested(component));
 set(component,"0");assert(!VisibilityRequested(component)); // component A/B override
 for(const char*invalid:{"yes","11","-1"}){set(component,invalid);assert(!VisibilityRequested(component));}
 set(component,"");set("RMG_XR_BANJO_WORLD_CULL","");set("RMG_XR_GAME_VISIBILITY_FIXES","");
 auto read=[](SettingsID){return true;};
 {RMGVRFixes::Session game("B29599651A13F681C9923D69354BF4A3",false,read);
  for(const char*n:{"RMG_XR_BANJO_STATIC_MAP","RMG_XR_BANJO_WATER",component})assert(VisibilityRequested(n));
  assert(std::string(std::getenv("RMG_XR_CONKER_WORLD_CULL_TEST"))=="0");}
 assert(!std::getenv("RMG_XR_BANJO_WORLD_CULL"));
 for(const char*md5:{"unknown","06A43BACF31AD54EA8992D2332319E25","00E2920665F2329B95797A7EAABC2390"}){
  RMGVRFixes::Session game(md5,false,read);assert(!VisibilityRequested(component));}
 {RMGVRFixes::Session game("B29599651A13F681C9923D69354BF4A3",true,read);assert(!VisibilityRequested(component));}
 std::cout<<"Banjo profile PASS: ROM isolation, master/component priority, legacy diagnostics, malformed flags, netplay disabled and environment restored\n";
}
