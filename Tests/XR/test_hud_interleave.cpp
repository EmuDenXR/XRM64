#include "RMGXRHudInterleave.h"
#include <cassert>
#include <iostream>
#include <limits>
int main(){
 using namespace rmgxr::hud_interleave;
 const float captured[16]={.00155639648f,0,0,0,0,-.00207519531f,0,0,0,0,-.0000457763672f,0,-1,1,0,1};
 assert(QuarterPixelCamera(captured,320,240));
 float p[16];std::copy(captured,captured+16,p);p[0]=.00625610352f;p[5]=-.00836181641f;assert(!QuarterPixelCamera(p,320,240));
 std::copy(captured,captured+16,p);p[11]=-1;assert(!QuarterPixelCamera(p,320,240));p[11]=0;p[0]=std::numeric_limits<float>::quiet_NaN();assert(!QuarterPixelCamera(p,320,240));assert(!QuarterPixelCamera(captured,0,240));
 rmgxr::camera::Matrix lens{};lens[0]=lens[5]=lens[10]=lens[15]=1;
 Segment s;s.Observe(10,0,true,&lens);assert(s.Ready(10,1));s.Observe(10,1,true,&lens);assert(s.Ready(10,2));
 assert(!s.Ready(11,2)&&!s.Ready(10,0)&&!s.Ready(10,1));
 s.Observe(10,2,false,nullptr);assert(!s.pending);s.Observe(10,3,true,&lens);assert(!s.pending); // Cannot flush final mixed HUD.
 s.Observe(11,0,true,nullptr);assert(!s.pending);s.Observe(11,0,true,&lens);assert(s.pending);s.Reset();assert(!s.pending);
 s.Observe(12,0,false,nullptr);s.Observe(12,1,true,&lens);assert(!s.pending); // Ordinary labels never arm.
 s.Observe(13,0,true,&lens);s.Observe(14,1,true,&lens);assert(!s.pending); // No cross-frame layer reuse.
 assert(!s.Adopt(15,0,lens));assert(!s.pending);
 assert(s.Adopt(15,158,lens)&&s.Ready(15,158)&&!s.Ready(16,158));
 auto bad=lens;bad[0]=std::numeric_limits<float>::quiet_NaN();assert(!s.Adopt(15,159,bad)&&s.Ready(15,158));s.Reset();assert(!s.pending);
 std::cout<<"Ordered raster PASS: captured quarter-pixel camera, unchanged final HUD, mixed-layer/serial/count/reset/lens guards\n";
}
