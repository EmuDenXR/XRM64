#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRManualDraw.h"
#include "RMGXRResidentRaster.h"
#include "RMGXRPaperDialogue.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
struct FrameBuffer{unsigned m_startAddress=2963968,m_width=640,m_height=1;bool m_isMainBuffer=false,m_isDepthBuffer=false;rmgxr::cpu_canvas::Surface m_rmgxrCpuCanvas;rmgxr::resident_raster::Surface m_rmgxrResidentRaster;};
struct List{FrameBuffer buffer;FrameBuffer*findBuffer(unsigned a){return a==buffer.m_startAddress?&buffer:nullptr;}}source;
List&frameBufferList(){return source;}
#define LOG(...) ((void)0)
namespace rmgxr::native_stereo_probe {unsigned long long gDirectSerial=1;unsigned attempts=0;
 void CompatibilityAttempt(bool copy,unsigned route){assert(!copy&&route==0);++attempts;}
 std::uint64_t SharedRomKey() { return 0; }
 #include "NativeCpuCanvas.inl"
}
struct Params{bool rmgxrScreenSpace=false;SPVertex*vertices=nullptr;unsigned verticesCount=6,rmgxrRoute=0;};
int main(){namespace o=rmgxr::overlay;namespace n=rmgxr::native_stereo_probe;namespace c=rmgxr::cpu_canvas;namespace t=rmgxr::two_d;
 _putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=640;VI.height=480;gDP.colorImage.address=2963968;gDP.depthImageAddress=2537344;gDP.otherMode._u64=0x802c0f00504240ULL;
 float*l=&gSP.matrix.projection[0][0];l[0]=.00624084473f;l[5]=.00833129883f;l[10]=-.5f;l[12]=l[13]=-1;l[15]=1;
 SPVertex v[6]{};for(unsigned i=0;i<6;++i){v[i].x=(i%2)?1:-1;v[i].y=(i%3)?1:-1;v[i].w=1;}
 Params p{false,v};auto&b=source.buffer;b.m_rmgxrCpuCanvas.Upload(640,480,true,false,false);
 // Exact first writer from1.08H: marker0,count6, pixelP,W1,Z0. Initial height1 is bookkeeping only.
 assert(!c::FlatScreenVertices(p)&&c::FlatVertices(p)&&o::CpuOrthoCanvas(&b,p));
 unsigned calls=0;for(unsigned route:{1U,0U,2U}){
  o::gSharedPhase.Reset();p.rmgxrRoute=route;unsigned before=calls,attempt=n::attempts;
  {n::CpuCanvasTriangleScope scope(o::CpuOrthoCanvas(&b,p),route);
   n::ObserveCpuCanvasTriangle(p,true,1024|(route<<8));n::ObserveCpuCanvasWorld(t::Role::World,route);
   assert(n::DispatchCpuCanvasSource(route,[&]{++calls;}));
   assert(calls-before==(route==1?0:1)&&n::attempts-attempt==(route==1?0:1));
   assert(b.m_rmgxrCpuCanvas.width==640&&!o::gSharedPhase.world&&!o::gSharedPhase.geometry);
  }
  assert(!n::gCpuCanvasSourceOnly&&!n::gCpuCanvasRasterWriter);
 }
 // Publish only after the actual displayed buffer is complete/main, not a same-size producer.
 assert(!o::CompleteCpuRasterMenu(&b));b.m_height=480;b.m_isMainBuffer=true;assert(o::CompleteCpuRasterMenu(&b));
 o::gSharedPhase.world=true;
 {n::CpuCanvasTriangleScope flat(true,0);assert(!n::DispatchCpuCanvasSource(0,[&]{++calls;}));
  {n::CpuCanvasTriangleScope actor(false,0);n::ObserveCpuCanvasWorld(t::Role::World,0);assert(!b.m_rmgxrCpuCanvas.width);}
  assert(n::gCpuCanvasRasterWriter&&!n::gCpuCanvasSourceOnly);
 }
 assert(!n::gCpuCanvasRasterWriter);o::gSharedPhase.Reset();b.m_rmgxrCpuCanvas.Upload(640,480,true,false,false);
 l[11]=-.999984741f;l[15]=0;assert(!o::CpuOrthoCanvas(&b,p));l[11]=0;l[15]=1;
 v[0].w=618;assert(!o::CpuOrthoCanvas(&b,p));v[0].w=1;v[0].z=.1f;assert(!o::CpuOrthoCanvas(&b,p));v[0].z=0;
 v[0].x=INFINITY;assert(!o::CpuOrthoCanvas(&b,p));v[0].x=-1;
 gDP.otherMode.depthCompare=1;assert(!o::CpuOrthoCanvas(&b,p));gDP.otherMode.depthCompare=0;
 b.m_isDepthBuffer=true;assert(!o::CpuOrthoCanvas(&b,p));b.m_isDepthBuffer=false;
 b.m_startAddress+=8;assert(!o::CpuOrthoCanvas(&b,p));b.m_startAddress-=8;
 b.m_width=320;assert(!o::CpuOrthoCanvas(&b,p));b.m_width=640;
 b.m_rmgxrCpuCanvas.Invalidate();assert(!o::CpuOrthoCanvas(&b,p));
 std::cout<<"CPU ortho canvas PASS: exact six unmarkedW1Z0/pixel640VI-320RSP writer; actualproduction dispatch sourceonce/zeroeye callbacks, preclipzero, route2counting, scope restoration, late complete/main publication, mixed-world and perspective/depth/producer/foreign/nonfinite negatives\n";
}
