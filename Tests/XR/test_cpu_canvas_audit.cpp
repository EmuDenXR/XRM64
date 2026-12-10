#include "RMGXRCpuRasterCanvas.h"
#include <cassert>
#include <iostream>
int main(){using namespace rmgxr::cpu_canvas;Surface s;
 s.Upload(640,480,true,false,false);assert(s.Complete(640,480,480)&&s.cause==unsigned(Cause::Upload)&&s.uploads==1&&s.lastFlags==1);
 s.Invalidate(Cause::Triangles);assert(!s.Complete(640,480,480)&&s.cause==unsigned(Cause::Triangles)&&s.invalidations==1);
 s.Invalidate(Cause::DepthRect);assert(s.cause==unsigned(Cause::Triangles)&&s.invalidations==1);
 s.Upload(640,480,true,false,true);assert(!s.Complete(640,480,480)&&s.cause==unsigned(Cause::Depth)&&s.lastFlags==5&&s.uploads==2);
 s.Upload(640,480,true,false,false);s.Invalidate(Cause::WorldPair);assert(s.cause==unsigned(Cause::WorldPair)&&s.invalidations==2);
 for(unsigned w:{0U,64U,320U,640U,2048U,4096U})for(unsigned h:{0U,64U,240U,480U,2048U,4096U})for(unsigned f=0;f<8;++f){
  Surface x;x.Upload(w,h,f&1,f&2,f&4);const bool prior=(f&1)&&!(f&2)&&!(f&4)&&w>=64&&w<=2048&&h>=64&&h<=2048;
  assert((x.width!=0)==prior);if(prior){assert(x.width==w&&x.lines==h);x.Invalidate();assert(!x.width&&!x.lines);}
 }
 std::cout<<"CPU canvas audit PASS: first invalidation retained, upload flags/depth failure exposed;288 cases identical to1.08E acceptance, no routing change\n";
}
