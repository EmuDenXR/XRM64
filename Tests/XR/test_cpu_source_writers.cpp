#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRResidentRaster.h"
#include "RMGXRPaperDialogue.h"
#include "RMGXRManualDraw.h"
#include "fixtures/resident_raster.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
struct FrameBuffer{unsigned m_startAddress=3578496,m_width=640;bool m_isMainBuffer=true,m_isDepthBuffer=false;rmgxr::cpu_canvas::Surface m_rmgxrCpuCanvas;rmgxr::resident_raster::Surface m_rmgxrResidentRaster;};
struct List{FrameBuffer buffer;FrameBuffer*findBuffer(unsigned address){return address==buffer.m_startAddress?&buffer:nullptr;}};
List source;List&frameBufferList(){return source;}
#define LOG(...) ((void)0)
namespace rmgxr::native_stereo_probe {
 unsigned long long gDirectSerial=100;
 void CompatibilityAttempt(bool,unsigned){}
 std::uint64_t SharedRomKey() { return 0; }
 #include "NativeCpuCanvas.inl"
}
struct Params{SPVertex*vertices;unsigned verticesCount=4,rmgxrRoute=1;};
struct Tiles{bool usesTile(unsigned)const{return false;}};
struct RasterParams{bool rmgxrCopyPass=false,rmgxrCpuPresentation=false,rmgxrSourceClear=false,rmgxrRasterWorld=false,texrect=true;SPVertex*vertices;unsigned verticesCount=4;Tiles*combiner=nullptr;};
int main(){namespace n=rmgxr::native_stereo_probe;namespace c=rmgxr::cpu_canvas;namespace t=rmgxr::two_d;
 gDP.colorImage.address=3578496;auto&surface=source.buffer.m_rmgxrCpuCanvas;
 VI.width=640;VI.height=480;gDP.colorImage.width=640;
 SPVertex rect[4]{};for(auto&v:rect)v.w=1;rect[3].x=640;rect[3].y=480;
 RasterParams rp{false,false,true,false,true,rect};
 auto replay=[&]{rp.rmgxrSourceClear=false;for(const auto&row:resident_raster_fixture::updates){rp.texrect=row.textured;rect[0].x=row.r[0];rect[0].y=row.r[1];rect[3].x=row.r[2];rect[3].y=row.r[3];n::ObserveResidentRasterRect(rp);}};
 replay();assert(!n::CompleteResidentRaster()); // Current captures alone do not establish the saved artwork.
 rp.rmgxrSourceClear=true;n::ObserveResidentRasterRect(rp);assert(!n::CompleteResidentRaster());
 replay();assert(n::CompleteResidentRaster());
 n::ObserveCpuCanvasWorld(t::Role::World,0);assert(n::CompleteResidentRaster()); // RDP routing is not a geometry writer.
 float*l=&gSP.matrix.projection[0][0];l[0]=1.81065369f;l[5]=2.41419983f;l[11]=-.999984741f;l[15]=0;
 SPVertex v[4]{};for(unsigned i=0;i<4;++i){v[i].w=(i&1)?637.194336f:618.717102f;v[i].z=(i&1)?445.653473f:426.885315f;}
 Params p{v};surface.Upload(640,480,true,false,false);
 // Exact1.08G first-loss state: flags256, four perspective vertices, eye-only.
 n::ObserveCpuCanvasTriangle(p,false,256);n::ObserveCpuCanvasWorld(t::Role::World,1);
 assert(n::CompleteResidentRaster()); // Eye-only preclip is not source ownership.
 assert(surface.Complete(640,480,480)&&surface.invalidations==0&&surface.cause==unsigned(c::Cause::Upload)&&surface.triangleCount==0);
 // If original clipping emits nothing, no source draw reaches route2; leave it valid.
 for(unsigned i=0;i<100;++i)n::ObserveCpuCanvasTriangle(p,false,256);
 assert(surface.Complete(640,480,480)&&surface.invalidations==0);
 // A real source-after-preclip draw still invalidates and records perspective data.
 p.rmgxrRoute=2;n::ObserveCpuCanvasTriangle(p,false,512);
 assert(!n::CompleteResidentRaster()); // Original geometry invalidates retained raster immediately.
 assert(!surface.Complete(640,480,480)&&surface.cause==unsigned(c::Cause::Triangles)&&surface.invalidations==1&&surface.triangleFlags==512&&surface.triangleCount==4);
 assert(surface.triangleWZ[0]==618.717102f&&surface.triangleWZ[1]==637.194336f&&surface.triangleLens[2]==-.999984741f);
 surface.Upload(640,480,true,false,false);p.rmgxrRoute=0;n::ObserveCpuCanvasTriangle(p,false,0);assert(!surface.width);
 surface.Upload(640,480,true,false,false);n::ObserveCpuCanvasWorld(t::Role::World,0);assert(!surface.width&&surface.cause==unsigned(c::Cause::WorldPair));
 surface.Upload(640,480,true,false,false);p.rmgxrRoute=2;n::ObserveCpuCanvasTriangle(p,true,2);assert(surface.width==640);
 for(auto role:{t::Role::Ui,t::Role::Background,t::Role::Resolve,t::Role::AlreadyDrawn})n::ObserveCpuCanvasWorld(role,0);
 assert(surface.width==640);
 gDP.colorImage.address=999;n::ObserveCpuCanvasTriangle(p,false,0);assert(surface.width==640); // foreign target
 std::cout<<"CPU source writers PASS: actual production helpers; captured route1 perspective first-loss preserves source through100eye-only passes; actualroute2/normalworld source writes still invalidate; clipped-away original, typed raster, resolve and foreigntarget guards\n";
}
