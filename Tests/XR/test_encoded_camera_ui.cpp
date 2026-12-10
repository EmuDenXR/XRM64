#include "RMGXRNativeOverlayPolicy.h"
#include "fixtures/encoded_camera.h"
#include "fixtures/encoded_vector.h"
#include "Graphics/Context.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){namespace o=rmgxr::overlay;_putenv_s("RMG_XR_SHARED_2D","1");VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=587776;gDP.depthImageAddress=1048576;gDP.otherMode.cycleType=G_CYC_1CYCLE;gDP.otherMode.depthSource=G_ZS_PIXEL;
 rmgxr::encoded_raster::MenuEvidence evidence;for(unsigned i=0;i<80;++i)evidence.Observe(true,false);assert(!evidence.Complete(false));gDP.otherMode.cycleType=G_CYC_FILL;gDP.colorImage.size=G_IM_SIZ_16b;gDP.rectColor.a=1;gDP.fillColor.color=0x00010001;gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;assert(o::SourceColorClear(0,0,320,240,0xfffcfffc));evidence.Begin();gDP.otherMode.cycleType=G_CYC_1CYCLE;for(const auto&r:encoded_fixture::menu)evidence.Observe(rmgxr::encoded_raster::Camera(r.p,r.m),r.depth);assert(evidence.Complete(false));assert(!evidence.Complete(true));evidence.Observe(true,true);assert(!evidence.Complete(false));evidence.Reset();assert(!evidence.Complete(false));for(unsigned frame=0;frame<120;++frame){evidence.Reset();for(unsigned draw=0;draw<80;++draw)evidence.Observe(true,frame%2==0);assert(!evidence.Complete(false));}
 for(const auto&r:encoded_fixture::hud){std::copy_n(r.p,16,&gSP.matrix.projection[0][0]);std::copy_n(r.m,16,&gSP.matrix.modelView[0][0][0]);assert(o::EncodedRasterHud(r.r[0],r.r[1],r.r[2],r.r[3],false));assert(!o::EncodedRasterHud(r.r[0],r.r[1],r.r[2],r.r[3],true));gDP.otherMode.depthUpdate=1;assert(!o::EncodedRasterHud(r.r[0],r.r[1],r.r[2],r.r[3],false));gDP.otherMode.depthUpdate=0;}
 assert(!o::EncodedRasterHud(0,0,320,240,false));gSP.matrix.modelView[0][3][3]=1;assert(!o::EncodedRasterHud(28,20,84,75,false));
 SPVertex v[6]{};graphics::Context::DrawTriangleParameters p{};p.vertices=v;p.verticesCount=6;gSP.geometryMode=2098181;gSP.texture.on=0;
 for(const auto&r:vector_fixture::rows){
  std::copy_n(r.p,16,&gSP.matrix.projection[0][0]);std::copy_n(r.m,16,&gSP.matrix.modelView[0][0][0]);
  for(unsigned i=0;i<6;++i){v[i].x=r.clip[i][0];v[i].y=r.clip[i][1];v[i].z=r.clip[i][2];v[i].w=r.clip[i][3];v[i].a=1;}
  assert(o::EncodedVectorUI(p));assert(!o::EncodedVectorUI(p,true));
  gSP.texture.on=1;assert(!o::EncodedVectorUI(p));gSP.texture.on=0;
  gDP.otherMode.depthCompare=1;assert(!o::EncodedVectorUI(p));gDP.otherMode.depthCompare=0;
  gDP.otherMode.depthUpdate=1;assert(!o::EncodedVectorUI(p));gDP.otherMode.depthUpdate=0;
  v[0].modify=MODIFY_XY;assert(!o::EncodedVectorUI(p));v[0].modify=0;
  v[0].w*=2;assert(!o::EncodedVectorUI(p));v[0].w=r.clip[0][3];
  v[0].z-=v[0].w*.01f;assert(!o::EncodedVectorUI(p));v[0].z=r.clip[0][2];
  gSP.matrix.modelView[0][0][2]=.1f;assert(!o::EncodedVectorUI(p));gSP.matrix.modelView[0][0][2]=0;
  gSP.matrix.modelView[0][3][3]=1;assert(!o::EncodedVectorUI(p));gSP.matrix.modelView[0][3][3]=r.m[15];
  p.rmgxrRoute=2;assert(!o::EncodedVectorUI(p));p.rmgxrRoute=0;
  gSP.geometryMode|=G_FOG;assert(!o::EncodedVectorUI(p));gSP.geometryMode=2098181;
 }
 std::cout<<"Encoded camera UI PASS: menu/HUD guards and 16 captured rotating vector batches; rejects textures, world depth, tilt, ordinary cameras, modified/nonplanar vertices and copy passes\n";
}
