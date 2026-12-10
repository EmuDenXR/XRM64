#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRHudBlendPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){gDP.otherMode._u64=0x800c3f00442048ULL;
 auto proof=[](float w,float h,unsigned format=0,unsigned size=2){const auto&m=gDP.otherMode;return rmgxr::hud_blend::RasterDotCoverage(m.cycleType,m.alphaCompare,m.cvgXAlpha,m.alphaCvgSel,m.depthCompare,m.depthUpdate,format,size,w,h,m.c1_m1a,m.c1_m1b,m.c1_m2a,m.c1_m2b);};
 // Captured radar dots3033..3036 have original pixel rectangles below.
 const float rects[][4]={{264,43,266,45},{264,43,266,45},{256,51,258,53},{256,50,258,52}};
 for(const auto&r:rects)assert(proof(r[2]-r[0],r[3]-r[1]));
 assert(!proof(32,40)&&!proof(0,2)&&!proof(2,5)&&!proof(2,2,3)&&!proof(2,2,0,1));
 for(unsigned p=0;p<4;++p)for(unsigned a=0;a<4;++a)for(unsigned m=0;m<4;++m)for(unsigned b=0;b<4;++b)
  assert(rmgxr::hud_blend::RasterDotCoverage(0,0,false,true,false,false,0,2,2,2,p,a,m,b)==(p==0&&a==0&&m==1&&b==1));
 for(auto mode:{0x800c3f00443048ULL,0x800c3f00440048ULL,0x800c3f00442049ULL,0x800c3f00442058ULL,0x800c3f00442068ULL,0x900c3f00442048ULL}){gDP.otherMode._u64=mode;assert(!proof(2,2));}
 std::cout<<"Raster dot coverage PASS:4 captured radar rectangles, all256 blender combinations, frame/format/size/mask/depth/cycle guards\n";
}
