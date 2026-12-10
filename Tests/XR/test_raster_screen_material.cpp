#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRInspectorRoutes.h"
#include "RMGXRForcedProjection.h"
#include "RMGXRProjectiveSky.h"
#include "raster_material_fixture.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace camera=rmgxr::camera;namespace overlay=rmgxr::overlay;namespace two_d=rmgxr::two_d;namespace f=raster_material_fixture;
bool DirectEnabled(){return true;}
#define LOG(...) ((void)0)
uint64_t gDirectSerial=1;
#include "NativeEnvironmentMesh.inl"
struct RasterVertex{float x,y,z,w,s0,t0,s1,t1;};struct Params{RasterVertex*vertices;unsigned verticesCount=4;bool texrect=true,rmgxrBackdrop=false,rmgxrCopyPass=false,rmgxrHud=false;};
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=154624;gDP.depthImageAddress=4040704;gSP.geometryMode=517;
 gDP.scissor.ulx=22;gDP.scissor.uly=16;gDP.scissor.lrx=298;gDP.scissor.lry=224;gSP.viewport.vscale[2]=gSP.viewport.vtrans[2]=.499023438f;
 gDP.otherMode._u64=0x80bc3f00504a51ULL;unsigned panels=0;
 auto test=[&](const auto&list){for(auto&q:list){assert(overlay::UnprojectedReadonlyRasterUI(q[0],q[1],q[2],q[3],true,false,false));assert(overlay::HudRect(q[0],q[1],q[2],q[3],true,false,false));++panels;}};test(f::menu);gDP.otherMode._u64=0x80ac3f00504a51ULL;test(f::notice);test(f::copyright);
 const auto&r=f::menu[0];auto ui=[&]{return overlay::UnprojectedReadonlyRasterUI(r[0],r[1],r[2],r[3],true,false,false);};
 overlay::gSharedPhase.World();assert(!ui());overlay::gSharedPhase.Reset();overlay::gSharedPhase.geometry=true;assert(!ui());overlay::gSharedPhase.Reset();gSP.matrix.projection[0][0]=1;assert(!ui());gSP.matrix.projection[0][0]=0;gDP.otherMode.depthUpdate=1;assert(!ui());gDP.otherMode.depthUpdate=0;gDP.otherMode.depthSource=G_ZS_PRIM;assert(!ui());gDP.otherMode.depthSource=G_ZS_PIXEL;gDP.colorImage.address=gDP.depthImageAddress;assert(!ui());gDP.colorImage.address=154624;assert(!overlay::UnprojectedReadonlyRasterUI(r[0],r[1],r[2],r[3],true,false,true));
 gDP.otherMode._u64=0x802c7f0f0a4000ULL;gDP.combine.mux=0x39309661552eff7fULL;gDP.textureImage.format=G_IM_FMT_I;gDP.primColor.r=.2f;gDP.primColor.a=1;gDP.envColor.r=.698039234f;gDP.envColor.g=.82745105f;gDP.envColor.b=1;gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;
 RasterVertex v[4];Params p{v};for(unsigned sample=0;sample<2;++sample){auto*projection=sample?f::sky1Projection:f::sky0Projection;auto&points=sample?f::sky1:f::sky0;std::copy_n(projection,16,&gSP.matrix.projection[0][0]);for(unsigned i=0;i<4;++i)v[i]={points[i][0],points[i][1],points[i][2],points[i][3],points[i][4],points[i][5],points[i][6],points[i][7]};
  auto sky=ObserveIntensityRasterSky(p);assert(sky&&sky.canvas&&sky.raster&&sky.opaqueLive&&!sky.opaque);assert(sky.lens[0]>0&&sky.lens[1]>0);{EnvironmentDrawScope scope(sky);assert(rmgxr::mixed_raster::opaqueLive&&!rmgxr::mixed_raster::opaqueCapture);}assert(!rmgxr::mixed_raster::opaqueLive);
  overlay::gSharedPhase.World();assert(!ObserveIntensityRasterSky(p));overlay::gSharedPhase.Reset();gDP.otherMode.depthCompare=1;assert(!ObserveIntensityRasterSky(p));gDP.otherMode.depthCompare=0;gDP.textureImage.format=G_IM_FMT_RGBA;assert(!ObserveIntensityRasterSky(p));gDP.textureImage.format=G_IM_FMT_I;gDP.combine.saRGB1=1;assert(!ObserveIntensityRasterSky(p));gDP.combine.mux=0x39309661552eff7fULL;v[1].x-=50;assert(!ObserveIntensityRasterSky(p));v[1].x+=50;gDP.otherMode.c1_m1b=0;assert(!ObserveIntensityRasterSky(p));gDP.otherMode.c1_m1b=3;
 }
 std::cout<<"Raster screen materials PASS: "<<panels<<" captured title/menu/notice rows; two baked camera/sky pairs; target, world, projection, depth, feedback, material, blender and incomplete-cover rejects; live opaque scope restored\n";
}
