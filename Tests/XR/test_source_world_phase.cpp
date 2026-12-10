#include "RMGXR2DSemantics.h"
#include "RMGXRSharedRasterPolicy.h"
#include <cassert>
#include <iostream>
namespace d=rmgxr::two_d;
int main(){unsigned checks=0;
 for(unsigned route=0;route<3;++route)for(unsigned bits=0;bits<128;++bits){d::Evidence e{route,bool(bits&1),bool(bits&2),bool(bits&4),bool(bits&8),bool(bits&16),bool(bits&32)};bool pixel=bits&64;
  assert(!d::StartsWorldPass(e,pixel,true));++checks;const bool start=d::StartsWorldPass(e,pixel);assert(start==(route!=2&&!e.copy&&(e.stereo||e.rasterWorld)&&!e.ui&&!e.background&&!pixel));++checks;
 }
 rmgxr::shared_raster::Phase phase;phase.spriteCanvas=true;phase.spriteCanvasScope=123;
 // Actual draw70: original source quad is HUD; draw71: clipped9ref copy is source only.
 if(d::StartsWorldPass({1,false,true,false,false,true,false},false))phase.World();
 assert(!phase.world&&phase.spriteCanvas);++checks;
 if(d::StartsWorldPass({2,false,true,false,false,false,false},false))phase.World();
 assert(!phase.world&&phase.spriteCanvas);++checks;
 // A proved stereo environment mesh cannot close the early-sky phase.
 for(unsigned tile=0;tile<102;++tile)if(d::StartsWorldPass({1,false,true,false,false,false,false},false,true))phase.World();
 assert(!phase.world&&phase.spriteCanvas);++checks;
 // A subsequent genuine source world draw still establishes world.
 if(d::StartsWorldPass({1,false,true,false,false,false,false},false))phase.World();assert(phase.world);++checks;
 std::cout<<checks<<" source world phase checks PASS: clipped desktop copies/resolve/UI cannot start XR world; genuine source world still can\n";
}
