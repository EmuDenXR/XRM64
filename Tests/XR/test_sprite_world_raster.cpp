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
 const float projection[]={2.80604553f,0,0,0,0,3.73204041f,0,0,0,0,-1.03173828f,-1,0,0,-130.031754f,0};std::copy(projection,projection+16,&gSP.matrix.projection[0][0]);
 SPVertex v[6]{};Params p{v,6};unsigned checks=0;
 o::gSharedPhase.Reset();o::gSharedPhase.spriteCanvas=true;o::gSharedPhase.world=true;o::gSharedPhase.spriteCanvasDrained=true;o::gSharedPhase.spriteCanvasScope=o::DmaMenuScope();std::copy(projection,projection+16,o::gSharedPhase.spriteCanvasProjection.begin());o::gSharedPhase.spriteCanvasW=448;o::gSharedPhase.spriteCanvasZ=332.187012f;
 gDP.otherMode._u64=0xa08cff00000001ULL;gSP.geometryMode=524288;
 const float platforms[][4]={
{161.0f,229.0f,193.0f,253.0f},
{97.0f,229.0f,129.0f,253.0f},
{33.0f,229.0f,65.0f,253.0f},
{129.0f,212.0f,161.0f,252.0f},
{65.0f,212.0f,97.0f,252.0f},
{161.0f,212.0f,177.0f,236.0f},
{49.0f,212.0f,65.0f,236.0f},
{81.0f,197.0f,113.0f,221.0f},
{113.0f,197.0f,145.0f,221.0f},
{49.0f,197.0f,81.0f,221.0f},
{145.0f,197.0f,177.0f,221.0f},
{145.0f,180.0f,161.0f,204.0f},
{65.0f,180.0f,81.0f,204.0f},
{129.0f,165.0f,161.0f,189.0f},
{65.0f,165.0f,97.0f,189.0f},
{97.0f,165.0f,129.0f,189.0f},
{129.0f,148.0f,145.0f,172.0f},
{81.0f,148.0f,97.0f,172.0f},
{113.0f,133.0f,145.0f,157.0f},
{81.0f,133.0f,113.0f,157.0f},
};
 for(const auto&b:platforms){assert(o::HudRect(b[0],b[1],b[2],b[3],true,false,false)&&o::SpriteWorldRaster());++checks;}
 const auto sp=gSP;const auto dp=gDP;const auto phase=o::gSharedPhase;
 auto reset=[&]{gSP=sp;gDP=dp;o::gSharedPhase=phase;};
 gDP.otherMode.depthCompare=1;assert(!o::SpriteWorldRaster());++checks;reset();gDP.otherMode.depthUpdate=1;assert(!o::SpriteWorldRaster());++checks;reset();
 o::gSharedPhase.spriteCanvasDrained=false;assert(!o::SpriteWorldRaster());++checks;reset();o::gSharedPhase.world=false;assert(!o::SpriteWorldRaster());++checks;reset();
 gDP.colorImage.address+=1024;assert(!o::SpriteWorldRaster());++checks;reset();gSP.matrix.projection[0][0]+=.01f;assert(!o::SpriteWorldRaster());++checks;reset();
 std::fill(&gSP.matrix.projection[0][0],&gSP.matrix.projection[0][0]+16,0);gSP.matrix.projection[0][0]=2.f/320;gSP.matrix.projection[1][1]=2.f/240;gSP.matrix.projection[3][3]=1;assert(!o::SpriteWorldRaster());++checks;reset();
 gSP.textureTile[0]=&gDP.tiles[0];gDP.tiles[0].textureMode=TEXTUREMODE_FRAMEBUFFER;assert(!o::SpriteWorldRaster());++checks;reset();o::gSharedPhase.Reset();assert(!o::SpriteWorldRaster());++checks;
 std::cout<<checks<<" sprite world raster checks PASS:20captured platform pieces, source-plane scope and HUD/depth/feedback/camera/reset guards\n";
}
