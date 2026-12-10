#include "RMGXRResidentRaster.h"
#include <cassert>
#include <iostream>
int main(){using rmgxr::resident_raster::Surface;Surface s;
 auto updates=[&]{for(unsigned i=0;i<35;++i)s.Rect(640,480,{float(8*i),113,float(8*i+7),123},true,true);};
 updates();assert(!s.Complete(640,480));
 s.Clear(640,480);updates();assert(s.Complete(640,480));
 for(unsigned vi=0;vi<120;++vi){s.Rect(640,480,{200,240,300,248},false,true);assert(s.Complete(640,480));}
 assert(!s.Complete(320,240));assert(!s.Complete(640,479));
 s.Reset();updates();assert(!s.Complete(640,480));
 s.Clear(640,480);updates();s.Rect(640,480,{0,0,640,480},true,false);assert(!s.Complete(640,480));
 s.Clear(640,480);updates();s.Clear(640,480);assert(!s.Complete(640,480));
 updates();s.Rect(320,240,{0,0,8,8},true,true);assert(!s.Complete(640,480));
 s.Clear(640,480);updates();s.Rect(640,480,{0,0,NAN,8},true,true);assert(!s.Complete(640,480));
 s.Clear(640,480);for(unsigned i=0;i<15;++i)s.Rect(640,480,{0,0,8,8},true,true);assert(!s.Complete(640,480));
 // Exact bounds of the three startup raster cards.
 auto card=[&](float x,float y,float right,float rowHeight,unsigned rows,float gap=0){
  for(unsigned i=0;i<rows;++i){
   const float top=y+i*(rowHeight+gap);
   s.Rect(320,240,{x,top,right,top+rowHeight},true,true);
  }
 };
 s.Clear(320,240);card(32,89,288,8,6);assert(s.Complete(320,240));
 s.Clear(320,240);card(96,64,224,16,7);assert(s.Complete(320,240));
 s.Clear(320,240);card(32,59,288,8,14);assert(s.Complete(320,240));
 s.Rect(320,240,{0,0,319,239},false,true);assert(s.Complete(320,240)); // final fade
 s.Rect(320,240,{0,0,319,239},false,false);assert(!s.Complete(320,240));
 s.Reset();card(32,89,288,8,6);assert(!s.Complete(320,240)); // no clear
 s.Clear(320,240);card(32,89,288,8,6,1);assert(!s.Complete(320,240)); // gaps
 s.Clear(320,240);card(32,5,288,8,6);assert(!s.Complete(320,240)); // edge HUD strip
 s.Clear(320,240);card(32,89,288,8,5);assert(!s.Complete(320,240)); // incomplete
 s.Clear(320,240);card(130,89,192,8,6);assert(!s.Complete(320,240)); // narrow
 // Nintendo: a new producer starts before the old allocation is presented.
 std::array<Surface,3> ring{};
 for(unsigned vi=0;vi<30;++vi){
  auto& displayed=ring[vi%ring.size()];
  auto& producer=ring[(vi+1)%ring.size()];
  displayed.Clear(320,240);
  for(unsigned row=0;row<7;++row){
   const float top=64+row*16;
   displayed.Rect(320,240,{96,top,224,top+16},true,true);
  }
  producer.Clear(320,240);
  producer.Rect(320,240,{96,64,224,80},true,true);
  assert(displayed.TitleCard(320,240)&&!producer.TitleCard(320,240));
  producer.Reset(); // Next buffer receives geometry during the last card VI.
  assert(displayed.TitleCard(320,240)&&!producer.TitleCard(320,240));
  displayed.Rect(320,240,{0,0,319,239},false,true); // In-place fade.
  assert(displayed.TitleCard(320,240));
  assert(!displayed.TitleCard(320,239));
  displayed.Reset(); // Once this allocation is recycled, there is no title.
  assert(!displayed.TitleCard(320,240));
 }
 // The captured Intelligent Systems card had 14 strips, followed by
 // original triangle draws for the curtains, on each rotating VI allocation.
 for(unsigned vi=0;vi<9;++vi){
  auto& displayed=ring[vi%ring.size()];
  auto& producer=ring[(vi+1)%ring.size()];
  displayed.Clear(320,240);
  displayed.ObservePaperLogo(true,true);
  for(unsigned row=0;row<14;++row){
   const float top=59+row*8;
   displayed.Rect(320,240,{32,top,288,top+8},true,true);
  }
  assert(displayed.TitleCard(320,240));
  displayed.ObservePaperLogo(true,false);
  displayed.InvalidateRaster();
  producer.Clear(320,240);
  producer.ObservePaperLogo(false,true);
  assert(!displayed.TitleCard(320,240)&&displayed.paperLogo&&!producer.paperLogo);
  displayed.ObservePaperLogo(false,false); // Original gameplay writer reuses the buffer.
  assert(!displayed.paperLogo);
  displayed.ObservePaperLogo(true,false); // Partial write alone cannot establish proof.
  assert(!displayed.paperLogo);
  displayed.ObservePaperLogo(true,true);
  displayed.Reset(); // Reallocation or external upload invalidates all proof.
  assert(!displayed.paperLogo);
 }
 std::cout<<"Resident raster PASS: defined source image survives 120 partial VI updates; unknown, resized, cleared, feedback/depth/geometry/upload and malformed surfaces decline\n";
}
