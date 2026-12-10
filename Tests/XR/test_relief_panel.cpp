#include "RMGXRNativeOverlayPolicy.h"
#include "Graphics/Context.h"
#include "fixtures/relief_panel.h"
#include "fixtures/relief_glyph.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=320;VI.height=220;gDP.colorImage.address=8106944;gDP.depthImageAddress=1552064;gDP.otherMode.depthSource=G_ZS_PIXEL;gDP.otherMode.cycleType=G_CYC_1CYCLE;
 gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=110;
 SPVertex v[9]{};graphics::Context::DrawTriangleParameters p{};p.vertices=v;p.verticesCount=9;unsigned frame=0,yes=0,no=0;
 for(const auto&r:relief_fixture::rows){
  if(frame!=r.frame){rmgxr::overlay::gSharedPhase.Reset();frame=r.frame;}
  std::copy_n(r.p,16,&gSP.matrix.projection[0][0]);std::copy_n(r.m,16,&gSP.matrix.modelView[0][0][0]);gSP.geometryMode=r.geometry;gSP.texture.on=r.texture;gDP.otherMode.depthCompare=r.compare;gDP.otherMode.depthUpdate=r.update;
  for(unsigned i=0;i<9;++i){v[i].x=r.clip[i][0];v[i].y=r.clip[i][1];v[i].z=r.clip[i][2];v[i].w=r.clip[i][3];v[i].a=1;}
  const bool result=rmgxr::overlay::ReliefPanelUI(p);
  if(result!=r.expected){std::cerr<<"Unexpected frame/draw "<<frame<<"/"<<r.draw<<" got "<<result<<" expected "<<r.expected<<'\n';return 1;}
  if(result){++yes;assert(!rmgxr::overlay::ReliefPanelUI(p,true));gSP.matrix.projection[0][3]=.01f;assert(!rmgxr::overlay::ReliefPanelUI(p));gSP.matrix.projection[0][3]=0;v[0].modify=MODIFY_XY;assert(!rmgxr::overlay::ReliefPanelUI(p));v[0].modify=0;gDP.otherMode.depthUpdate=0;assert(!rmgxr::overlay::ReliefPanelUI(p));gDP.otherMode.depthUpdate=1;}else ++no;
 }
 assert(yes>200&&no>50);rmgxr::overlay::gSharedPhase.Reset();assert(!rmgxr::overlay::gSharedPhase.reliefPanel.ready);
 unsigned glyphs=0,images=0;gSP.textureTile[0]=&gDP.tiles[0];gDP.tiles[0].textureMode=TEXTUREMODE_NORMAL;
 for(const auto&r:relief_glyph::rows){std::copy_n(r.p,16,&gSP.matrix.projection[0][0]);gDP.otherMode._u64=r.mode;gDP.tiles[0].format=r.format;
  auto&panel=rmgxr::overlay::gSharedPhase.reliefPanel;panel.Seed(gDP.colorImage.address,r.p,&gSP.matrix.modelView[0][0][0]);
  auto admit=[&](bool feedback=false){return rmgxr::overlay::ReliefPanelGlyphUI(r.rect[0],r.rect[1],r.rect[2],r.rect[3],feedback);};
  assert(admit()==r.expected);if(r.expected){++glyphs;assert(!admit(true));panel.Reset();assert(!admit());panel.Seed(gDP.colorImage.address,r.p,&gSP.matrix.modelView[0][0][0]);gDP.tiles[0].textureMode=TEXTUREMODE_FRAMEBUFFER;assert(!admit());gDP.tiles[0].textureMode=TEXTUREMODE_NORMAL;}else ++images;
 }
 assert(glyphs>100&&images>100);
 std::cout<<"Relief panel PASS: "<<yes<<" button/highlight batches and "<<no<<" coin/preview/world negatives, "<<glyphs<<" source glyphs and "<<images<<" background/copy negatives; frame/camera/depth/feedback guards\n";
}
