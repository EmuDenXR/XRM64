#include <cassert>
#include <iostream>
#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRBackdropMath.h"
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;namespace r=rmgxr::shared_raster;namespace b=rmgxr::backdrop;namespace c=rmgxr::camera;
int main(){
 _putenv_s("RMG_XR_LEGACY_2D","0");_putenv_s("RMG_XR_SHARED_2D","1");VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=0x34000;gDP.depthImageAddress=0x5d5600;auto*p=&gSP.matrix.projection[0][0];std::fill(p,p+16,0);p[0]=2.f/320;p[5]=-2.f/240;p[12]=-1;p[13]=1;p[15]=1;
 unsigned checks=0;
 // Actual E4500008/00000000 first welcome row: encoded10.2 coordinates.
 assert(!o::SharedBackdrop(0,0,1280,8,true,false,false));++checks;
 for(unsigned y=0;y<960;y+=8){auto q=r::QuarterPixels(0,y,1280,y+8);assert(q.x0==0&&q.x1==320&&q.y0==y*.25f&&q.y1==y*.25f+2);assert(o::SharedBackdrop(q.x0,q.y0,q.x1,q.y1,true,false,false));checks+=2;}
 auto q=r::QuarterPixels(81,43,209,171);assert(q.x0==20.25f&&q.y0==10.75f&&q.x1==52.25f&&q.y1==42.75f);++checks;
 c::Matrix h{};h[0]=.33f;h[5]=.42f;h[10]=h[15]=1;std::array<float,4>cover{};assert(b::CoverBounds(h,cover));assert(cover[0]<-3&&cover[1]>3&&cover[2]<-2.38f&&cover[3]>2.38f);checks+=2;
 for(float shift:{-.3f,0.f,.3f}){h[12]=shift;assert(b::CoverBounds(h,cover));for(float x:{-1.f,1.f})for(float y:{-1.f,1.f}){float sx=(x-shift)/h[0],sy=y/h[5];assert(sx>=cover[0]&&sx<=cover[1]&&sy>=cover[2]&&sy<=cover[3]);++checks;}}
 h={};assert(!b::CoverBounds(h,cover));h[0]=h[5]=1;h[15]=-1;assert(!b::CoverBounds(h,cover));checks+=2;
 assert(!b::CanExtendClipEdges(h));
 h[15]=1;h[3]=.7f;h[0]=.3f;assert(!b::CoverBounds(h,cover)&&b::CanExtendClipEdges(h));
 h[3]=1;assert(!b::CanExtendClipEdges(h));
 h[3]=0;h[0]=-1;assert(!b::CanExtendClipEdges(h));
 h[0]=1;h[1]=h[4]=1;assert(!b::CanExtendClipEdges(h));
 h[1]=h[4]=0;h[12]=NAN;assert(!b::CanExtendClipEdges(h));checks+=6;
 std::cout<<checks<<" raster adapter and eye-cover checks PASS: all120 actual encoded menu rows normalize to320x2; raw1280 rejected, converted pixels admitted; subpixels preserved; narrow/asymmetric eye coverage bounds; invalid/behind-plane rejected\n";
}
