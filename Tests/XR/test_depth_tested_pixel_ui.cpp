#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements;unsigned elementsCount;unsigned elementsType=0x1403;};
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");
 VI.width=304;VI.height=228;gDP.colorImage.width=304;gDP.colorImage.address=0x300000;gDP.depthImageAddress=0x350000;
 gDP.otherMode._u64=0x982c3f0c184250ULL;gSP.geometryMode=2098181;gSP.texture.on=1;
 const float projection[16]={.00163269043f,0,0,0,0,.00218200684f,0,0,0,0,-.0199890137f,0,0,0,0,1};
 std::copy(projection,projection+16,&gSP.matrix.projection[0][0]);
 gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=152;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=114;
 SPVertex v[4]{};for(unsigned i=0;i<4;++i){v[i].x=(i&1)?-.457151324f:-.685727f;v[i].y=(i&2)?.801404715f:.495925099f;v[i].z=.199890137f;v[i].w=1;v[i].a=1;}
 u16 ix[]={0,1,2,2,1,3};Params p{v,4,ix,6};
 assert(o::PixelUI()&&!o::GenericUiTarget());o::gSharedPhase.Reset();assert(!o::HudTriangles(p));o::gSharedPhase.World();
 assert(o::DepthTestedPixelPanelUI(p)&&o::HudTriangles(p));
 // Different source raster sizes/quarter-pixel cameras use the same semantics.
 for(unsigned width:{304U,320U,640U})for(unsigned height:{228U,240U,480U}){
  VI.width=gDP.colorImage.width=width;VI.height=height;gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=width*.5f;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=height*.5f;
  gSP.matrix.projection[0][0]=2.f/(width*4);gSP.matrix.projection[1][1]=2.f/(height*4);assert(o::DepthTestedPixelPanelUI(p));
 }
 VI.width=gDP.colorImage.width=304;VI.height=228;gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=152;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=114;std::copy(projection,projection+16,&gSP.matrix.projection[0][0]);
 gDP.otherMode.depthUpdate=1;assert(!o::HudTriangles(p));gDP.otherMode.depthUpdate=0;
 gSP.matrix.projection[2][3]=-1;assert(!o::HudTriangles(p));gSP.matrix.projection[2][3]=0;
 gSP.matrix.projection[0][0]*=1.2f;assert(!o::HudTriangles(p));gSP.matrix.projection[0][0]=projection[0];
 v[0].w=2;assert(!o::HudTriangles(p));v[0].w=1;v[0].z+=.01f;assert(!o::HudTriangles(p));v[0].z=.199890137f;
 v[0].x+=.01f;assert(!o::HudTriangles(p));v[0].x=-.685727f;
 v[0].modify=MODIFY_XY;assert(!o::HudTriangles(p));v[0].modify=0;
 v[0].a=NAN;assert(!o::HudTriangles(p));v[0].a=1;
 ix[5]=4;assert(!o::HudTriangles(p));ix[5]=3;
 gSP.viewport.vscale[0]=32;assert(!o::HudTriangles(p));gSP.viewport.vscale[0]=152;
 gSP.viewport.vtrans[0]=NAN;assert(!o::HudTriangles(p));gSP.viewport.vtrans[0]=152;
 gSP.geometryMode|=G_FOG;assert(!o::HudTriangles(p));gSP.geometryMode&=~G_FOG;
 gDP.colorImage.width=64;assert(!o::HudTriangles(p));gDP.colorImage.width=304;
 gDP.colorImage.address=gDP.depthImageAddress;assert(!o::HudTriangles(p));gDP.colorImage.address=0x300000;
 gDP.tiles[0].textureMode=TEXTUREMODE_FRAMEBUFFER;gSP.textureTile[0]=&gDP.tiles[0];assert(!o::HudTriangles(p));
 std::cout<<"Depth-tested pixel panel PASS: captured positive-Y quarter-pixel logo camera/quad; raster variants; early/world/depth-write/perspective/nonrect/modified/index/target/viewport/feedback guards\n";
}
