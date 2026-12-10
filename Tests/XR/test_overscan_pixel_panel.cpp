#include "RMGXRTriangleClassification.h"
#include "Graphics/Context.h"
#include "fixtures/overscan_pixel_panel.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){_putenv_s("RMG_XR_SHARED_2D","1");namespace o=rmgxr::overlay;
 VI.width=gDP.colorImage.width=512;VI.height=240;gDP.colorImage.address=1;gDP.depthImageAddress=2;gSP.geometryMode=2097156;gSP.texture.on=1;gDP.otherMode._u64=0x88acbf00504240ULL;gDP.combine.mux=0x3830fe61fffff9fcULL;
 gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=256;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;gDP.scissor.lrx=512;gDP.scissor.lry=240;
 for(const auto&r:overscan_pixel_fixture::rows){o::gSharedPhase.Reset();std::copy_n(r.p,16,&gSP.matrix.projection[0][0]);std::copy_n(r.m,16,&gSP.matrix.modelView[0][0][0]);std::copy_n(r.combined,16,&gSP.matrix.combined[0][0]);gDP.textureImage.format=r.format;
  SPVertex v[6]{};for(unsigned i=0;i<6;++i){v[i].x=r.clip[i][0];v[i].y=r.clip[i][1];v[i].z=r.clip[i][2];v[i].w=r.clip[i][3];v[i].a=1;}graphics::Context::DrawTriangleParameters p{};p.vertices=v;p.verticesCount=6;
  assert(!o::OrthoPanelVertices(p,1.1f));assert(o::OverscanPixelPanelUI(p));auto c=o::ClassifyTriangles(p,false,[](const auto&){return false;});assert(c.hudDraw&&c.family==o::TriangleFamily::HudTriangles);
  o::gSharedPhase.World();assert(!o::OverscanPixelPanelUI(p));o::gSharedPhase.Reset();gDP.otherMode.depthCompare=1;assert(!o::OverscanPixelPanelUI(p));gDP.otherMode.depthCompare=0;gDP.otherMode.depthUpdate=1;assert(!o::OverscanPixelPanelUI(p));gDP.otherMode.depthUpdate=0;
  v[0].modify=MODIFY_XY;assert(!o::OverscanPixelPanelUI(p));v[0].modify=0;v[0].z+=.1f;assert(!o::OverscanPixelPanelUI(p));v[0].z-=.1f;
  gSP.viewport.vscale[0]=128;assert(!o::OverscanPixelPanelUI(p));gSP.viewport.vscale[0]=256;gSP.matrix.combined[3][0]+=.1f;assert(!o::OverscanPixelPanelUI(p));gSP.matrix.combined[3][0]-=.1f;
 }
 std::cout<<"Overscan pixel menu PASS:4 exact source tiles, original scale/negative Y model and nonzero Z; old clip rejection reproduced; world/depth/modified/nonflat/viewport/matrix guards\n";
}
