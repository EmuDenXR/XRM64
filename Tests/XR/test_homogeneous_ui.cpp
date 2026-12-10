#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
#include <limits>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");
 VI.width=320;VI.height=237;gDP.colorImage.width=320;gDP.colorImage.address=1;gDP.depthImageAddress=2;
 // Sanitized raster rectangles/modes from the isolated HUD update. No ROM data,
 // addresses, textures or RAM snapshots are distributed.
 struct Rect{float x0,y0,x1,y1;unsigned long long mode;unsigned sourceWidth;};
 const Rect rects[]={
  {184.f,186.f,296.f,222.f,0xcff00404241ULL,1},
  {184.f,222.f,296.f,224.f,0xcff00404241ULL,1},
  {184.f,186.f,296.f,204.f,0x8cff0c087009ULL,112},
  {184.f,204.f,296.f,222.f,0x8cff0c087009ULL,112},
  {184.f,222.f,296.f,224.f,0x8cff0c087009ULL,112},
  {236.f,205.f,252.f,221.f,0x8cff0c087009ULL,1},
  {236.f,190.f,252.f,206.f,0x8cff0c087009ULL,1},
  {252.f,210.f,262.f,220.f,0x8cff0c087009ULL,5},
  {262.f,210.f,272.f,220.f,0x8cff0c087009ULL,5},
  {272.f,210.f,282.f,220.f,0x8cff0c087009ULL,5},
  {252.f,195.f,262.f,205.f,0x8cff0c087009ULL,5},
  {262.f,195.f,272.f,205.f,0x8cff0c087009ULL,5},
  {186.f,196.f,206.f,216.f,0x8cff0c087009ULL,20},
  {206.f,213.f,236.f,223.f,0x8cff0c087009ULL,15},
  {24.f,186.f,136.f,222.f,0xcff00404241ULL,1},
  {24.f,222.f,136.f,224.f,0xcff00404241ULL,1},
  {24.f,186.f,136.f,204.f,0x8cff0c087009ULL,112},
  {24.f,204.f,136.f,222.f,0x8cff0c087009ULL,112},
  {24.f,222.f,136.f,224.f,0x8cff0c087009ULL,112},
  {76.f,205.f,92.f,221.f,0x8cff0c087009ULL,1},
  {76.f,190.f,92.f,206.f,0x8cff0c087009ULL,1},
  {92.f,210.f,102.f,220.f,0x8cff0c087009ULL,5},
  {102.f,210.f,112.f,220.f,0x8cff0c087009ULL,5},
  {112.f,210.f,122.f,220.f,0x8cff0c087009ULL,5},
  {92.f,195.f,102.f,205.f,0x8cff0c087009ULL,5},
  {102.f,195.f,112.f,205.f,0x8cff0c087009ULL,5},
  {26.f,196.f,46.f,216.f,0x8cff0c087009ULL,20},
  {184.f,16.f,296.f,52.f,0xcff00404241ULL,1},
  {184.f,52.f,296.f,54.f,0xcff00404241ULL,1},
  {184.f,16.f,296.f,34.f,0x8cff0c087009ULL,112},
  {184.f,34.f,296.f,52.f,0x8cff0c087009ULL,112},
  {184.f,52.f,296.f,54.f,0x8cff0c087009ULL,112},
  {236.f,35.f,252.f,51.f,0x8cff0c087009ULL,1},
  {236.f,20.f,252.f,36.f,0x8cff0c087009ULL,1},
  {252.f,40.f,262.f,50.f,0x8cff0c087009ULL,5},
  {262.f,40.f,272.f,50.f,0x8cff0c087009ULL,5},
  {272.f,40.f,282.f,50.f,0x8cff0c087009ULL,5},
  {252.f,25.f,262.f,35.f,0x8cff0c087009ULL,5},
  {262.f,25.f,272.f,35.f,0x8cff0c087009ULL,5},
  {186.f,26.f,206.f,46.f,0x8cff0c087009ULL,20},
  {206.f,43.f,236.f,53.f,0x8cff0c087009ULL,15},
  {24.f,16.f,136.f,52.f,0xcff00404241ULL,1},
  {24.f,52.f,136.f,54.f,0xcff00404241ULL,1},
  {24.f,16.f,136.f,34.f,0x8cff0c087009ULL,112},
  {24.f,34.f,136.f,52.f,0x8cff0c087009ULL,112},
  {24.f,52.f,136.f,54.f,0x8cff0c087009ULL,112},
  {76.f,35.f,92.f,51.f,0x8cff0c087009ULL,1},
  {76.f,20.f,92.f,36.f,0x8cff0c087009ULL,1},
  {92.f,40.f,102.f,50.f,0x8cff0c087009ULL,5},
  {102.f,40.f,112.f,50.f,0x8cff0c087009ULL,5},
  {112.f,40.f,122.f,50.f,0x8cff0c087009ULL,5},
  {92.f,25.f,102.f,35.f,0x8cff0c087009ULL,5},
  {102.f,25.f,112.f,35.f,0x8cff0c087009ULL,5},
  {26.f,26.f,46.f,46.f,0x8cff0c087009ULL,20},
  {46.f,43.f,76.f,53.f,0x8cff0c087009ULL,15},
  {62.f,96.f,258.f,115.f,0xcff00404241ULL,98},
  {62.f,115.f,258.f,134.f,0xcff00404241ULL,98},
  {62.f,134.f,258.f,144.f,0xcff00404241ULL,98},
  {62.f,96.f,270.f,115.f,0x8cff0c087009ULL,1},
  {62.f,115.f,270.f,134.f,0x8cff0c087009ULL,1},
  {62.f,134.f,270.f,144.f,0x8cff0c087009ULL,1},
  {66.f,100.f,106.f,140.f,0xcff0c084001ULL,40},
  {248.f,132.f,258.f,144.f,0x8cff0c084001ULL,5},
 };
 auto*p=&gSP.matrix.projection[0][0];
 const float ortho[]={.0124969482f,0,0,0,0,.0166625977f,0,0,0,0,-.00048828125f,0,0,0,-2,2};
 unsigned checks=0;
 for(float scale:{.25f,.5f,1.f,2.f,4.f}){
  for(unsigned i=0;i<16;++i)p[i]=ortho[i]*scale;
  o::gSharedPhase.Reset(); // VI publication split between world and HUD tasks.
  assert(rmgxr::two_d::HomogeneousPixelOrtho(p,VI.width,VI.height));++checks;
  for(const auto&r:rects){
   gDP.otherMode._u64=r.mode;gDP.textureImage.width=r.sourceWidth;
   const bool bg=o::SharedBackdrop(r.x0,r.y0,r.x1,r.y1,true,false,false);
   const bool hud=o::HudRect(r.x0,r.y0,r.x1,r.y1,true,bg,false);
   if(bg||!hud)std::cerr<<"rect "<<r.x0<<","<<r.y0<<","<<r.x1<<","<<r.y1<<" mode "<<std::hex<<r.mode<<std::dec<<" bg="<<bg<<" hud="<<hud<<"\n";assert(!bg&&hud);++checks;
  }
  // Actual full-width source evidence must still establish a background.
  gDP.otherMode.cycleType=G_CYC_COPY;gDP.otherMode.depthCompare=gDP.otherMode.depthUpdate=0;
  assert(o::SharedBackdrop(0,0,320,8,true,false,false));++checks;
  o::gSharedPhase.Backdrop();assert(o::SharedBackdrop(16,8,48,40,true,false,false));++checks;
 }
 // Captured early 236px image rows must remain behind subsequent world.
 // Their W=2 RSP geometry classification/transform stays as before 0.94I.
 for(unsigned i=0;i<16;++i)p[i]=ortho[i];
 assert(!o::PixelUI());++checks;
 o::gSharedPhase.Reset();gDP.otherMode._u64=0x808cff0c087009ULL;gDP.textureImage.width=236;
 for(float y=27;y<173;y+=8){const float bottom=std::min(y+8,173.f);
  assert(o::SharedBackdrop(42,y,278,bottom,true,false,false));o::gSharedPhase.Backdrop();++checks;
 }
 o::gSharedPhase.World();assert(!o::SharedBackdrop(42,27,278,35,true,false,false));++checks;
 o::gSharedPhase.Reset();gDP.textureImage.width=1;assert(!o::SharedBackdrop(42,27,278,35,true,false,false));++checks;
 gDP.textureImage.width=118;assert(!o::SharedBackdrop(42,27,278,35,true,false,false));++checks;
 gDP.textureImage.width=236;assert(!o::SharedBackdrop(42,27,278,173,true,false,false));++checks;
 assert(!o::SharedBackdrop(42,27,278,35,true,false,true));++checks;
 gDP.otherMode.depthCompare=1;assert(!o::SharedBackdrop(42,27,278,35,true,false,false));++checks;
 gDP.otherMode.depthCompare=0;gDP.textureImage.width=0;
 o::gSharedPhase.Reset();gDP.otherMode._u64=rects[0].mode;
 for(unsigned i=0;i<16;++i)p[i]=ortho[i];
 p[11]=-1;assert(!rmgxr::two_d::HomogeneousPixelOrtho(p,VI.width,VI.height));p[11]=0;
 p[15]=0;assert(!rmgxr::two_d::HomogeneousPixelOrtho(p,VI.width,VI.height));p[15]=-2;assert(!rmgxr::two_d::HomogeneousPixelOrtho(p,VI.width,VI.height));p[15]=2;
 p[0]*=2;assert(!rmgxr::two_d::HomogeneousPixelOrtho(p,VI.width,VI.height));p[0]=ortho[0];p[12]=.8f;assert(!rmgxr::two_d::HomogeneousPixelOrtho(p,VI.width,VI.height));p[12]=0;
 p[10]=std::numeric_limits<float>::infinity();assert(!rmgxr::two_d::HomogeneousPixelOrtho(p,VI.width,VI.height));checks+=6;
 std::cout<<checks<<" checks PASS: 63 isolated HUD rects at five homogeneous scales, early image rows/full-width backdrop preserved, perspective/invalid/asymmetric/shifted rejection\n";
}
