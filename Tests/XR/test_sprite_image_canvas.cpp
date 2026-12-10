#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
struct Params{bool rmgxrScreenSpace=true,rmgxrScreenBackdrop=false;SPVertex*vertices;unsigned verticesCount=4;void*elements=nullptr;};
namespace o=rmgxr::overlay;
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=751664;gDP.depthImageAddress=1072;
 gDP.otherMode._u64=0x82c7f005041c8ULL;gSP.geometryMode=516;gSP.texture.on=1;gSP.textureTile[0]=&gDP.tiles[0];gDP.tiles[0].textureMode=TEXTUREMODE_BGIMAGE;
 gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;
 SPVertex v[4]{};for(unsigned i=0;i<4;++i){v[i].x=(i&1)?322.5f:2.5f;v[i].y=(i&2)?240:0;v[i].w=1;v[i].modify=MODIFY_ALL;v[i].a=0;}
 Params p{true,false,v};unsigned checks=0;assert(o::EarlySpriteImageCanvas(p)&&o::SharedImageBackground(p));++checks;
 const auto savedDP=gDP;const auto reset=[&]{gDP=savedDP;o::gSharedPhase.Reset();};
 o::gSharedPhase.World();assert(!o::SharedImageBackground(p));++checks;reset();
 p.rmgxrScreenSpace=false;assert(!o::SharedImageBackground(p));++checks;p.rmgxrScreenSpace=true;
 gDP.tiles[0].textureMode=TEXTUREMODE_NORMAL;assert(!o::SharedImageBackground(p));++checks;reset();
 gDP.colorImage.address=gDP.depthImageAddress;assert(!o::SharedImageBackground(p));++checks;reset();
 gDP.otherMode.depthCompare=1;assert(!o::SharedImageBackground(p));++checks;reset();gDP.otherMode.depthUpdate=1;assert(!o::SharedImageBackground(p));++checks;reset();
 gDP.colorImage.width=64;assert(!o::SharedImageBackground(p));++checks;reset();
 const auto original=v[0];v[0].w=2;assert(!o::SharedImageBackground(p));++checks;v[0]=original;
 v[0].modify=0;assert(!o::SharedImageBackground(p));++checks;v[0]=original;
 v[0].x+=1;assert(!o::SharedImageBackground(p));++checks;v[0]=original;
 v[0].z=.1f;assert(!o::SharedImageBackground(p));++checks;v[0]=original;
 v[0].y=NAN;assert(!o::SharedImageBackground(p));++checks;v[0]=original;
 for(auto&point:v)point.x+=25;assert(!o::SharedImageBackground(p));++checks;
 reset();for(unsigned i=0;i<4;++i){v[i]={};v[i].x=(i&1)?320:0;v[i].y=(i&2)?240:0;v[i].w=1;v[i].modify=MODIFY_ALL;}
 gDP.colorImage.address=1024;gDP.depthImageAddress=1048576;gDP.otherMode._u64=0x83c7f0f0a4001ULL;gDP.scissor.ulx=gDP.scissor.uly=8;gDP.scissor.lrx=312;gDP.scissor.lry=232;
 assert(o::EarlySpriteImageCanvas(p)&&o::SharedImageBackground(p));++checks;
 gDP.scissor.lrx=300;assert(!o::SharedImageBackground(p));++checks;gDP.scissor.lrx=312;
 gDP.scissor.ulx=gDP.scissor.uly=40;gDP.scissor.lrx=280;gDP.scissor.lry=200;assert(!o::SharedImageBackground(p));++checks;
 reset();gDP.colorImage.address=1024;gDP.depthImageAddress=1048576;gDP.otherMode._u64=0x83c7f0f0a4001ULL;gDP.scissor.ulx=gDP.scissor.uly=8;gDP.scissor.lrx=312;gDP.scissor.lry=232;
 for(unsigned i=0;i<4;++i){v[i].x=(i&1)?328.008118f:-5.f;v[i].y=(i&2)?243.051636f:-1.f;v[i].z=0;v[i].w=1;v[i].modify=MODIFY_ALL;}
 assert(o::EarlySpriteImageCanvas(p)&&o::SharedImageBackground(p));++checks;
 for(auto&point:v)point.x+=40;assert(!o::SharedImageBackground(p));++checks;
 for(auto&point:v)point.x-=40;
 for(auto&point:v)point.y*=2;assert(!o::SharedImageBackground(p));++checks;
 std::cout<<checks<<" Sprite2D image canvas checks PASS: captured320x240 offset2.5, BGIMAGE/explicit source pixels, alpha0 independent of stale camera, late/depth/target/sprite/edit/corner/coverage guards\n";
}
