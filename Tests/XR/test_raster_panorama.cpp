#include "RMGXRRasterPanorama.h"
#include <cassert>
#include <iostream>
using namespace rmgxr::raster_panorama;
int main(){
 Command room{true,2213520,320,240,0,2,0,0,0,320,240,0,0};
 for(unsigned y=0;y<240;y+=6)assert(FullRasterCopyStrip(room,320,240,2213520+y*640,320,0,2,0,float(y),320,float(y+6)));
 auto invalidRoom=room;invalidRoom.inferred=true;assert(!FullRasterCopyStrip(invalidRoom,320,240,2213520,320,0,2,0,0,320,6));invalidRoom=room;invalidRoom.flip=1;assert(!FullRasterCopyStrip(invalidRoom,320,240,2213520,320,0,2,0,0,320,6));
 invalidRoom=room;invalidRoom.w=296;assert(!FullRasterCopyStrip(invalidRoom,320,240,2213520,320,0,2,0,0,320,6));assert(!FullRasterCopyStrip(room,320,240,2213521,320,0,2,0,0,320,6));assert(!FullRasterCopyStrip(room,320,240,2213520,64,0,2,0,0,320,6));assert(!FullRasterCopyStrip(room,320,240,2213520,320,0,2,0,0,64,6));assert(!FullRasterCopyStrip(room,320,240,2213520,320,0,2,0,0,320,NAN));

 Command c{true,0x200210,296,204,2,1,0,12,20,296,204,109,0};
 assert(Eligible(c,320,240));
 auto wrapped=c;wrapped.s=592;wrapped.t=408;assert(Eligible(wrapped,320,240));wrapped.s=0;wrapped.t=0;assert(Eligible(wrapped,320,240));
 auto bad=c;bad.x=0;bad.w=320;bad.width=320;assert(!Eligible(bad,320,240));
 bad=c;bad.h=30;assert(!Eligible(bad,320,240));bad=c;bad.format=0;assert(!Eligible(bad,320,240));
 bad=c;bad.flip=1;assert(!Eligible(bad,320,240));bad=c;bad.copy=false;assert(!Eligible(bad,320,240));
 bad=c;bad.w=148;assert(!Eligible(bad,320,240));bad=c;bad.s=NAN;assert(!Eligible(bad,320,240));
 std::array<float,16> lens{};lens[0]=1/3.05f;lens[5]=1/4.5f;lens[14]=-1;
 unsigned count=0;
 for(float split:{199.f,103.f,12.25f,307.75f})for(unsigned row=0;row<34;++row)for(unsigned side=0;side<2;++side){
  Tile t{c,{side?split:12.f,20.f+row*6,side?308.f:split,26.f+row*6},true};
  Plan p;assert(MakePlan(t,320,240,lens,p)&&p.repeats==11);auto mesh=Mesh(p);assert(!mesh.empty());
  for(auto v:mesh)for(auto f:v)assert(std::isfinite(f));++count;
 }

 RowStream stream;Command inferred;
 auto feed=[&](unsigned key,float split,bool missing=false,bool badAddress=false){
  for(unsigned row=0;row<34;++row)for(unsigned side=0;side<2;++side){
   const float top=20+6*row,bottom=std::min(220.f,top+6);
   if(missing&&row==33&&side==1)continue;
   auto source=0x200210U+296*6*row+(badAddress&&row==10?8:0);
   bool ok=stream.Observe(key,320,240,source,296,{side?split:12,top,side?308:split,bottom});
   if(!missing&&!badAddress)assert(ok);
  }
 };
 feed(7,199);assert(!stream.Current(inferred,0x7fffff));stream.Finish(true,0x7fffff);
 feed(7,103);assert(!stream.Current(inferred,0x7fffff));stream.Finish(true,0x7fffff);
 feed(7,263);assert(stream.Current(inferred,0x7fffff)&&inferred.inferred&&inferred.height==200&&inferred.h==200&&inferred.y==20);stream.Finish(true,0x7fffff);
 feed(7,103,true);stream.Finish(true,0x7fffff);assert(!stream.Current(inferred,0x7fffff)&&stream.Status()[0]==0);
 feed(7,103);stream.Finish(false,0x7fffff);assert(stream.Status()[0]==0); // menus/no actual native world cannot qualify
 feed(7,103,true,true);stream.Finish(true,0x7fffff);assert(stream.Status()[0]==0);
 feed(7,103);stream.Finish(true,0x200300);assert(stream.Status()[0]==0); // source range must fit
 feed(7,103);stream.Finish(true,0x7fffff);feed(7,199);stream.Finish(true,0x7fffff);
 feed(8,103);assert(!stream.Current(inferred,0x7fffff)); // changed ROM/resource scope clears proof
 Tile t{c,{12,20,199,26},true};Plan p;assert(MakePlan(t,320,240,lens,p));
 auto other=lens;other[5]=-1;assert(!MakePlan(t,320,240,other,p));t.pixels[3]=80;assert(!MakePlan(t,320,240,lens,p));
 {CommandScope a(c);assert(current.source==c.source);{CommandScope b({});assert(!current.copy);}assert(current.source==c.source);}assert(!current.copy);
 std::cout<<count<<" complete-period raster plans PASS: moving split/phase, finite cap meshes, full-raster menus/HUD/format/flip/crop/invalid-lens guards; scoped values restored\n";
}
