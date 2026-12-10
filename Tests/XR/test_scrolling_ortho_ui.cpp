#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements;unsigned elementsCount;unsigned elementsType=0x1403;};
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");
 VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=3887104;gDP.depthImageAddress=1024;
 gSP.texture.on=1;gSP.geometryMode=2097669;gDP.otherMode._u64=0x8acff00553078ULL;
 const float projection[]{.00624084473f,0,0,0,0,.00833129883f,0,0,0,0,-.00221252441f,0,0,0,-.114883423f,.999893188f};std::copy_n(projection,16,&gSP.matrix.projection[0][0]);
 for(unsigned k=0;k<16;++k)(&gSP.matrix.modelView[0][0][0])[k]=k%5==0?1:0;
 gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;
 SPVertex v[4]{};u16 ix[]{0,1,2,2,1,3};Params p{v,4,ix,6};
 const float bounds[][5]={{.998535156f,-.133300781f,2.99560547f,-.0333251953f,-.23878479f},{.199707031f,.0999755859f,2.19677734f,.199951172f,-.221084595f},{-1.79736328f,.0999755859f,.199707031f,.199951172f,-.221084595f},{-.599121094f,.899780273f,1.39794922f,.999755859f,-.291885376f},{-2.59619141f,.899780273f,-.599121094f,.999755859f,-.291885376f},{-1.02094567f,.799804688f,-.721385121f,.999755859f,-.309585571f}};
 for(auto&b:bounds){for(unsigned j=0;j<4;++j){v[j].x=b[j&1?2:0];v[j].y=b[j&2?3:1];v[j].z=b[4];v[j].w=projection[15];v[j].a=1;}o::gSharedPhase.Reset();assert(!o::OrthoPanelVertices(p));assert(o::EarlyDepthPixelPanelUI(p)&&o::HudTriangles(p));o::gSharedPhase.World();assert(!o::EarlyDepthPixelPanelUI(p));}
 o::gSharedPhase.Reset();gSP.matrix.modelView[0][0][0]=2;assert(!o::EarlyDepthPixelPanelUI(p));gSP.matrix.modelView[0][0][0]=1;gSP.matrix.modelView[0][0][2]=.5f;assert(!o::EarlyDepthPixelPanelUI(p));gSP.matrix.modelView[0][0][2]=0;
 v[0].z+=.01f;assert(!o::EarlyDepthPixelPanelUI(p));v[0].z=v[1].z;v[0].modify=MODIFY_XY;assert(!o::EarlyDepthPixelPanelUI(p));v[0].modify=0;ix[5]=4;assert(!o::EarlyDepthPixelPanelUI(p));ix[5]=3;
 gDP.colorImage.width=64;assert(!o::EarlyDepthPixelPanelUI(p));gDP.colorImage.width=320;gDP.otherMode.depthUpdate=0;assert(!o::EarlyDepthPixelPanelUI(p));
 std::cout<<"Scrolling ortho UI PASS: six captured overscanning sky/field/cloud rows; original clipped raster retained; world, tilt, scale, nonplanar, modified, index, target and depth negatives\n";
}
