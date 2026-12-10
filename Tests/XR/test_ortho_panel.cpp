#include <cassert>
#include <iostream>
#include "RMGXRNativeOverlayPolicy.h"
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements;unsigned elementsCount;unsigned elementsType=0x1403;};
int main(){
 _putenv_s("RMG_XR_LEGACY_2D","0");_putenv_s("RMG_XR_SHARED_2D","1");
 VI.width=352;VI.height=232;gDP.colorImage.width=352;gDP.colorImage.address=2069504;gDP.depthImageAddress=2238464;
 gSP.geometryMode=2097156;gDP.otherMode._u64=0x888c3f00504341ULL;gDP.combine.mux=0x3830fe61fffff9fcULL;
 auto*p=&gSP.matrix.projection[0][0];p[0]=.00016784668f;p[5]=.000259399414f;p[10]=-.222213745f;p[14]=-1.22221375f;p[15]=1;
 SPVertex v[4]{};u16 ix[]{0,1,2,2,1,3};Params panel{v,4,ix,6};
 for(unsigned row=0;row<7;++row){
  for(unsigned i=0;i<4;++i){v[i]={};v[i].x=(i&1)?.42817688f:-.98828125f;v[i].y=((i&2)?-.390136719f:-.522949219f)+row*.166015625f;v[i].z=-.11114502f;v[i].w=1;v[i].a=(i&1)?0:1;}
  o::gSharedPhase.Reset();assert(!o::OrthoPanelUI(panel));o::gSharedPhase.Backdrop();assert(!o::PixelUI()&&o::OrthoPanelUI(panel));
  assert(!o::OrthoPanelUI(panel,true,false)&&!o::OrthoPanelUI(panel,false,true));
  o::gSharedPhase.World();assert(!o::OrthoPanelUI(panel));o::gSharedPhase.Reset();o::gSharedPhase.Backdrop();
 }
 auto saved=v[3];v[3].w=2;assert(!o::OrthoPanelUI(panel));v[3]=saved;v[3].z+=.1f;assert(!o::OrthoPanelUI(panel));v[3]=saved;
 v[3].x-=.01f;assert(!o::OrthoPanelUI(panel));v[3]=saved;v[3].a=NAN;assert(!o::OrthoPanelUI(panel));v[3]=saved;
 v[3].modify=MODIFY_XY;assert(!o::OrthoPanelUI(panel));v[3]=saved;
 ix[5]=4;assert(!o::OrthoPanelUI(panel));ix[5]=3;
 for(unsigned flag:{G_ZBUFFER,G_LIGHTING,G_FOG}){gSP.geometryMode|=flag;assert(!o::OrthoPanelUI(panel));gSP.geometryMode&=~flag;}
 gDP.otherMode.depthCompare=1;assert(!o::OrthoPanelUI(panel));gDP.otherMode.depthCompare=0;
 gDP.otherMode.depthUpdate=1;assert(!o::OrthoPanelUI(panel));gDP.otherMode.depthUpdate=0;
 gDP.colorImage.width=64;assert(!o::OrthoPanelUI(panel));gDP.colorImage.width=352;
 p[11]=-1;assert(!o::OrthoPanelUI(panel));p[11]=0;p[4]=.1f;assert(!o::OrthoPanelUI(panel));p[4]=0;
 std::fill(p,p+16,0);assert(!o::OrthoPanelUI(panel));
 std::cout<<"Ortho panels PASS: seven captured strip bounds/state, arbitrary source units, transparent corner alpha; canvas/world/target/depth/LLE/S2DEX/shape/index/modify/projection guards\n";
}
