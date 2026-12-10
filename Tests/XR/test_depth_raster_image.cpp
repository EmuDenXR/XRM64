#include "RMGXRTriangleClassification.h"
#include "Graphics/Context.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");namespace o=rmgxr::overlay;
 VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=1904640;gDP.depthImageAddress=2211840;
 gDP.otherMode._u64=0x8ac3f00552078ULL;gSP.geometryMode=2229253;gSP.texture.on=1;gDP.textureImage.format=G_IM_FMT_RGBA;
 gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=319;gDP.scissor.lry=239;
 gDPTile tile{};tile.textureMode=TEXTUREMODE_NORMAL;gSP.textureTile[0]=&tile;
 const float lens[]={2.79902649f,0,0,0,0,3.69075012f,-.155944824f,-.148330688f,0,-.553604126f,-1.03964233f,-.988922119f,0,0,1715.82983f,2022.37476f};std::copy_n(lens,16,&gSP.matrix.projection[0][0]);
 gSP.viewport.vscale[0]=152;gSP.viewport.vscale[1]=114;gSP.viewport.vscale[2]=.499023438f;
 gSP.viewport.vtrans[0]=160;gSP.viewport.vtrans[1]=120;gSP.viewport.vtrans[2]=.499023438f;
 SPVertex v[4]{};graphics::Context::DrawTriangleParameters p{};p.vertices=v;p.verticesCount=4;p.mode=graphics::DrawModeParam(5);p.rmgxrScreenSpace=true;p.rmgxrScreenBackdrop=false;
 unsigned accepted=0;float ys[]={8.5f,70.5f,132.5f,194.5f,230.5f,232.5f};
 for(unsigned state=0;state<3;++state){
 gDP.otherMode._u64=state==2?0x80acff055070d4ULL:state?0x80acff0f0a4034ULL:0x8ac3f00552078ULL;gSP.geometryMode=state?0:2229253;gDP.primDepth.z=.922393799f;
 for(unsigned col=0;col<6;++col)for(unsigned row=0;row<5;++row){
  for(unsigned i=0;i<4;++i){v[i].x=(i&1)?std::min(320.5f,(col+1)*60.f+.5f):col*60.f+.5f;v[i].y=ys[row+((i&2)?1:0)];v[i].z=.922393799f;v[i].w=1;v[i].modify=~0U;}
  o::gSharedPhase={};o::gSharedPhase.world=true;
  assert(o::DepthRasterImageBackdrop(p));
  const auto classified=o::ClassifyTriangles(p,false,[](const auto&){return false;});
  assert(classified.role==o::TriangleRole::Background&&classified.sourceImageBackground&&!classified.hudDraw);
  o::gSharedPhase={};const auto early=o::ClassifyTriangles(p,false,[](const auto&){return false;});
  assert(early.role==o::TriangleRole::Background&&early.sourceImageBackground&&!early.hudDraw);o::gSharedPhase.world=true;++accepted;
 }
 }
 assert(!o::ClassifyTriangles(p,true,[](const auto&){return false;}).sourceImageBackground);
 p.rmgxrScreenBackdrop=true;assert(o::DepthRasterImageBackdrop(p));p.rmgxrScreenBackdrop=false;
 p.rmgxrScreenSpace=false;assert(!o::DepthRasterImageBackdrop(p));p.rmgxrScreenSpace=true;
 v[0].modify=0;assert(!o::DepthRasterImageBackdrop(p));v[0].modify=~0U;
 v[0].w=2;assert(!o::DepthRasterImageBackdrop(p));v[0].w=1;
 for(auto&x:v)x.z=0;assert(!o::DepthRasterImageBackdrop(p));for(auto&x:v)x.z=.922393799f;
 v[0].z=.95f;assert(!o::DepthRasterImageBackdrop(p));v[0].z=.922393799f;
 v[0].x+=2;assert(!o::DepthRasterImageBackdrop(p));v[0].x-=2;
 for(unsigned mode:{TEXTUREMODE_FRAMEBUFFER,TEXTUREMODE_BGIMAGE}){tile.textureMode=mode;assert(!o::DepthRasterImageBackdrop(p));}tile.textureMode=TEXTUREMODE_NORMAL;
 gDP.otherMode.depthUpdate=0;assert(o::DepthRasterImageBackdrop(p));gDP.otherMode.depthUpdate=1;
 gDP.otherMode.depthCompare=0;assert(!o::DepthRasterImageBackdrop(p));gDP.otherMode.depthCompare=1;
 gDP.otherMode.depthSource=G_ZS_PRIM;gDP.primDepth.z=.8f;assert(!o::DepthRasterImageBackdrop(p));gDP.primDepth.z=.922393799f;assert(o::DepthRasterImageBackdrop(p));gDP.otherMode.depthSource=G_ZS_PIXEL;
 gDP.textureImage.format=G_IM_FMT_I;assert(!o::DepthRasterImageBackdrop(p));gDP.textureImage.format=G_IM_FMT_RGBA;
 gDP.colorImage.address=gDP.depthImageAddress;assert(!o::DepthRasterImageBackdrop(p));gDP.colorImage.address=1904640;
 gDP.scissor.lrx=200;assert(!o::DepthRasterImageBackdrop(p));
 std::cout<<"Far decoded image PASS: "<<accepted<<" captured tiles background after world; original stale lit camera irrelevant; native/near/nonrect/variableWZ/foreign/depth/copy/mask/LLE guards\n";
}
