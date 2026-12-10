#include "RMGXRSourceSurround.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace rmgxr::source_surround;Tracker t;float b[4];float scale[]{112,82},centre[]{160,120};
 for(unsigned frame=0;frame<3;++frame){for(unsigned i=0;i<812;++i)t.Observe(320,240,4040704,1233408,scale,centre,{48,38,272,202});t.EndFrame(true);assert(t.Get(b));}
 assert(std::abs(b[0]-.15f)<1e-6f&&std::abs(b[1]-.85f)<1e-6f);t.EndFrame(false);assert(t.Get(b));
 for(auto dims:{std::array<unsigned,2>{320,240},std::array<unsigned,2>{129,97},std::array<unsigned,2>{1536,1152}}){auto ring=Ring(b,dims[0],dims[1]);unsigned area=0;for(auto&r:ring){assert(r[0]>=0&&r[1]>=0&&r[2]<=int(dims[0])&&r[3]<=int(dims[1]));area+=(r[2]-r[0])*(r[3]-r[1]);}
  const unsigned inner=(ring[3][0]-ring[2][2])*(ring[1][1]-ring[0][3]);assert(area+inner==dims[0]*dims[1]);}
 float full[]{160,120};t.Observe(320,240,1,2,full,centre,{0,0,320,240});t.EndFrame(true);assert(!t.Get(b));
 for(int i=0;i<4;++i)t.Observe(320,240,1,2,scale,centre,{48,38,272,202});t.Observe(320,240,1,2,full,centre,{0,0,320,240});t.EndFrame(true);assert(!t.Get(b));
 for(int i=0;i<4;++i)t.Observe(320,240,1,1,scale,centre,{48,38,272,202});t.EndFrame(true);assert(!t.Get(b));
 for(int i=0;i<4;++i)t.Observe(320,240,1,2,scale,centre,{48,38,272,202});t.Observe(320,240,3,2,scale,centre,{48,38,272,202});t.EndFrame(true);assert(!t.Get(b));
 for(int i=0;i<4;++i)t.Observe(320,240,1,2,scale,centre,{48,38,272,202});t.EndFrame(true);assert(t.Get(b));t.Reset();assert(!t.Get(b));
 std::cout<<"Source surround proof PASS: captured812-draw aperture, exact disjoint ring partition at3 resolutions, full-world/mixed/depth/target/reset/empty guards\n";
}
