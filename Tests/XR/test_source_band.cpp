#include "RMGXRSourceBand.h"
#include "fixtures/source_band.h"
#include <cassert>
#include <iostream>
int main(){using namespace rmgxr::source_band;using namespace source_band_fixture;Band band;unsigned frame=0;
 auto run=[&](const auto&rows,bool sky,bool menu){++frame;band={};for(const auto&r:rows)band.Observe(frame,42,320,240,{r.r[0],r.r[1],r.r[2],r.r[3]},r.projection);assert(band.Sky(frame,42)==sky&&band.Menu(frame,42)==menu);assert(!band.Sky(frame+1,42)&&!band.Menu(frame,43));};
 run(fieldTall,true,false);run(fieldTiles,true,false);run(field0,true,false);run(field1,true,false);run(menu0,false,false);run(menu1,false,true);run(menu2,false,false);
 band={};auto r=field0[0];r.r[2]=40;band.Observe(9,42,320,240,{r.r[0],r.r[1],r.r[2],r.r[3]},r.projection);assert(!band.Sky(9,42));
 band={};auto tile=fieldTiles[0];band.Observe(10,42,320,240,{128,80,256,144},tile.projection);assert(!band.Sky(10,42));band.Observe(10,42,320,240,{8,80,100,144},tile.projection);band.Observe(10,42,320,240,{256,80,311,144},tile.projection);assert(!band.Sky(10,42));
 std::cout<<"Source band PASS:captured two gameplay sky bands admitted; complete perspective menu and two orthographic tile menus excluded from sky; stale frame/target and local tiles decline\n";
}
