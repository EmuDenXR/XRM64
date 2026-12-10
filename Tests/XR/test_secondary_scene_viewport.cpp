#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRNativeClipPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};RSPInfo RSP{};Config config{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
const float mirrorP[]={-2.4178772f,.245422363f,-.783355713f,-.765762329f,-.0173187256f,-5.01828003f,-.0611572266f,-.0597839355f,2.89312744f,.175064087f,-.655044556f,-.640319824f,0,0,-101.149414f,0};
int main(){using namespace rmgxr;u8 syntheticHeader[64]{};HEADER=syntheticHeader;_putenv_s("RMG_XR_GENERIC_PROJECTION","1");
 _putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_NATIVE_UNCLIPPED","1");_putenv_s("RMG_XR_NATIVE_CAMERA","1");_putenv_s("RMG_XR_DIRECT_EYES","1");frame_environment::Local().Reset();
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=4040704;gDP.depthImageAddress=3733504;config.frameBufferEmulation.N64DepthCompare=Config::dcDisable;
 const auto setup=[](){std::copy(mirrorP,mirrorP+16,&gSP.matrix.projection[0][0]);gSP.viewport.vscale[0]=-62;gSP.viewport.vscale[1]=46.5f;gSP.viewport.vtrans[0]=160;gSP.viewport.vtrans[1]=31;gDP.scissor.ulx=98;gDP.scissor.uly=16;gDP.scissor.lrx=222;gDP.scissor.lry=46;};setup();
 assert(overlay::ReflectedSceneViewport());assert(!clip_policy::Requested());SPVertex v[3]{};for(auto&x:v)x.w=1;assert(!clip_policy::Batch(v,3,nullptr,3));assert(!clip_policy::Triangle(v[0],v[1],v[2]));
 // Same projection, different viewport: cached P must not retain/reject by camera alone.
 gSP.viewport.vscale[0]=148;gSP.viewport.vscale[1]=111;gSP.viewport.vtrans[1]=120;gDP.scissor.ulx=12;gDP.scissor.uly=9;gDP.scissor.lrx=308;gDP.scissor.lry=231;assert(!overlay::ReflectedSceneViewport());assert(clip_policy::Requested());setup();assert(!clip_policy::Requested());
 // New8381 capture: same camera but vertically cropped to9..21.
 gDP.scissor.uly=9;gDP.scissor.lry=21;assert(overlay::ReflectedSceneViewport()&&!clip_policy::Requested());
 unsigned bands=0;for(unsigned top=0;top<77;++top)for(unsigned bottom=top+1;bottom<=77;++bottom){gDP.scissor.uly=top;gDP.scissor.lry=bottom;assert(overlay::ReflectedSceneViewport()&&!clip_policy::Requested());++bands;}assert(bands==3003);
 gDP.scissor.ulx=120;gDP.scissor.lrx=140;gDP.scissor.uly=10;gDP.scissor.lry=11;assert(overlay::ReflectedSceneViewport());
 gDP.scissor.ulx=96;assert(!overlay::ReflectedSceneViewport());setup();gDP.scissor.lry=100;assert(!overlay::ReflectedSceneViewport());setup();gDP.scissor.lry=gDP.scissor.uly;assert(!overlay::ReflectedSceneViewport());setup();
 unsigned source=0,hud=0,eyes=0;for(unsigned i=0;i<101;++i)scene_viewport::Dispatch(1,[&]{++source;++hud;});for(unsigned i=0;i<64;++i)scene_viewport::Dispatch(2,[&]{++source;++hud;});assert(source==64&&hud==64&&eyes==0);scene_viewport::Dispatch(0,[&]{++source;++hud;});assert(source==65&&hud==65);
 gSP.viewport.vscale[0]=62;assert(!overlay::ReflectedSceneViewport());setup();gSP.viewport.vscale[0]=-160;assert(!overlay::ReflectedSceneViewport());setup();gSP.viewport.vscale[1]=120;assert(!overlay::ReflectedSceneViewport());
 setup();gDP.scissor.ulx=12;gDP.scissor.uly=9;gDP.scissor.lrx=308;gDP.scissor.lry=231;assert(!overlay::ReflectedSceneViewport());
 setup();gDP.colorImage.address=gDP.depthImageAddress;assert(!overlay::ReflectedSceneViewport());gDP.colorImage.address=4040704;gDP.colorImage.width=64;assert(!overlay::ReflectedSceneViewport());gDP.colorImage.width=320;
 setup();gSP.viewport.vtrans[1]=120;gDP.scissor.uly=105;gDP.scissor.lry=135;assert(!overlay::ReflectedSceneViewport());
 setup();gSP.viewport.vscale[0]=NAN;assert(!overlay::ReflectedSceneViewport());setup();gSP.matrix.projection[0][3]=gSP.matrix.projection[1][3]=gSP.matrix.projection[2][3]=0;assert(!overlay::ReflectedSceneViewport());setup();gSP.matrix.projection[2][2]=INFINITY;assert(!overlay::ReflectedSceneViewport());
 setup();VI.width=gDP.colorImage.width=640;VI.height=480;gSP.viewport.vscale[0]=-124;gSP.viewport.vscale[1]=93;gSP.viewport.vtrans[0]=320;gSP.viewport.vtrans[1]=62;gDP.scissor.ulx=196;gDP.scissor.uly=32;gDP.scissor.lrx=444;gDP.scissor.lry=92;assert(overlay::ReflectedSceneViewport());
 // Captured positive-scale camera: wide shifted viewport, tiny centered
 // scissor. Original source clipping must own every secondary draw, not eyes.
 VI.width=gDP.colorImage.width=320;VI.height=240;
 const auto inset=[](){const float capturedP[]={0.f,3.33804321f,0.447479248f,0.44720459f,0.f,-1.66902161f,0.894973755f,0.894424438f,-2.79902649f,0.f,0.f,0.f,18608.0176f,-6575.76904f,-455.85022f,-435.571625f};std::copy(capturedP,capturedP+16,&gSP.matrix.projection[0][0]);gSP.viewport.vscale[0]=144;gSP.viewport.vscale[1]=108;gSP.viewport.vtrans[0]=160;gSP.viewport.vtrans[1]=160;gDP.scissor.ulx=128;gDP.scissor.uly=132;gDP.scissor.lrx=192;gDP.scissor.lry=188;};inset();
 assert(overlay::ReflectedSceneViewport());assert(!clip_policy::Requested());assert(!clip_policy::Batch(v,3,nullptr,3));assert(!clip_policy::Triangle(v[0],v[1],v[2]));
 unsigned insetSource=0,insetHud=0;for(unsigned route:{0U,1U,2U})scene_viewport::Dispatch(route,[&]{++insetSource;++insetHud;});assert(insetSource==2&&insetHud==2);
 gSP.viewport.vtrans[1]=120;assert(!overlay::ReflectedSceneViewport());assert(clip_policy::Requested());inset();
 gDP.scissor.ulx=120;assert(!overlay::ReflectedSceneViewport());inset();gDP.scissor.lry=200;assert(!overlay::ReflectedSceneViewport());inset();
 gDP.scissor.ulx=8;gDP.scissor.uly=8;gDP.scissor.lrx=312;gDP.scissor.lry=232;assert(!overlay::ReflectedSceneViewport());inset();
 gSP.viewport.vscale[0]=32;gSP.viewport.vscale[1]=28;assert(!overlay::ReflectedSceneViewport());inset(); // A local object/viewport alone cannot seed.
 gDP.colorImage.address=gDP.depthImageAddress;assert(!overlay::ReflectedSceneViewport());gDP.colorImage.address=4040704;inset();
 gDP.colorImage.width=32;assert(!overlay::ReflectedSceneViewport());gDP.colorImage.width=320;
 gSP.matrix.projection[0][3]=gSP.matrix.projection[1][3]=gSP.matrix.projection[2][3]=0;assert(!overlay::ReflectedSceneViewport());inset();
 gDP.scissor.ulx=NAN;assert(!overlay::ReflectedSceneViewport());inset();
 VI.width=gDP.colorImage.width=640;VI.height=480;gSP.viewport.vscale[0]=288;gSP.viewport.vscale[1]=216;gSP.viewport.vtrans[0]=320;gSP.viewport.vtrans[1]=320;gDP.scissor.ulx=256;gDP.scissor.uly=264;gDP.scissor.lrx=384;gDP.scissor.lry=376;assert(overlay::ReflectedSceneViewport()&&!clip_policy::Requested());
 std::cout<<"Secondary scene viewport PASS: captured mirrored port/P owns165prior and114new mirror batches;3003moving clip bands stay secondary;101preclip cannot hit eyes,64originalclipped become source+HUD; native expansion off only for that port, same-P primary cache recovers; target/clear/fullscreen/positive/ortho/NaN guards and doubled raster. Positive clipped inset also uses source+HUD; primary/fade/split-screen/local/aux/depth/ortho/NaN guards. No ROM rule.\n";
}
