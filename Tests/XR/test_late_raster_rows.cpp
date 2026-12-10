#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;
u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){
 namespace o=rmgxr::overlay;namespace d=rmgxr::two_d;
 _putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");
 auto setup=[](){VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=2097152;gDP.depthImageAddress=1943552;
  gDP.otherMode._u64=0x80ac7f00553048ULL;gDP.textureImage.address=2444720;gDP.textureImage.width=160;gDP.textureImage.format=0;gDP.textureImage.size=1;
  gSP.textureTile[0]=&gDP.tiles[0];gDP.tiles[0].textureMode=TEXTUREMODE_NORMAL;gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;
  const float captured[]={1.60836792f,0,0,0,0,2.14450073f,0,0,0,0,-1.01004028f,-1,0,0,-201.00502f,0};std::copy(captured,captured+16,&gSP.matrix.projection[0][0]);
  o::gSharedPhase.Reset();o::gSharedPhase.world=o::gSharedPhase.geometry=true;
 };
 float uv[]={0,0,160,0,0,9,160,9};
 auto row=[&](float y=2,float end=20){return o::RasterImageBackdrop(8,y,328,end,true,false,false,uv);};
 setup();assert(!o::SharedBackdrop(8,2,328,20,true,false,false));assert(o::HudRect(8,2,328,20,true,false,false)); // old foreground HUD route
 for(unsigned i=0;i<14;++i){const float y=2+18*i,end=i==13?241.75f:y+18;uv[5]=uv[7]=(end-y)/2;assert(row(y,end));assert(d::Resolve({0,false,false,false,true,false,false})==d::Role::Background);}
 assert(o::gSharedPhase.world&&o::gSharedPhase.geometry&&!o::gSharedPhase.PureRaster());
 // Small labels share the mode but cannot inherit the image's background role.
 const float labelUv[]={0,0,80,0,0,18,80,18};gDP.textureImage.width=40;gDP.textureImage.format=G_IM_FMT_CI;
 assert(!o::RasterImageBackdrop(230,190,310,208,true,false,false,labelUv));assert(o::HudRect(230,190,310,208,true,false,false));
 setup();uv[5]=uv[7]=9;assert(!row(38,56)); // Cannot begin half way through a screen.
 setup();assert(row());assert(!row(21,39)); // Discontinuity breaks, not a cached family.
 setup();assert(row());++gDP.textureImage.address;assert(!row(20,38));
 setup();assert(row());++gDP.colorImage.address;assert(!row(20,38));
 // New capture4366: same14 rows BEFORE native geometry, pipelineMode0.
 setup();o::gSharedPhase.Reset();gDP.otherMode._u64=0x00ac7f00553048ULL;
 for(unsigned i=0;i<14;++i){const float y=2+18*i,end=i==13?241.75f:y+18;uv[5]=uv[7]=(end-y)/2;assert(row(y,end));}
 assert(!o::gSharedPhase.world&&!o::gSharedPhase.geometry);
 setup();uv[5]=uv[7]=9;o::gSharedPhase.geometry=false;assert(row());
 setup();gDP.otherMode.depthCompare=1;assert(!row());setup();gDP.otherMode.depthUpdate=1;assert(!row());setup();gDP.otherMode.depthSource=G_ZS_PRIM;assert(!row());
 setup();gDP.otherMode.alphaCompare=1;assert(!row());setup();gDP.otherMode.forceBlender=1;assert(!row());setup();gDP.otherMode.cvgXAlpha=0;assert(!row());setup();gDP.otherMode.c1_m2b=0;assert(!row());
 setup();gDP.colorImage.address=gDP.depthImageAddress;assert(!row());setup();gDP.tiles[0].textureMode=3;assert(!row());setup();gDP.scissor.lrx=280;assert(!row());
 setup();assert(!o::RasterImageBackdrop(8,2,328,20,true,false,true,uv));assert(!o::RasterImageBackdrop(8,2,328,20,false,false,false,uv));
 setup();uv[5]=uv[7]=18;assert(!row());uv[5]=uv[7]=9;uv[4]=1;assert(!row());uv[4]=0;uv[2]=INFINITY;assert(!row());uv[2]=160;
 // Original texrect roles do not depend on any inherited RSP projection.
 setup();std::fill(&gSP.matrix.projection[0][0],&gSP.matrix.projection[0][0]+16,0);assert(row());
 setup();auto*pixel=&gSP.matrix.projection[0][0];std::fill(pixel,pixel+16,0);pixel[0]=2.f/320;pixel[5]=-2.f/240;pixel[12]=-1;pixel[13]=1;pixel[15]=1;assert(row());
 // Same relative geometry at another raster/texture scale, without game identity.
 setup();VI.width=gDP.colorImage.width=640;VI.height=480;gDP.textureImage.width=320;gDP.scissor.lrx=640;gDP.scissor.lry=480;
 const float doubled[]={0,0,320,0,0,18,320,18};assert(o::RasterImageBackdrop(16,4,656,40,true,false,false,doubled));
 std::cout<<"Raster image rows PASS: exact14 captured rows in early4366 and late3896 orders become background; labels stay HUD; current world retained; sequence/target/image/UV/blend/depth/feedback/scissor guards and doubled raster. No ROM rule or historical draw replay.\n";
}
