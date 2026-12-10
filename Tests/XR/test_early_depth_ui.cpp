#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403;bool rmgxrScreenSpace=false,rmgxrScreenBackdrop=false;};
namespace o=rmgxr::overlay;
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=2404352;gDP.depthImageAddress=1943552;gSP.texture.on=1;
 gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160.5f;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120.5f;
 const float projection[]={.00624084473f,0,0,0,0,.00833129883f,0,0,0,0,-.000671386719f,0,-.0000610351562f,0,-.346786499f,1};std::copy(projection,projection+16,&gSP.matrix.projection[0][0]);
 const float panels[][7]={
{-0.780105591f,0.458221436f,-0.655288696f,0.791473389f,-0.346786499f,2163717.f,0},
{-0.655288696f,0.458221436f,-0.530471802f,0.791473389f,-0.346786499f,2163717.f,0},
{-0.291819662f,0.133300781f,0.335383505f,0.299926758f,-0.35484314f,2229253.f,0},
{-0.291819662f,-0.0333251953f,0.335383505f,0.133300781f,-0.35484314f,2229253.f,0},
{-0.291819662f,-0.199951172f,0.335383505f,-0.0333251953f,-0.35484314f,2229253.f,0},
{-0.291819662f,-0.35824585f,0.335383505f,-0.199951172f,-0.35484314f,2229253.f,0},
{-0.291819662f,0.249938965f,0.335383505f,0.349914551f,-0.36088562f,2229253.f,0},
{-0.291819662f,0.249938965f,0.335383505f,0.349914551f,-0.36088562f,2229253.f,0},
{-0.291819662f,0.249938965f,0.335383505f,0.349914551f,-0.359207153f,2229253.f,0},
{-0.291819662f,-0.403710008f,0.335383505f,-0.312781692f,-0.360521078f,2229253.f,0},
{-0.291819662f,-0.403710008f,0.335383505f,-0.312781692f,-0.360521078f,2229253.f,0},
{-0.291819662f,-0.403710008f,0.335383505f,-0.312781692f,-0.360521078f,2229253.f,0},
};
 SPVertex v[6]{};Params p{v,6};unsigned checks=0;
 for(const auto&panel:panels){
  gSP.geometryMode=unsigned(panel[5]);gDP.otherMode._u64=0x18ac3f0c193078ULL;
  const unsigned corners[]={0,1,2,2,1,3};for(unsigned i=0;i<6;++i){const auto c=corners[i];v[i].x=c&1?panel[2]:panel[0];v[i].y=c&2?panel[3]:panel[1];v[i].z=panel[4];v[i].w=v[i].a=1;}
  assert(o::EarlyDepthPixelPanelUI(p)&&o::HudTriangles(p));++checks;
 }
 const auto savedSP=gSP;const auto savedDP=gDP;const auto savedVI=VI;
 const auto reset=[&]{gSP=savedSP;gDP=savedDP;VI=savedVI;o::gSharedPhase.Reset();};
 o::gSharedPhase.World();assert(!o::EarlyDepthPixelPanelUI(p));++checks;reset();
 gDP.otherMode.depthUpdate=0;assert(!o::EarlyDepthPixelPanelUI(p));++checks;reset();
 gDP.otherMode.depthCompare=0;assert(!o::EarlyDepthPixelPanelUI(p));++checks;reset();
 gDP.otherMode.depthSource=G_ZS_PRIM;assert(!o::EarlyDepthPixelPanelUI(p));++checks;reset();
 gDP.colorImage.address=gDP.depthImageAddress;assert(!o::EarlyDepthPixelPanelUI(p));++checks;reset();
 gDP.colorImage.width=64;assert(!o::EarlyDepthPixelPanelUI(p));++checks;reset();
 gDP.otherMode.cycleType=G_CYC_COPY;assert(!o::EarlyDepthPixelPanelUI(p));++checks;reset();
 for(unsigned i:{0U,5U,11U,12U}){(&gSP.matrix.projection[0][0])[i]=.2f;assert(!o::EarlyDepthPixelPanelUI(p));++checks;reset();}
 gSP.viewport.vscale[0]=50;assert(!o::EarlyDepthPixelPanelUI(p));++checks;reset();
 gSP.viewport.vtrans[1]=NAN;assert(!o::EarlyDepthPixelPanelUI(p));++checks;reset();
 const auto original=v[0];v[0].w=2;assert(!o::EarlyDepthPixelPanelUI(p));++checks;v[0]=original;
 v[0].z+=.01f;assert(!o::EarlyDepthPixelPanelUI(p));++checks;v[0]=original;
 v[0].x+=.01f;assert(!o::EarlyDepthPixelPanelUI(p));++checks;v[0]=original;
 v[0].modify=MODIFY_XY;assert(!o::EarlyDepthPixelPanelUI(p));++checks;v[0]=original;
 gSP.textureTile[0]=&gDP.tiles[0];gDP.tiles[0].textureMode=TEXTUREMODE_FRAMEBUFFER;assert(!o::EarlyDepthPixelPanelUI(p));++checks;reset();
 u16 bad[]={0,1,999,3,4,5};p.elements=bad;p.elementsCount=6;assert(!o::EarlyDepthPixelPanelUI(p));++checks;
 std::cout<<checks<<" early depth UI checks PASS:12 captured paper/portrait bounds, depth-writing pixel ortho menu panels; world/perspective/viewport/target/index/feedback guards\n";
}
