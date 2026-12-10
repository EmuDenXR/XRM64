#include <cassert>
#include <iostream>
#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRBackdropMath.h"
#include "RMGXRCameraProjectionFactor.h"
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;namespace d=rmgxr::two_d;namespace c=rmgxr::camera;
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");VI.width=320;VI.height=228;gDP.colorImage.width=320;gDP.colorImage.address=0x279c0;gDP.depthImageAddress=0x5ce600;gSP.geometryMode=0x200004;
 // Observed Game1 early main-color rectangle tiles: original game projection
 // remains the preceding camera; source RDP rectangles ignore it.
 auto*p=&gSP.matrix.projection[0][0];p[0]=-2.4142f;p[5]=2.4142f;p[10]=1.01004f;p[11]=1;p[12]=1689.94f;p[13]=-31.3846f;p[14]=-40.3013f;p[15]=-20;
 unsigned checks=0;assert(o::SharedBackdrop(0,19,32,83,true,false,false));++checks;
 for(float x:{0.f,32.f,64.f,96.f,128.f,160.f,192.f,224.f,256.f,288.f})for(float y:{19.f,83.f,147.f}){assert(o::SharedBackdrop(x,y,x+32,y+64,true,false,false));++checks;}
 o::gSharedPhase.World();assert(!o::SharedBackdrop(0,19,32,83,true,false,false));o::gSharedPhase.Reset();assert(o::SharedBackdrop(0,19,32,83,true,false,false));checks+=2;
 assert(!o::SharedBackdrop(0,19,32,83,true,false,true));assert(!o::SharedBackdrop(0,19,32,83,true,true,false));assert(!o::SharedBackdrop(0,19,32,83,false,false,false));assert(!o::SharedBackdrop(-8,19,32,83,true,false,false));assert(!o::SharedBackdrop(0,19,0,83,true,false,false));checks+=5;
 for(unsigned cycle:{G_CYC_COPY,G_CYC_FILL}){gDP.otherMode.cycleType=cycle;assert(o::SharedBackdrop(0,19,32,83,true,false,false)==(cycle==G_CYC_COPY));++checks;}gDP.otherMode.cycleType=G_CYC_1CYCLE;
 gDP.otherMode.depthUpdate=1;assert(!o::SharedBackdrop(0,19,32,83,true,false,false));gDP.otherMode.depthUpdate=0;gDP.otherMode.depthCompare=1;assert(!o::SharedBackdrop(0,19,32,83,true,false,false));gDP.otherMode.depthCompare=0;checks+=2;
 gDP.colorImage.address=gDP.depthImageAddress;assert(!o::SharedBackdrop(0,19,32,83,true,false,false));gDP.colorImage.address=0x279c0;gDP.colorImage.width=64;assert(!o::SharedBackdrop(0,19,32,83,true,false,false));gDP.colorImage.width=320;checks+=2;
 std::fill(p,p+16,0);p[0]=2.f/320;p[5]=-2.f/240;p[12]=-1;p[13]=1;p[15]=1;assert(!o::SharedBackdrop(0,19,32,83,true,false,false));++checks;
 c::Matrix lens{};lens[0]=lens[5]=1;lens[10]=-1.02f;lens[11]=-1;lens[14]=-2.02f; c::Matrix inverse{},a{},b{};assert(c::InversePerspective(lens.data(),inverse));auto eye=lens;assert(rmgxr::backdrop::RotationOnly(inverse,eye,a));eye[12]=800;eye[13]=-1200;eye[14]=3000;assert(rmgxr::backdrop::RotationOnly(inverse,eye,b));for(int i=0;i<16;++i)assert(std::abs(a[i]-b[i])<1e-5f);checks+=3;
 for(float x:{-1.f,-.5f,0.f,.5f,1.f})for(float y:{-1.f,0.f,1.f}){float w=a[3]*x+a[7]*y+a[15];assert(w>0);assert(std::abs((a[0]*x+a[4]*y+a[12])/w-x)<1e-5f);assert(std::abs((a[1]*x+a[5]*y+a[13])/w-y)<1e-5f);++checks;}
 inverse[14]=0;assert(!rmgxr::backdrop::RotationOnly(inverse,eye,a));++checks;
 // Exact observed combined camera lens must be recoverable without ROM data.
 const float observed[16]={-2.4142f,0,0,0,0,2.4142f,0,0,0,0,1.01004f,1,1689.94f,-31.3846f,-40.3013f,-20};assert(c::InverseCameraProjection(observed,inverse));++checks;
 // Captured shifted orthographic sky canvas: no ROM/segment table used.
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=3887104;gDP.depthImageAddress=1024;
 gDP.otherMode._u64=0x882c3f0f0a4000ULL;gSP.geometryMode=8708;gSP.texture.on=1;o::gSharedPhase.Reset();
 const float scrolling[]={.00624084473f,0,0,0,0,.00833129883f,0,0,0,0,-.666656494f,0,-5,-3.71665955f,-1,1};
 std::copy(scrolling,scrolling+16,p);std::copy(scrolling,scrolling+16,&gSP.matrix.combined[0][0]);
 SPVertex tiles[6]{};for(unsigned i=0;i<6;++i){tiles[i].x=i%3==1?0:-1;tiles[i].y=i%3==2?1:.282363892f;tiles[i].z=-.333343506f;tiles[i].w=1;}
 struct Mesh{SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403;}mesh{tiles,6};
 assert(o::ScrollingRasterBackdrop(mesh)&&!o::PixelUI());++checks;
 o::gSharedPhase.World();assert(!o::ScrollingRasterBackdrop(mesh));o::gSharedPhase.Reset();++checks;
 gDP.otherMode.depthCompare=1;assert(!o::ScrollingRasterBackdrop(mesh));gDP.otherMode.depthCompare=0;++checks;
 gSP.geometryMode|=G_ZBUFFER;assert(!o::ScrollingRasterBackdrop(mesh));gSP.geometryMode&=~G_ZBUFFER;++checks;
 tiles[1].z+=.1;assert(!o::ScrollingRasterBackdrop(mesh));tiles[1].z=tiles[0].z;++checks;
 tiles[1].modify=MODIFY_XY;assert(!o::ScrollingRasterBackdrop(mesh));tiles[1].modify=0;++checks;
 assert(!o::ScrollingRasterBackdrop(mesh,true)&&!o::ScrollingRasterBackdrop(mesh,false,true));++checks;
 p[12]=-100;gSP.matrix.combined[3][0]=-100;assert(!o::ScrollingRasterBackdrop(mesh));++checks;
 std::cout<<checks<<" shared raster checks PASS: actual early tile grid; phase/world reset; feedback/S2DEX/UI/target/depth/clear guards, original COPY admitted; recovered source lens; direct rotation-only rays ignore head translation/IPD\n";
}
