#include <cassert>
#include <iostream>
#include "RMGXRNativeOverlayPolicy.h"
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;
u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;namespace d=rmgxr::two_d;
int main(){
 _putenv_s("RMG_XR_LEGACY_2D","0");_putenv_s("RMG_XR_SHARED_2D","1");
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=0x300000;gDP.depthImageAddress=0x350000;
 auto*p=&gSP.matrix.projection[0][0];p[0]=.00625610352f;p[5]=.00833129883f;p[10]=-.00199890137f;p[12]=-1;p[13]=1;p[15]=1;
 gDP.otherMode._u64=0x208c7f00000000ULL;gDP.textureImage.format=G_IM_FMT_CI;gDP.textureImage.size=G_IM_SIZ_8b;gDP.textureImage.width=296;
 assert(o::PixelUI());
 // First original source strip is inset and only 80x6, not a full-width row.
 assert(o::SharedBackdrop(12,20,92,26,true,false,false));
 const bool ui=o::HudRect(12,20,92,26,true,false,false);
 assert(d::Resolve({0,false,false,false,true,ui,false})==d::Role::Background);
 for(unsigned width:{240U,256U,296U,320U,512U,640U}){gDP.textureImage.width=width;assert(o::SharedBackdrop(12,20,92,26,true,false,false));}
 for(unsigned width:{1U,16U,32U,80U,128U,239U,641U}){gDP.textureImage.width=width;assert(!o::SharedBackdrop(12,20,92,26,true,false,false));}
 gDP.textureImage.width=296;gDP.otherMode.alphaCompare=G_AC_THRESHOLD;assert(!o::SharedBackdrop(12,20,92,26,true,false,false));gDP.otherMode.alphaCompare=G_AC_NONE;
 gDP.textureImage.size=G_IM_SIZ_4b;assert(!o::SharedBackdrop(12,20,92,26,true,false,false));gDP.textureImage.size=G_IM_SIZ_8b;
 gDP.textureImage.format=G_IM_FMT_RGBA;assert(!o::SharedBackdrop(12,20,92,26,true,false,false));gDP.textureImage.format=G_IM_FMT_CI;
 assert(!o::SharedBackdrop(12,20,92,26,true,false,true));assert(!o::SharedBackdrop(12,20,92,26,true,true,false));
 gDP.otherMode.depthCompare=1;assert(!o::SharedBackdrop(12,20,92,26,true,false,false));gDP.otherMode.depthCompare=0;
 gDP.otherMode.depthUpdate=1;assert(!o::SharedBackdrop(12,20,92,26,true,false,false));gDP.otherMode.depthUpdate=0;
 o::gSharedPhase.World();assert(!o::SharedBackdrop(12,20,92,26,true,false,false));o::gSharedPhase.Reset();
 gDP.otherMode.cycleType=G_CYC_1CYCLE;assert(!o::SharedBackdrop(12,20,92,26,true,false,false));gDP.otherMode.cycleType=G_CYC_FILL;assert(!o::SharedBackdrop(12,20,92,26,true,false,false));
 gDP.otherMode.cycleType=G_CYC_COPY;gDP.textureImage.width=32;assert(o::HudRect(20,20,52,52,true,false,false));
 // Scale follows the current raster; no ROM checksum, fixed width or address.
 VI.width=640;VI.height=480;gDP.colorImage.width=640;p[0]*=.5f;p[5]*=.5f;
 gDP.textureImage.width=592;assert(o::SharedBackdrop(24,40,184,52,true,false,false));
 assert(d::Resolve({0,true,false,false,true,true,false})==d::Role::Resolve);
 {
  using namespace rmgxr::shared_raster;const rmgxr::two_d::UiTarget t{480,240,480,false,0,false,false};float absent[16]{};
  ImageRange dst{3963904,4194303,480,240,false},src{3733504,3963903,480,240,false};
  assert(SeparateFullRasterImage(t,dst,src,absent));auto bad=src;bad.end=dst.start;assert(!SeparateFullRasterImage(t,dst,bad,absent));
  bad=src;bad.width=64;assert(!SeparateFullRasterImage(t,dst,bad,absent));bad=src;bad.depth=true;assert(!SeparateFullRasterImage(t,dst,bad,absent));
  bad=src;bad.height=0;assert(!SeparateFullRasterImage(t,dst,bad,absent));auto depth=t;depth.depthUpdate=true;assert(!SeparateFullRasterImage(depth,dst,src,absent));
  // A distinct near-canvas producer need not share the VI row stride/crop.
  // Dimensions here are synthetic variations, not captured producer metadata.
  const d::UiTarget cropped{352,232,352,false,0,false,false};
  const ImageRange output{1900544,2063871,352,232,false};
  for(unsigned w:{264U,320U,328U,352U,640U})for(unsigned h:{174U,224U,232U,240U}){
   ImageRange producer{2565152,2714719,w,h,false};
   assert(SeparateFullRasterImage(cropped,output,producer,absent,true));
   if(w!=352||(h!=232&&h!=240))assert(!SeparateFullRasterImage(cropped,output,producer,absent,false));
  }
  for(auto producer:{ImageRange{2565152,2714719,64,232,false},ImageRange{2565152,2714719,328,32,false},ImageRange{2565152,2714719,705,232,false},ImageRange{2565152,2714719,328,481,false},ImageRange{1900544,2714719,328,224,false},ImageRange{2565152,2714719,328,224,true}})
   assert(!SeparateFullRasterImage(cropped,output,producer,absent,true));
  absent[0]=1;assert(!SeparateFullRasterImage(t,dst,src,absent));absent[0]=NAN;assert(!SeparateFullRasterImage(t,dst,src,absent));
 }
 std::cout<<"Source image background PASS: observed inset COPY strip and CI8 width evidence; small fonts/icons/alpha-test/feedback/depth/world/clear guards; original background priority, internal resolves excluded, raster-relative scaling\n";
}
