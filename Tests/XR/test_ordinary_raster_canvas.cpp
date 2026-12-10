#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403;};
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=4040704;gDP.depthImageAddress=0;gSP.texture.on=1;gSP.geometryMode=524805;
 gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;
 gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;
 const float projection[]={.00624084473f,0,0,0,0,.00833129883f,0,0,0,0,-.001953125f,0,0,0,0,1};std::copy(projection,projection+16,&gSP.matrix.projection[0][0]);
 SPVertex v[6]{};Params p{v,6};unsigned checks=0;
 const float rows[][4]={
{14.0f,20.0f,46.0f,52.0f},
{46.0f,20.0f,78.0f,52.0f},
{78.0f,20.0f,110.0f,52.0f},
{110.0f,20.0f,142.0f,52.0f},
{142.0f,20.0f,174.0f,52.0f},
{174.0f,20.0f,206.0f,52.0f},
{206.0f,20.0f,238.0f,52.0f},
{238.0f,20.0f,270.0f,52.0f},
{270.0f,20.0f,302.0f,52.0f},
{302.0f,20.0f,334.0f,52.0f},
{14.0f,52.0f,46.0f,84.0f},
{46.0f,52.0f,78.0f,84.0f},
{78.0f,52.0f,110.0f,84.0f},
{110.0f,52.0f,142.0f,84.0f},
{142.0f,52.0f,174.0f,84.0f},
{174.0f,52.0f,206.0f,84.0f},
{206.0f,52.0f,238.0f,84.0f},
{238.0f,52.0f,270.0f,84.0f},
{270.0f,52.0f,302.0f,84.0f},
{302.0f,52.0f,334.0f,84.0f},
{14.0f,84.0f,46.0f,116.0f},
{46.0f,84.0f,78.0f,116.0f},
{78.0f,84.0f,110.0f,116.0f},
{110.0f,84.0f,142.0f,116.0f},
{142.0f,84.0f,174.0f,116.0f},
{174.0f,84.0f,206.0f,116.0f},
{206.0f,84.0f,238.0f,116.0f},
{238.0f,84.0f,270.0f,116.0f},
{270.0f,84.0f,302.0f,116.0f},
{302.0f,84.0f,334.0f,116.0f},
{14.0f,116.0f,46.0f,148.0f},
{46.0f,116.0f,78.0f,148.0f},
{78.0f,116.0f,110.0f,148.0f},
{110.0f,116.0f,142.0f,148.0f},
{142.0f,116.0f,174.0f,148.0f},
{174.0f,116.0f,206.0f,148.0f},
{206.0f,116.0f,238.0f,148.0f},
{238.0f,116.0f,270.0f,148.0f},
{270.0f,116.0f,302.0f,148.0f},
{302.0f,116.0f,334.0f,148.0f},
{14.0f,148.0f,46.0f,180.0f},
{46.0f,148.0f,78.0f,180.0f},
{78.0f,148.0f,110.0f,180.0f},
{110.0f,148.0f,142.0f,180.0f},
{142.0f,148.0f,174.0f,180.0f},
{174.0f,148.0f,206.0f,180.0f},
{206.0f,148.0f,238.0f,180.0f},
{238.0f,148.0f,270.0f,180.0f},
{270.0f,148.0f,302.0f,180.0f},
{302.0f,148.0f,334.0f,180.0f},
{14.0f,180.0f,46.0f,212.0f},
{46.0f,180.0f,78.0f,212.0f},
{78.0f,180.0f,110.0f,212.0f},
{110.0f,180.0f,142.0f,212.0f},
{142.0f,180.0f,174.0f,212.0f},
{174.0f,180.0f,206.0f,212.0f},
{206.0f,180.0f,238.0f,212.0f},
{238.0f,180.0f,270.0f,212.0f},
{270.0f,180.0f,302.0f,212.0f},
{302.0f,180.0f,334.0f,212.0f},
{14.0f,212.0f,46.0f,244.0f},
{46.0f,212.0f,78.0f,244.0f},
{78.0f,212.0f,110.0f,244.0f},
{110.0f,212.0f,142.0f,244.0f},
{142.0f,212.0f,174.0f,244.0f},
{174.0f,212.0f,206.0f,244.0f},
{206.0f,212.0f,238.0f,244.0f},
{238.0f,212.0f,270.0f,244.0f},
{270.0f,212.0f,302.0f,244.0f},
{302.0f,212.0f,334.0f,244.0f},
};
 const float sprites[][7]={
{-404.070557f,29.8563232f,404.070557f,268.706909f,332.187012f,448.0f,6.0f},
{-392.846375f,115.693253f,-325.501282f,205.262222f,332.187012f,448.0f,6.0f},
{-392.846375f,-164.209778f,-325.501282f,-74.6408081f,332.187012f,448.0f,6.0f},
{-303.052917f,70.9087677f,-213.25946f,190.334061f,332.187012f,448.0f,3.0f},
{-303.052917f,-208.994263f,-213.25946f,-89.5689697f,332.187012f,448.0f,3.0f},
{-157.13855f,238.850586f,-67.3450928f,358.275879f,332.187012f,448.0f,3.0f},
{-120.659958f,238.850586f,-30.8665009f,358.275879f,332.187012f,448.0f,3.0f},
{-101.017639f,238.850586f,-11.2241821f,358.275879f,332.187012f,448.0f,3.0f},
{-81.3753204f,238.850586f,8.4181366f,358.275879f,332.187012f,448.0f,3.0f},
{-53.3148651f,238.850586f,36.4785919f,358.275879f,332.187012f,448.0f,3.0f},
{-22.4483643f,238.850586f,67.3450928f,358.275879f,332.187012f,448.0f,3.0f},
{0.0f,108.229172f,44.8967285f,197.798141f,332.187012f,448.0f,6.0f},
{202.035278f,108.229172f,246.932007f,197.798141f,332.187012f,448.0f,6.0f},
{-319.889191f,-395.596283f,-230.095734f,-276.17099f,332.187012f,448.0f,3.0f},
{-289.022705f,-395.596283f,-199.229248f,-276.17099f,332.187012f,448.0f,3.0f},
{-258.156189f,-395.596283f,-168.362732f,-276.17099f,332.187012f,448.0f,3.0f},
{-227.289688f,-395.596283f,-137.496231f,-276.17099f,332.187012f,448.0f,3.0f},
{-199.229233f,-395.596283f,-109.435776f,-276.17099f,332.187012f,448.0f,3.0f},
{-386.11145f,-341.85437f,-332.236206f,-270.200256f,332.187012f,448.0f,6.0f},
};
 gDP.otherMode._u64=0x80acff00504241ULL;o::gSharedPhase.Reset();
 for(const auto&b:rows){assert(!o::SharedBackdrop(b[0],b[1],b[2],b[3],true,false,false));++checks;}
 assert(o::RasterHudCanvasActive()&&o::SpriteRasterCanvasActive());++checks;
 const float perspective[]={2.80604553f,0,0,0,0,3.73204041f,0,0,0,0,-1.03173828f,-1,0,0,-130.031754f,0};std::copy(perspective,perspective+16,&gSP.matrix.projection[0][0]);
 for(const auto&b:sprites){const unsigned ix[]={0,1,2,2,1,3};for(unsigned i=0;i<6;++i){v[i].x=ix[i]&1?b[2]:b[0];v[i].y=ix[i]&2?b[3]:b[1];v[i].z=b[4];v[i].w=b[5];v[i].a=1;}p.verticesCount=unsigned(b[6]);gDP.otherMode._u64=0x888cff00504241ULL;
  assert(o::HudTriangles(p)&&o::SpriteCanvasActive());if(rmgxr::two_d::StartsWorldPass({2,false,true,false,false,false,false},false))o::gSharedPhase.World();assert(!o::gSharedPhase.world);++checks;
 }
 // Non-COPY raster coverage cannot be proved by stale perspective, depth, feedback or FILL.
 const auto reset=[&]{o::gSharedPhase.Reset();gDP.otherMode._u64=0x80acff00504241ULL;};reset();
 for(const auto&b:rows)o::ObserveSpriteRasterCanvas(b[0],b[1],b[2],b[3],true,false);assert(!o::SpriteRasterCanvasActive());++checks;
 std::copy(projection,projection+16,&gSP.matrix.projection[0][0]);reset();gDP.otherMode.depthCompare=1;
 for(const auto&b:rows)o::ObserveSpriteRasterCanvas(b[0],b[1],b[2],b[3],true,false);assert(!o::SpriteRasterCanvasActive());++checks;
 reset();for(const auto&b:rows)o::ObserveSpriteRasterCanvas(b[0],b[1],b[2],b[3],true,true);assert(!o::SpriteRasterCanvasActive());++checks;
 reset();gDP.otherMode.cycleType=G_CYC_FILL;for(const auto&b:rows)o::ObserveSpriteRasterCanvas(b[0],b[1],b[2],b[3],true,false);assert(!o::SpriteRasterCanvasActive());++checks;
 std::cout<<checks<<" ordinary raster canvas checks PASS:70actual texrects +19font/icon batches with source counts; camera/depth/feedback/FILL guards\n";
}
