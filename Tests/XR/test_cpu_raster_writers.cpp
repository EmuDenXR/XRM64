#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
struct Params{bool rmgxrScreenSpace=true,rmgxrScreenBackdrop=false;SPVertex*vertices=nullptr;unsigned verticesCount=4;void*elements=nullptr;};
struct Buffer{bool m_isMainBuffer=true,m_isDepthBuffer=false;unsigned m_startAddress=100,m_width=640,m_height=480;rmgxr::cpu_canvas::Surface m_rmgxrCpuCanvas;};
int main(){namespace c=rmgxr::cpu_canvas;namespace o=rmgxr::overlay;namespace t=rmgxr::two_d;
 _putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=640;VI.height=480;gDP.colorImage.address=100;gDP.depthImageAddress=1000000;
 float*l=&gSP.matrix.projection[0][0];l[0]=.00624084473f;l[5]=.00833129883f;l[10]=-.5f;l[12]=l[13]=-1;l[15]=1;
 gDP.otherMode._u64=0x82c7f0f0a4001ULL;gSP.geometryMode=8389124;gSP.textureTile[0]=&gDP.tiles[0];gDP.tiles[0].textureMode=TEXTUREMODE_BGIMAGE;
 SPVertex v[4]{};Params p{true,false,v};for(unsigned i=0;i<4;++i){v[i].x=(i&1)?640:0;v[i].y=(i&2)?47:12;v[i].w=1;v[i].modify=MODIFY_ALL;}
 assert(o::ScreenBgImageUI(p));assert(c::FlatScreenVertices(p));
 Buffer b;b.m_rmgxrCpuCanvas.Upload(640,480,true,false,false);
 const bool raster=c::RasterTriangle(o::ScreenBgImageUI(p),c::FlatScreenVertices(p),true,false,false,false);assert(raster);
 // Production used to invalidate before this decoded image proof existed.
 if(!raster)b.m_rmgxrCpuCanvas.Invalidate(c::Cause::Triangles);
 gDP.otherMode._u64=0x802c0f00504240ULL;o::ObserveCpuRasterUi(&b,true,true);assert(o::CompleteCpuRasterMenu(&b));
 for(unsigned flags=0;flags<64;++flags){const bool img=flags&1,flat=flags&2,ui=flags&4,bg=flags&8,world=flags&16,depth=flags&32;
  const bool ok=c::RasterTriangle(img,flat,ui,bg,world,depth);if(world||depth)assert(!ok);if(!img&&!flat)assert(!ok);
 }
 assert(!c::RasterTriangle(false,false,false,false,false,false));
 p.rmgxrScreenSpace=false;assert(!c::FlatScreenVertices(p));p.rmgxrScreenSpace=true;
 v[0].w=2;assert(!c::FlatScreenVertices(p));v[0].w=1;v[0].z=.1f;assert(!c::FlatScreenVertices(p));v[0].z=0;v[0].x=INFINITY;assert(!c::FlatScreenVertices(p));v[0].x=0;
 // Matching central role dispatch must preserve UI/backdrop, invalidate native world.
 assert(t::Resolve({0,false,true,false,false,true,false})==t::Role::Ui);
 assert(t::Resolve({0,false,false,false,true,false,false})==t::Role::Background);
 assert(t::Resolve({0,false,true,false,false,false,false})==t::Role::World);
 b.m_rmgxrCpuCanvas.Invalidate(c::Cause::Triangles);assert(!o::CompleteCpuRasterMenu(&b));
 std::cout<<"CPU raster writers PASS: actual decodedBGIMAGE proof survives until liveUI menu;64role/depth/world cases; perspective/nonfinite/unknown geometry still invalidates; source-role priority retained\n";
}
