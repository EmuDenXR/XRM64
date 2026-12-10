#include "RMGXRSharedRasterPolicy.h"
#include <cassert>
#include <iostream>
#include "fixtures/cached_copy_rows.h"
int main(){namespace s=rmgxr::shared_raster;rmgxr::two_d::UiTarget target{320,240,320,false,2,false,false};s::ImageRange dst{0x200000,0x2257ff,320,240,false},src{0x230000,0x2557ff,320,240,false};std::array<float,4>clip{8,8,312,232};unsigned accepted=0;
 auto check=[&](float top,float bottom,const float*uv,bool before=true){return s::SeparateColorCopyRow(target,dst,src,before,8,top,312,bottom,clip,uv);};
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(8.f,14.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(14.f,20.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(20.f,26.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(26.f,32.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(32.f,38.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(38.f,44.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(44.f,50.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(50.f,56.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(56.f,62.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(62.f,68.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(68.f,74.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(74.f,80.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(80.f,86.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(86.f,92.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(92.f,98.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(98.f,104.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(104.f,110.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(110.f,116.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(116.f,122.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(122.f,128.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(128.f,134.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(134.f,140.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(140.f,146.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(146.f,152.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(152.f,158.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(158.f,164.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(164.f,170.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(170.f,176.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(176.f,182.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(182.f,188.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(188.f,194.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(194.f,200.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(200.f,206.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(206.f,212.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(212.f,218.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(218.f,224.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,14.f,312.f,14.f};assert(check(224.f,230.f,uv));++accepted;}
 {float uv[]={8.f,8.f,312.f,8.f,8.f,10.f,312.f,10.f};assert(check(230.f,232.f,uv));++accepted;}
 float uv[]={8,8,312,8,8,14,312,14};assert(!check(8,14,uv,false));src.depth=true;assert(!check(8,14,uv));src.depth=false;dst.depth=true;assert(!check(8,14,uv));dst.depth=false;src.start=dst.start;assert(!check(8,14,uv));src.start=0x230000;src.width=32;assert(!check(8,14,uv));src.width=320;target.cycle=0;assert(!check(8,14,uv));target.cycle=2;target.depthCompare=true;assert(!check(8,14,uv));target.depthCompare=false;target.depthUpdate=true;assert(!check(8,14,uv));target.depthUpdate=false;uv[2]=616;assert(!check(8,14,uv));uv[2]=312;uv[0]=NAN;assert(!check(8,14,uv));
 target={320,240,320,false,2,false,false};dst={3887104,4040703,320,240,false};src={2563632,2700591,320,214,false};clip={0,7,320,239};
 unsigned cached=0;for(const auto&r:cachedRows){
  assert(!s::SeparateColorCopyRow(target,dst,src,true,r[0],r[1],r[2],r[3],clip,r+4));
  for(unsigned scale:{1U,3U,5U})assert(s::SeparateColorCopyRow(target,dst,src,true,r[0],r[1],r[2],r[3],clip,r+4,{320*scale,240*scale,float(scale)}));
  ++cached;
 }
 const auto&r=cachedRows[0];auto admit=[&](s::ImageStorage storage,bool before=true){return s::SeparateColorCopyRow(target,dst,src,before,r[0],r[1],r[2],r[3],clip,r+4,storage);};
 assert(!admit({1600,1070,5})&&!admit({1280,1200,5})&&!admit({1600,1200,0})&&!admit({1600,1200,NAN})&&!admit({1600,1200,5},false));
 src.depth=true;assert(!admit({1600,1200,5}));src.depth=false;src.start=dst.start;assert(!admit({1600,1200,5}));src.start=2563632;
 clip={80,7,240,239};assert(!admit({1600,1200,5}));
 // Captured padded producer: 328-pixel rows clipped by the 319x239 source scissor.
 target={320,240,320,false,2,false,false};dst={4040704,4193663,320,239,false};src={2182656,2339439,328,239,false};clip={0,0,319,239};
 float paddedUv[]={0,0,328,0,0,6,328,6};
 for(unsigned row=0;row<40;++row){
  assert(!s::SeparateColorCopyRow(target,dst,src,true,0,row*6,328,(row+1)*6,clip,paddedUv));
  assert(s::SeparateColorCopyRow(target,dst,src,true,0,row*6,328,(row+1)*6,clip,paddedUv,{1640,2400,5}));
 }
 assert(!s::SeparateColorCopyRow(target,dst,src,true,0,0,328,6,clip,paddedUv,{1600,2400,5}));
 src.width=352;assert(!s::SeparateColorCopyRow(target,dst,src,true,0,0,328,6,clip,paddedUv,{1760,2400,5}));src.width=328;
 assert(!s::SeparateColorCopyRow(target,dst,src,false,0,0,328,6,clip,paddedUv,{1640,2400,5}));
 std::cout<<"Cached framebuffer rows PASS: "<<cached<<" captured rows, live storage1x/3x/5x, asymmetric original scissor retained; no-storage/partial/depth/feedback/late/invalid negatives\n";
 std::cout<<"Separate color COPY PASS: "<<accepted<<" exact captured rows; source/destination depth, feedback overlap, auxiliary, late, nonCOPY, scaled/nonfinite exclusions\n";
}