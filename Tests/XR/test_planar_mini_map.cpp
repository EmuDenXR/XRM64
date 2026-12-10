#include "RMGXRTriangleClassification.h"
#include "Graphics/Context.h"
#include "fixtures/planar_mini_map.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){_putenv_s("RMG_XR_SHARED_2D","1");namespace o=rmgxr::overlay;VI.width=gDP.colorImage.width=512;VI.height=240;gDP.colorImage.address=1;gDP.depthImageAddress=2;gSP.texture.on=1;gSP.geometryMode=0;
 gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=255.5;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=119.5;gDP.scissor.ulx=8;gDP.scissor.uly=119;gDP.scissor.lrx=255;gDP.scissor.lry=230;
 unsigned count=0;for(const auto&r:planar_map_fixture::rows){o::gSharedPhase.Reset();o::gSharedPhase.World();gDP.otherMode._u64=r.mode;std::copy_n(r.p,16,&gSP.matrix.projection[0][0]);std::copy_n(r.m,16,&gSP.matrix.modelView[0][0][0]);std::copy_n(r.combined,16,&gSP.matrix.combined[0][0]);
  SPVertex v[6]{};for(unsigned i=0;i<6;++i){v[i].x=r.clip[i][0];v[i].y=r.clip[i][1];v[i].z=r.clip[i][2];v[i].w=r.clip[i][3];v[i].a=r.alpha;}graphics::Context::DrawTriangleParameters p{};p.vertices=v;p.verticesCount=6;
  assert(!o::LocalAffineMapUI(p));assert(o::PlanarMiniMapUI(p));auto c=o::ClassifyTriangles(p,false,[](const auto&){return false;});assert(c.hudDraw&&c.family==o::TriangleFamily::HudTriangles);
  gDP.otherMode.depthCompare=1;assert(!o::PlanarMiniMapUI(p));gDP.otherMode.depthCompare=0;gDP.otherMode.depthUpdate=1;assert(!o::PlanarMiniMapUI(p));gDP.otherMode.depthUpdate=0;
  v[0].z=.01;assert(!o::PlanarMiniMapUI(p));v[0].z=0;v[0].w=2;assert(!o::PlanarMiniMapUI(p));v[0].w=1;v[0].modify=MODIFY_XY;assert(!o::PlanarMiniMapUI(p));v[0].modify=0;
  auto clip=gDP.scissor;gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=512;gDP.scissor.lry=240;assert(!o::PlanarMiniMapUI(p));gDP.scissor=clip;
  gSP.matrix.combined[3][0]+=.01;assert(!o::PlanarMiniMapUI(p));gSP.matrix.combined[3][0]-=.01;
  assert(!o::PlanarMiniMapUI(p,true));o::gSharedPhase.Reset();assert(!o::PlanarMiniMapUI(p));++count;
 }
 std::cout<<"Planar mini map PASS: "<<count<<" exact clipped map strips/rotating team icons, nonpixel rotated/sheared lens; old admission rejected, new HUD class; depth/3D/perspective/phase/fullscreen/edit/matrix/LLE guards\n";
}
