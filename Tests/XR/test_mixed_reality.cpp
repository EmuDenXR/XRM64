#include "RMGXRMixedReality.h"
#include <cassert>
#include <iostream>

static void TestSharedSky(){
 using namespace rmgxr::mixed_reality;
 using namespace rmgxr::raster_panorama;
 constexpr unsigned source=0x100000, color=0x300000, depth=0x400000, last=0x7fffff;
 // A different inset and row height from Paper Mario. Learn two complete
 // native frames, then split the third between background and geometry.
 RowStream stream;
 RasterMenu prefix;
 Tile tile{};
 tile.valid=true;
 for(unsigned frame=0;frame<3;++frame){
  for(unsigned row=0;row<24;++row){
   const unsigned address=source+row*8*288;
   const float y=24.f+8*row;
   tile.pixels={16,y,304,y+8};
   assert(stream.Observe(17,320,240,address,288,tile.pixels));
   assert(stream.Current(tile.command,last)==(frame==2));
   const bool verified=SharedSkyStrip(tile,true,true,320,240,address,288,color,2,depth);
   assert(verified==(frame==2));
   if(frame==2)prefix.Observe(color,true,false,true,false,verified);
  }
  stream.Finish(true,last);
 }
 assert(prefix.PendingSky(color+320*240*2)&&!prefix.PendingSky(color));
 prefix.Observe(color,true,false,false,false);
 assert(!prefix.PendingSky(color+320*240*2));
 // Explicit COPY commands carry their own provenance. A full menu,
 // unrelated draw, stale texture, or framebuffer cannot hold presentation.
 tile.command.inferred=false;
 tile.pixels={16,24,137,32};
 auto eligible=[&](const Tile& t){return SharedSkyStrip(t,true,true,320,240,source,288,color,2,depth);};
 assert(eligible(tile));
 assert(!SharedSkyStrip(tile,false,true,320,240,source,288,color,2,depth));
 assert(!SharedSkyStrip(tile,true,false,320,240,source,288,color,2,depth));
 assert(!SharedSkyStrip(tile,true,true,320,240,source,320,color,2,depth));
 assert(!SharedSkyStrip(tile,true,true,320,240,source+288*192,288,color,2,depth));
 assert(!SharedSkyStrip(tile,true,true,320,240,source,288,source+4,2,depth));
 assert(!SharedSkyStrip(tile,true,true,320,240,source,288,color,2,source-4));
 auto bad=tile;bad.valid=false;assert(!eligible(bad));
 bad=tile;bad.command.copy=false;assert(!eligible(bad));
 bad=tile;bad.command.screenStrip=true;assert(!eligible(bad));
 bad=tile;bad.command.format=0;assert(!eligible(bad));
 bad=tile;bad.command.y=0;bad.command.h=240;bad.command.height=240;assert(!eligible(bad));
 bad=tile;bad.pixels[2]=305;assert(!eligible(bad));
 bad=tile;bad.pixels[3]=80;assert(!eligible(bad));
 bad=tile;bad.pixels[0]=NAN;assert(!eligible(bad));
}

int main(){using namespace rmgxr::mixed_reality;
TestSharedSky();
assert(ClampMode(99)==0&&ClampMode(2)==2);const std::array<float,4>key{1,0,1,1};assert(ClearColor(1)==key);
assert(!Skip(0,true,true,true,true));assert(!Skip(1,true,false,false,false));assert(Skip(1,true,true,false,false));assert(Skip(1,true,false,true,false));assert(Skip(1,true,false,false,true));assert(!Skip(1,false,true,true,true));assert(Skip(2,false,false,false,false));
// The 3D MR default must never hide a native background. Each active
// mode respects its own bit after a switch without retaining the other one.
assert(!Hide(0,1)&&Hide(0,2)&&Hide(1,1)&&!Hide(1,2));
assert(Hide(0,3)&&Hide(1,3)&&!Hide(2,3));
for(unsigned flags:{0u,HideNativeSky,0u,HideMrBackdrop}){
 const bool hidden=flags==HideNativeSky;
 assert(Skip(0,flags,true,false,false,true)==hidden); // flat CI8 sky, single or repeated
 assert(Skip(0,flags,false,true,false)==hidden);      // environment/sky
 assert(!Skip(0,flags,false,false,false,true));       // UI or world
 assert(!Skip(0,flags,true,false,false));             // non-sky scene image
 assert(!Skip(0,flags,false,false,true));             // authored fade
}
// Trace 40627 has intact rows. The hammer impact splits each row at 103.
RasterMenu impact;
for(float y=20;y<220;y+=6){
 const auto bottom=std::min(y+6,220.f);
 assert(PaperSkyStrip(296,{12,y,308,bottom}));
 for(int part=0;part<2;++part)impact.Observe(3887104,true,false,true,false,true);
 for(float x:{183.f,112.f,103.f}){
  assert(PaperSkyStrip(296,{12,y,x,bottom}));
  assert(PaperSkyStrip(296,{x,y,308,bottom}));
 }
}
assert(impact.rects==68&&!impact.Complete());
assert(impact.PendingSky(3733504)&&!impact.PendingSky(3887104));
auto scene=impact;scene.Observe(3887104,true,false,false,false);assert(!scene.PendingSky(3733504));
auto label=impact;label.Observe(3887104,true,false,true,false);assert(!label.PendingSky(3733504));
auto fade=impact;fade.Observe(3887104,true,false,true,true);assert(!fade.PendingSky(3733504));
auto mixed=impact;mixed.Observe(4040704,true,false,true,false,true);assert(!mixed.PendingSky(3733504));
RasterMenu empty;assert(!empty.PendingSky(3733504));
assert(!PaperSkyStrip(264,{29,28,293,35})); // separate art behind the curtain
assert(!PaperSkyStrip(296,{12,20,308,21}));
assert(!PaperSkyStrip(296,{24,20,300,26}));
assert(!PaperSkyStrip(296,{12,218,308,224}));
assert(Skip(1,HideMrBackdrop,true,false,false,true));
assert(!Skip(1,0,true,false,false,true));
assert(FullPixelRect(0,0,320,240,320,237)&&!FullPixelRect(-1,-1,1,1,320,237)&&!FullPixelRect(0,0,100,240,320,237)&&!FullPixelRect(0,0,NAN,240,320,237));
RasterMenu menu;menu.Observe(3733504,false,false,true,true);menu.Observe(4040704,true,false,true,FullPixelRect(0,0,320,240,320,237));for(int i=0;i<130;++i)menu.Observe(4040704,true,false,true,false);menu.Observe(4040704,true,true,false,false);assert(menu.Complete());
auto geometry=menu;geometry.Observe(4040704,true,false,false,false);assert(!geometry.Complete());auto other=menu;other.Observe(200,true,false,true,false);assert(!other.Complete());RasterMenu incomplete;incomplete.Observe(10,true,false,true,false);incomplete.Observe(10,true,false,true,false);assert(!incomplete.Complete());
std::cout<<"MR policy PASS: native sky opt-in, 3D MR environment/backdrops/veils, optional retain, screen source-only, key color and invalid mode.\n";}
