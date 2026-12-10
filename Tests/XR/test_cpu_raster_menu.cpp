#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
struct Buffer {bool m_isMainBuffer=true,m_isDepthBuffer=false;unsigned m_startAddress=2963968,m_endAddress=3578367,m_width=640,m_height=1,m_size=2;rmgxr::cpu_canvas::Surface m_rmgxrCpuCanvas;};
int main(){namespace o=rmgxr::overlay;_putenv_s("RMG_XR_SHARED_2D","1");
 VI.width=gDP.colorImage.width=640;VI.height=480;gDP.colorImage.address=2963968;gDP.depthImageAddress=2537344;
 gDP.otherMode._u64=0x802c0f00504240ULL;
 float*p=&gSP.matrix.projection[0][0];p[0]=.00624084473f;p[5]=.00833129883f;p[10]=-.5f;p[12]=p[13]=-1;p[15]=1;
 assert(!o::PixelUI()&&rmgxr::cpu_canvas::ScreenLens(p,640,480));
 Buffer a,b;b.m_startAddress=3578496;
 // Captured successful full initialization uploaded480 lines when bufferheight was1.
 a.m_rmgxrCpuCanvas.Upload(640,480,true,false,false);assert(!o::CompleteCpuRasterMenu(&a));
 a.m_height=480;o::ObserveCpuRasterUi(&a,true,true);assert(o::CompleteCpuRasterMenu(&a));
 o::gSharedPhase.cpuRasterMenu=o::CompleteCpuRasterMenu(&a);assert(o::gSharedPhase.PureRaster());
 for(unsigned i=0;i<20;++i){o::gSharedPhase.Reset();assert(!o::gSharedPhase.PureRaster());o::ObserveCpuRasterUi(&a,true,true);assert(o::CompleteCpuRasterMenu(&a));}
 assert(!o::CompleteCpuRasterMenu(&b)); // No address-only history proof.
 b.m_height=480;b.m_rmgxrCpuCanvas.Upload(640,480,true,false,false);
 gDP.colorImage.address=b.m_startAddress;assert(!o::CompleteCpuRasterMenu(&b));o::ObserveCpuRasterUi(&b,true,true);assert(o::CompleteCpuRasterMenu(&b));
 gDP.colorImage.address=a.m_startAddress;o::ObserveCpuRasterUi(&a,true,true);
 o::gSharedPhase.world=true;assert(!o::CompleteCpuRasterMenu(&a));o::gSharedPhase.world=false;
 o::gSharedPhase.geometry=true;assert(!o::CompleteCpuRasterMenu(&a));o::gSharedPhase.geometry=false;
 // Any geometry writer invalidates the live surface, not just this frame's role.
 a.m_rmgxrCpuCanvas.Invalidate();assert(!o::CompleteCpuRasterMenu(&a));o::gSharedPhase.Reset();o::ObserveCpuRasterUi(&a,true,true);assert(!o::CompleteCpuRasterMenu(&a));
 for(unsigned type=0;type<4;++type){a.m_rmgxrCpuCanvas.Upload(640,type==3?236:480,type!=0,type==1,type==2);o::ObserveCpuRasterUi(&a,true,true);assert(!o::CompleteCpuRasterMenu(&a));}
 a.m_rmgxrCpuCanvas.Upload(640,480,true,false,false);
 o::gSharedPhase.Reset();o::ObserveCpuRasterUi(&a,false,true);assert(!o::CompleteCpuRasterMenu(&a));o::ObserveCpuRasterUi(&a,true,false);assert(!o::CompleteCpuRasterMenu(&a));
 gDP.otherMode.depthCompare=1;o::ObserveCpuRasterUi(&a,true,true);assert(!o::CompleteCpuRasterMenu(&a));gDP.otherMode.depthCompare=0;
 float save=p[0];p[0]=.01f;o::ObserveCpuRasterUi(&a,true,true);assert(!o::CompleteCpuRasterMenu(&a));p[0]=save;
 o::ObserveCpuRasterUi(&a,true,true);assert(o::CompleteCpuRasterMenu(&a));
 a.m_isMainBuffer=false;assert(!o::CompleteCpuRasterMenu(&a));a.m_isMainBuffer=true;
 a.m_isDepthBuffer=true;assert(!o::CompleteCpuRasterMenu(&a));a.m_isDepthBuffer=false;
 a.m_width=320;assert(!o::CompleteCpuRasterMenu(&a));a.m_width=640;
 a.m_height=1;assert(!o::CompleteCpuRasterMenu(&a));a.m_height=480;
 gDP.colorImage.address+=8;assert(!o::CompleteCpuRasterMenu(&a));gDP.colorImage.address-=8;
 p[3]=1;assert(!rmgxr::cpu_canvas::ScreenLens(p,640,480));p[3]=0;p[5]*=2;assert(!rmgxr::cpu_canvas::ScreenLens(p,640,480));p[5]/=2;
 a.m_rmgxrCpuCanvas.Upload(640,4,true,false,false);assert(!o::CompleteCpuRasterMenu(&a));
 // Captured movie upload: no source texrect, inherited perspective, VI +one row.
 VI.width=gDP.colorImage.width=a.m_width=320;VI.height=a.m_height=240;
 a.m_endAddress=a.m_startAddress+320*240*2-1;a.m_rmgxrCpuCanvas.Upload(320,240,true,false,false);
 o::gSharedPhase.Reset();p[0]=1.29902649f;p[5]=1.73204041f;p[11]=-1;p[15]=207.846085f;
 assert(o::CompleteCpuRasterDisplay(&a,a.m_startAddress+640,237));
 assert(o::CompleteCpuRasterDisplay(&a,a.m_startAddress,240));
 for(unsigned bad=0;bad<9;++bad){o::gSharedPhase.Reset();unsigned origin=a.m_startAddress+640,height=237;
  if(bad==0)++origin;if(bad==1)origin+=1280;if(bad==2)height=240;
  if(bad==3)o::gSharedPhase.world=true;if(bad==4)o::gSharedPhase.geometry=true;
  if(bad==5)a.m_rmgxrCpuCanvas.Invalidate();if(bad==6)a.m_isMainBuffer=false;
  if(bad==7)a.m_isDepthBuffer=true;if(bad==8)a.m_endAddress=a.m_startAddress+100;
  assert(!o::CompleteCpuRasterDisplay(&a,origin,height));
  a.m_isMainBuffer=true;a.m_isDepthBuffer=false;a.m_endAddress=a.m_startAddress+320*240*2-1;
  a.m_rmgxrCpuCanvas.Upload(320,240,true,false,false);
 }
 // VI selects the other backbuffer: the latest upload is not the displayed image.
 o::gSharedPhase.Reset();b=a;b.m_startAddress=4040704;b.m_endAddress=4194303;
 gDP.colorImage.address=3887104;
 assert(o::CompleteCpuRasterDisplay(&b,4041344,237));
 assert(!o::CompleteCpuRasterDisplay(&a,4041344,237));
 std::cout<<"CPU raster menu PASS: captured640VI/320RSP/480line initialization; live buffer lifetime, partial update persistence, backbuffer scope, geometry/world/depth/producer/partial/wronglens/size negatives; no ROM rules\n";
}
