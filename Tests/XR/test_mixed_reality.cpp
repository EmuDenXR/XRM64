#include "RMGXRMixedReality.h"
#include <cassert>
#include <iostream>
int main(){using namespace rmgxr::mixed_reality;
assert(ClampMode(99)==0&&ClampMode(2)==2);const std::array<float,4>key{1,0,1,1};assert(ClearColor(1)==key);
assert(!Skip(0,true,true,true,true));assert(!Skip(1,true,false,false,false));assert(Skip(1,true,true,false,false));assert(Skip(1,true,false,true,false));assert(Skip(1,true,false,false,true));assert(!Skip(1,false,true,true,true));assert(Skip(2,false,false,false,false));
assert(FullPixelRect(0,0,320,240,320,237)&&!FullPixelRect(-1,-1,1,1,320,237)&&!FullPixelRect(0,0,100,240,320,237)&&!FullPixelRect(0,0,NAN,240,320,237));
RasterMenu menu;menu.Observe(3733504,false,false,true,true);menu.Observe(4040704,true,false,true,FullPixelRect(0,0,320,240,320,237));for(int i=0;i<130;++i)menu.Observe(4040704,true,false,true,false);menu.Observe(4040704,true,true,false,false);assert(menu.Complete());
auto geometry=menu;geometry.Observe(4040704,true,false,false,false);assert(!geometry.Complete());auto other=menu;other.Observe(200,true,false,true,false);assert(!other.Complete());RasterMenu incomplete;incomplete.Observe(10,true,false,true,false);incomplete.Observe(10,true,false,true,false);assert(!incomplete.Complete());
std::cout<<"MR policy PASS: Off retains draws, world suppresses only classified environment/backdrops/veils, optional retain, screen source-only, key color and invalid mode.\n";}
