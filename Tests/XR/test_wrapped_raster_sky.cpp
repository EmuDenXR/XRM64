#include "RMGXREnvironmentMesh.h"
#include "RMGXRProjectiveSky.h"
#include "RMGXRInspectorRoutes.h"
#include "RMGXRCameraProjectionFactor.h"
#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRForcedProjection.h"
#include <GL/glcorearb.h>
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace camera=rmgxr::camera;namespace overlay=rmgxr::overlay;namespace two_d=rmgxr::two_d;
bool DirectEnabled(){return true;}
#define LOG(...) ((void)0)
uint64_t gDirectSerial=1;
#include "NativeEnvironmentMesh.inl"
struct RasterVertex{float x,y,z,w,s0,t0,s1=0,t1=0;};
struct Combiner{bool second=false;bool usesTile(unsigned t)const{return t==0||second;}}combiner;
struct Params{RasterVertex*vertices;unsigned verticesCount=4;bool texrect=true,rmgxrBackdrop=true,rmgxrCopyPass=false,rmgxrHud=false;Combiner*combiner=&::combiner;};
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");
 VI.width=gDP.colorImage.width=400;VI.height=300;gDP.colorImage.address=1024;gDP.depthImageAddress=2048;
 gDP.otherMode._u64=0x10ac4fc7024004ULL;gSP.textureTile[0]=&gDP.tiles[0];gDP.tiles[0].masks=gDP.tiles[0].maskt=5;
 gDP.scissor.lrx=400;gDP.scissor.lry=300;gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=200;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=150;
 const float projection[16]={1.46168518f,0,0,0,0,1.94891357f,0,0,0,0,-1.00784302f,-1,0,0,-64.2509766f,0};std::copy(projection,projection+16,&gSP.matrix.projection[0][0]);
 RasterVertex v[]={{0,0,0,1,833.6875f,765.46875f},{400,0,0,1,933.6875f,765.46875f},{0,300,0,1,833.6875f,840.46875f},{400,300,0,1,933.6875f,840.46875f}};Params p{v};
 auto full=ObserveWrappedRasterSky(p);assert(full&&full.periodic&&std::abs(full.bounds[1]-.92f)<.00001f&&std::abs(full.phase-1.f/48)<.00001f);
 {EnvironmentDrawScope periodScope(full);assert(rmgxr::mixed_raster::periodicRaster);}assert(!rmgxr::mixed_raster::periodicRaster);
 gSP.textureTile[1]=&gDP.tiles[1];gDP.tiles[1].masks=6;combiner.second=true;auto two=ObserveWrappedRasterSky(p);assert(two.periodic&&std::abs(two.bounds[1]-.28f)<.00001f);combiner.second=false;gSP.textureTile[1]=nullptr;
 gDP.tiles[0].mirrors=1;assert(std::abs(ObserveWrappedRasterSky(p).bounds[1]-.28f)<.00001f);gDP.tiles[0].mirrors=0;
 assert(std::abs(rmgxr::mixed_raster::RasterPeriodFraction(100,5,1,false,true,1)-.64f)<.000001f);
 assert(std::abs(rmgxr::mixed_raster::RasterPeriodFraction(3.125f,5,8,false,false,1.f/32)-.32f)<.000001f);
 std::array<float,4>b{-1,1,-1,1};float phase=0;assert(!rmgxr::mixed_raster::RasterMaterialWindow({.3f,.4f},2,b,phase));assert(!rmgxr::mixed_raster::RasterMaterialWindow({2.f,0},1,b,phase));
 assert(ObserveWrappedRasterSky(p));{EnvironmentDrawScope scope(ObserveWrappedRasterSky(p));assert(rmgxr::mixed_raster::poleFill&&gEnvironmentCanvasDraw&&gEnvironmentRasterCanvasDraw&&gEnvironmentCanvasBounds[0]==-1);}assert(!rmgxr::mixed_raster::poleFill&&!gEnvironmentCanvasDraw&&!gEnvironmentRasterCanvasDraw);
 overlay::gSharedPhase.World();assert(!ObserveWrappedRasterSky(p));overlay::gSharedPhase.Reset();
 gDP.otherMode.depthCompare=1;assert(!ObserveWrappedRasterSky(p));gDP.otherMode.depthCompare=0;gDP.otherMode.depthUpdate=1;assert(!ObserveWrappedRasterSky(p));gDP.otherMode.depthUpdate=0;
 gDP.otherMode.depthSource=G_ZS_PIXEL;assert(!ObserveWrappedRasterSky(p));gDP.otherMode.depthSource=G_ZS_PRIM;
 gDP.otherMode.c1_m1a=0;assert(!ObserveWrappedRasterSky(p));gDP.otherMode.c1_m1a=3;
 v[1].x=200;assert(!ObserveWrappedRasterSky(p));v[1].x=400;v[0].s0=NAN;assert(!ObserveWrappedRasterSky(p));v[0].s0=833.6875f;
 gDP.tiles[0].clamps=1;assert(!ObserveWrappedRasterSky(p));gDP.tiles[0].clamps=0;gDP.tiles[0].textureMode=TEXTUREMODE_FRAMEBUFFER;assert(!ObserveWrappedRasterSky(p));gDP.tiles[0].textureMode=TEXTUREMODE_NORMAL;
 gDP.colorImage.address=gDP.depthImageAddress;assert(!ObserveWrappedRasterSky(p));gDP.colorImage.address=1024;
 p.rmgxrCopyPass=true;assert(!ObserveWrappedRasterSky(p));p.rmgxrCopyPass=false;p.rmgxrHud=true;assert(!ObserveWrappedRasterSky(p));p.rmgxrHud=false;
 gSP.matrix.projection[2][3]=0;assert(!ObserveWrappedRasterSky(p));
 std::cout<<"Wrapped raster sky PASS: captured400x300 camera/rect/UV, source scope restoration; world/depth/fog-blender/crop/nonfinite/clamp/feedback/target/resolve/UI/ortho guards\n";
}
