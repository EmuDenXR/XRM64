#include "RMGXRHudBlendPolicy.h"
#include <cassert>
#include <iostream>
int main(){using rmgxr::hud_blend::ColorIdentity;
 using rmgxr::hud_blend::SourceCoverageAlpha;
 assert(SourceCoverageAlpha(1,0,false,true,true,true));assert(SourceCoverageAlpha(0,0,false,true,true,true));
 assert(!SourceCoverageAlpha(1,0,false,true,false,true));assert(!SourceCoverageAlpha(1,0,false,true,true,false));
 assert(!SourceCoverageAlpha(1,0,true,true,true,true));assert(!SourceCoverageAlpha(1,1,false,true,true,true));
 assert(!SourceCoverageAlpha(1,0,false,false,true,true));assert(!SourceCoverageAlpha(2,0,false,true,true,true));
 assert(ColorIdentity(true,0,1,0,1,0x8006,0x8006));
 assert(!ColorIdentity(false,0,1,0,1,0x8006,0x8006));
 assert(!ColorIdentity(true,1,0,0,1,0x8006,0x8006));
 assert(!ColorIdentity(true,0,1,1,0,0x8006,0x8006));
 assert(!ColorIdentity(true,0,1,0,1,0x800a,0x8006));
 assert(!ColorIdentity(true,0,1,0,1,0x8006,0x800b));
 assert(!ColorIdentity(true,0,1,0,1,0x8007,0x8006));
 std::cout<<"Source blend policy PASS: exact RGBA identity, enabled/equation/alpha/normal blend guards\n";}
