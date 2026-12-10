#include <cassert>
#include <iostream>
#include "RMGXRNativeOverlayPolicy.h"
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements;unsigned elementsCount;unsigned elementsType=0x1403;};
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");VI.width=480;VI.height=240;gDP.colorImage.width=480;gDP.colorImage.address=0x300000;gDP.depthImageAddress=0;
 gDP.otherMode._u64=0x8acef005041c8ULL;gSP.geometryMode=0x200004;gSP.texture.on=1;gDP.combine.mux=0x385196a3112cfe7fULL;
 gDP.scissor={};gDP.scissor.lrx=480;gDP.scissor.lry=240;
 SPVertex v[4]{};u16 idx[]={0,1,2,0,2,3};Params a{v,4,idx,6};
 auto tile=[&](unsigned x,unsigned y){for(unsigned i=0;i<4;++i){v[i]={};v[i].x=x+((i==1||i==2)?96:0);v[i].y=y+((i>=2)?30:0);v[i].w=500;v[i].a=1;v[i].modify=MODIFY_XY|MODIFY_Z;}return o::ModifiedRasterBackdrop(a);};
 auto grid=[&](bool expected){for(unsigned y=0;y<240;y+=30)for(unsigned x=0;x<480;x+=96)assert(tile(x,y)==expected);};
 for(unsigned frame=0;frame<2;++frame){grid(false);o::gSharedCanvas.EndFrame(true);o::gSharedPhase.Reset();}
 const auto key=o::ScreenFamily()^0x4d4f444946494544ULL;
 const auto before=o::gSharedCanvas.Status(key);assert(before[0]==1&&before[1]==0&&before[2]==0&&before[3]==2);
 for(unsigned i=0;i<100;++i)assert(o::gSharedCanvas.Status(key)==before);
 assert(o::gSharedCanvas.Status(key^1)==(std::array<unsigned,5>{}));
 grid(true);assert(o::ModifiedRasterUI(a)); // caller gives learned background priority
 o::gSharedPhase.World();assert(!o::ModifiedRasterBackdrop(a));o::gSharedPhase.Reset();
 tile(0,0);v[0].a=.498039246f;
 assert(!o::CanvasAlphaUsesShade()&&o::ModifiedRasterBackdrop(a)); // captured alpha is dead input
 const auto originalMux=gDP.combine.mux;gDP.combine.aA1=4;
 assert(o::CanvasAlphaUsesShade()&&!o::ModifiedRasterBackdrop(a));
 gDP.combine.mux=originalMux;v[0].a=1;
 // Algebraic cancellation and the active RDP cycle determine alpha dependency.
 auto saved=gDP.combine;gDP.combine={};gDP.combine.saA1=4;gDP.combine.sbA1=7;gDP.combine.mA1=3;gDP.combine.aA1=7;
 assert(o::CanvasAlphaUsesShade());gDP.combine.sbA1=4;assert(!o::CanvasAlphaUsesShade());
 gDP.combine.sbA1=7;gDP.combine.mA1=7;assert(!o::CanvasAlphaUsesShade());
 gDP.combine={};gDP.combine.saA0=4;gDP.combine.sbA0=7;gDP.combine.mA0=3;gDP.combine.aA0=7;
 gDP.combine.saA1=0;gDP.combine.sbA1=7;gDP.combine.mA1=3;gDP.combine.aA1=7;
 assert(!o::CanvasAlphaUsesShade());gDP.otherMode.cycleType=G_CYC_2CYCLE;assert(o::CanvasAlphaUsesShade());
 gDP.combine.saA1=gDP.combine.sbA1=0;assert(!o::CanvasAlphaUsesShade());gDP.otherMode.cycleType=G_CYC_1CYCLE;gDP.combine=saved;

 assert(!o::ModifiedRasterBackdrop(a,true));assert(!o::ModifiedRasterBackdrop(a,false,true));
 gDP.otherMode.depthCompare=1;assert(!o::ModifiedRasterBackdrop(a));gDP.otherMode.depthCompare=0;
 gDP.otherMode.alphaCompare=G_AC_THRESHOLD;assert(!o::ModifiedRasterBackdrop(a));gDP.otherMode.alphaCompare=0;
 gDP.scissor.lrx=240;assert(!o::ModifiedRasterBackdrop(a));gDP.scissor.lrx=480;
 // Sparse/overlapping UI never accumulates fictitious canvas coverage.
 o::gSharedCanvas.Reset();for(unsigned f=0;f<3;++f){for(unsigned i=0;i<100;++i)assert(!tile(0,0));o::gSharedCanvas.EndFrame(true);}
 o::gSharedCanvas.Reset();for(unsigned f=0;f<3;++f){grid(false);o::gSharedCanvas.EndFrame(false);}
 o::gSharedCanvas.Reset();idx[3]=0;idx[4]=1;idx[5]=3;for(unsigned f=0;f<3;++f){grid(false);o::gSharedCanvas.EndFrame(true);}
 std::cout<<"Modified canvas PASS: observed40-tile raw-pixel coverage, two-frame/world evidence, retainedW, priority, sparse/overlap/alpha/scissor/depth/explicit-image/LLE guards\n";
}
