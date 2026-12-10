#include "RMGXRTriangleClassification.h"
#include "Graphics/Context.h"
#include "fixtures/inset_pixel_panel.h"
#include "fixtures/inset_marker.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){_putenv_s("RMG_XR_SHARED_2D","1");namespace o=rmgxr::overlay;
 VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=1048576;gDP.depthImageAddress=4040704;gSP.geometryMode=8709;gSP.texture.on=1;o::gSharedPhase.world=true;
 gSP.viewport.vscale[0]=145;gSP.viewport.vscale[1]=105;gSP.viewport.vtrans[0]=160;gSP.viewport.vtrans[1]=120;gDP.scissor.ulx=gDP.scissor.uly=16;gDP.scissor.lrx=304;gDP.scissor.lry=224;
 for(unsigned i=0;i<16;++i)(&gSP.matrix.modelView[0][0][0])[i]=i%5==0?1:0;
 unsigned count=0;for(const auto&r:inset_panel_fixture::rows){gDP.otherMode._u64=r.mode;std::copy_n(r.p,16,&gSP.matrix.projection[0][0]);std::copy_n(r.p,16,&gSP.matrix.combined[0][0]);
  SPVertex v[6]{};for(unsigned i=0;i<6;++i){v[i].x=r.clip[i][0];v[i].y=r.clip[i][1];v[i].z=r.clip[i][2];v[i].w=r.clip[i][3];v[i].a=1;}graphics::Context::DrawTriangleParameters p{};p.vertices=v;p.verticesCount=6;
  assert(o::InsetPixelPanelUI(p));auto c=o::ClassifyTriangles(p,false,[](const auto&){return false;});assert(c.hudDraw&&c.family==o::TriangleFamily::OrthoPanelUi);
  v[0].z=.1;assert(!o::InsetPixelPanelUI(p));v[0].z=0;v[0].modify=MODIFY_XY;assert(!o::InsetPixelPanelUI(p));v[0].modify=0;
  gDP.otherMode.depthCompare=1;assert(!o::InsetPixelPanelUI(p));gDP.otherMode.depthCompare=0;
  gSP.matrix.modelView[0][0][2]=.1;assert(!o::InsetPixelPanelUI(p));gSP.matrix.modelView[0][0][2]=0;
  assert(!o::InsetPixelPanelUI(p,true));++count;
 }
 std::cout<<"Inset source pixel HUD PASS: "<<count<<" exact menu borders/title/panels, classification and depth/modified/model/LLE guards\n";
 unsigned markerIndex=0;for(const auto&r:inset_marker_fixture::rows){gDP.otherMode._u64=r.mode;gSP.geometryMode=8708;std::copy_n(r.p,16,&gSP.matrix.projection[0][0]);std::copy_n(r.m,16,&gSP.matrix.modelView[0][0][0]);rmgxr::camera::Matrix pm,mm;std::copy_n(r.p,16,pm.begin());std::copy_n(r.m,16,mm.begin());std::copy_n(r.combined,16,&gSP.matrix.combined[0][0]);
  SPVertex v[6]{};for(unsigned i=0;i<r.count;++i){v[i].x=r.clip[i][0];v[i].y=r.clip[i][1];v[i].z=r.clip[i][2];v[i].w=r.clip[i][3];v[i].a=.619607866f;}graphics::Context::DrawTriangleParameters p{};p.vertices=v;p.verticesCount=r.count;
  if(!o::InsetPixelPanelUI(p))std::cerr<<"marker failed "<<markerIndex<<" camera="<<o::InsetPixelPanelCamera()<<"\n";assert(o::InsetPixelPanelUI(p));++markerIndex;auto c=o::ClassifyTriangles(p,false,[](const auto&){return false;});assert(c.hudDraw);v[0].w=.9;assert(!o::InsetPixelPanelUI(p));
 }
 std::cout<<"Inset map markers PASS: "<<std::size(inset_marker_fixture::rows)<<" exact triangular markers and in-plane translated/rotated reticles, flat W/depth guards\n";

}
