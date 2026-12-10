#include "RMGXRTriangleClassification.h"
#include "Graphics/Context.h"
#include "fixtures/planning_canvas.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){_putenv_s("RMG_XR_SHARED_2D","1");namespace o=rmgxr::overlay;VI.width=gDP.colorImage.width=640;VI.height=480;gDP.colorImage.address=1;gDP.depthImageAddress=2;
 unsigned maps=0,art=0;
 for(const auto&r:planning_fixture::rows){o::gSharedPhase.Reset();auto&e=o::gSharedPhase.retainedMenuUi;e.scope=o::DmaMenuScope();e.screen=true;e.draws=23;for(unsigned i=0;i<8;++i)e.cells.set(i);
  gDP.otherMode._u64=r.mode;gSP.geometryMode=r.geometry;std::copy_n(r.p,16,&gSP.matrix.projection[0][0]);std::copy_n(r.m,16,&gSP.matrix.modelView[0][0][0]);std::copy_n(r.combined,16,&gSP.matrix.combined[0][0]);gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=319.5;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=239.5;gDP.scissor.ulx=r.scissor[0];gDP.scissor.uly=r.scissor[1];gDP.scissor.lrx=r.scissor[2];gDP.scissor.lry=r.scissor[3];
  SPVertex v[6]{};for(unsigned i=0;i<6;++i){v[i].x=r.clip[i][0];v[i].y=r.clip[i][1];v[i].z=r.clip[i][2];v[i].w=r.clip[i][3];v[i].a=r.alpha;}graphics::Context::DrawTriangleParameters p{};p.vertices=v;p.verticesCount=6;
  auto admitted=[&](){return r.triangle?o::PlanarMiniMapUI(p):o::RasterMenuArtwork(r.rect[0],r.rect[1],r.rect[2],r.rect[3],r.fill);};
  if(!r.triangle&&r.rect[1]>=480){assert(!admitted());continue;}
  if(!admitted()){std::cerr<<"Rejected capture draw "<<r.draw<<'\n';return 1;}if(r.triangle){auto c=o::ClassifyTriangles(p,false,[](const auto&){return false;});assert(c.hudDraw);++maps;}else ++art;
  e.scope++;assert(!admitted());e.scope--;e.screen=false;assert(!admitted());e.screen=true;e.blocked=true;assert(!admitted());e.blocked=false;
  o::gSharedPhase.depthWorld=true;assert(!admitted());o::gSharedPhase.depthWorld=false;
  gDP.otherMode.depthCompare=1;assert(!admitted());gDP.otherMode.depthCompare=0;
  if(r.triangle){v[0].z=.01;assert(!admitted());v[0].z=0;}else {o::gSharedPhase.World();assert(!admitted());}
 }
 assert(maps==19);std::cout<<"Planning canvas PASS: "<<maps<<" captured map batches and "<<art<<" authored image/fill rows; scope, screen evidence, depth and flatness guards\n";
}
