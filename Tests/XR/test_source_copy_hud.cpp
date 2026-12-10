#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRHudBlendPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){_putenv_s("RMG_XR_SHARED_2D","1");namespace o=rmgxr::overlay;
 VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=3885568;gDP.depthImageAddress=1265088;
 gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;
 gDP.otherMode._u64=0x802c0f0f0a4000ULL;gDP.combine.mux=0x39fffffffffcf87cULL;
 const float projection[]={.00624084473f,0,0,0,0,.00833129883f,0,0,0,0,-.5f,0,-1,-1,0,1};std::copy(projection,projection+16,&gSP.matrix.projection[0][0]);gSP.geometryMode=2098180;gDP.textureImage.width=1;gDP.textureImage.format=0;gDP.textureImage.size=2;
 auto proof=[](){const auto&m=gDP.otherMode;return rmgxr::hud_blend::SourceColorCopy(m.cycleType,m.alphaCompare,m.cvgXAlpha,m.alphaCvgSel,m.c1_m1a,m.c1_m1b,m.c1_m2a,m.c1_m2b);};
 assert(proof()&&o::CanvasAlphaUsesShade());unsigned tiles=0;
 for(unsigned y=0;y<240;y+=16)for(unsigned x=0;x<320;x+=16){assert(o::HudRect(x,y,x+16,y+16,true,false,false));assert(!o::SharedBackdrop(x,y,x+16,y+16,true,false,false));++tiles;}
 assert(tiles==300);gDP.otherMode._u64=0x802c0f00504240ULL;gDP.combine.mux=0x39129a25ff37ffffULL;assert(!proof());
 gDP.otherMode._u64=0x802c0f0f0a4000ULL;
 for(unsigned cycle:{1U,2U,3U}){gDP.otherMode.cycleType=cycle;assert(!proof());}gDP.otherMode.cycleType=0;
 gDP.otherMode.alphaCompare=1;assert(!proof());gDP.otherMode.alphaCompare=0;
 gDP.otherMode.cvgXAlpha=1;assert(!proof());gDP.otherMode.cvgXAlpha=0;gDP.otherMode.alphaCvgSel=1;assert(!proof());gDP.otherMode.alphaCvgSel=0;
 for(unsigned p=0;p<4;++p)for(unsigned a=0;a<4;++a)for(unsigned m=0;m<4;++m)for(unsigned b=0;b<4;++b)
  assert(rmgxr::hud_blend::SourceColorCopy(0,0,false,false,p,a,m,b)==(p==0&&a==3&&m==0&&b==2));
 std::cout<<"Source-copy HUD PASS:300captured source tiles route UI with copy-alpha ignored, captured PressStart remains natural;all256blend selector combinations and cycle/alpha-mask negatives\n";
}
