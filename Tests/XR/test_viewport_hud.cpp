#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
#include <vector>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403;};
namespace o=rmgxr::overlay;
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=320;VI.height=228;gDP.colorImage.address=2519168;gDP.depthImageAddress=4040704;gSP.geometryMode=516;gSP.texture.on=1;o::gSharedPhase.World();
 gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=152;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=115;
 gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=304;gDP.scissor.lry=230;
 const float projection[]={.00657653809f,0,0,0,0,-.00868225098f,0,0,0,0,-.000991821289f,0,-1,1,0,1};std::copy(projection,projection+16,&gSP.matrix.projection[0][0]);
 assert(!o::PixelUI()&&o::ViewportPixelUI());SPVertex v[6]{};Params p{v,6};unsigned checks=0;
 const float bounds[][5]={
{0.494140983f,0.333126396f,0.925658822f,0.902835488f,0.000991821289f},
{0.494140983f,0.333126396f,0.925658822f,0.902835488f,0.000991821289f},
{0.475598693f,0.308650315f,0.944201112f,0.927311599f,0.000991821289f},
{-0.736938477f,-0.588851929f,-0.421264648f,-0.528076172f,0.f},
{-0.8618927f,-0.640945435f,-0.743515015f,-0.484664917f,0.f},
{-0.8618927f,-0.814590454f,-0.743515015f,-0.658309937f,0.f},
};
 for(const auto&b:bounds){const unsigned corners[]={0,1,2,2,1,3};for(unsigned i=0;i<6;++i){unsigned c=corners[i];v[i].x=c&1?b[2]:b[0];v[i].y=c&2?b[3]:b[1];v[i].z=b[4];v[i].w=v[i].a=1;}gDP.otherMode._u64=0x82c3f00504240ULL;assert(o::ViewportPixelPanelUI(p)&&o::HudTriangles(p));++checks;}
 // Rotating map: reconstruct source square with exact recorded combined matrices.
 const float cameras[][6]={
{0.000835514162f,-0.00861150585f,-0.00652254978f,-0.00110303378f,0.709899902f,0.617980957f},
{0.000835514162f,-0.00861150585f,-0.00652254978f,-0.00110303378f,0.709899902f,0.617980957f},
{0.000907264417f,-0.00935154315f,-0.00708310492f,-0.00119775743f,0.709899902f,0.617980957f},
};
 for(const auto&m:cameras){const unsigned corners[]={0,1,2,2,1,3};for(unsigned i=0;i<6;++i){float x=(corners[i]&1)?24.f:-24.f,y=(corners[i]&2)?24.f:-24.f;v[i].x=m[0]*x+m[2]*y+m[4];v[i].y=m[1]*x+m[3]*y+m[5];v[i].z=.000991821289f;v[i].w=v[i].a=1;}
  assert(!o::OrthoPanelVertices(p)&&o::RotatedViewportPanel(p)&&o::ViewportPixelPanelUI(p)&&o::HudTriangles(p));++checks;
 }
 const auto saved=v[0];v[0].z+=.1f;assert(!o::ViewportPixelPanelUI(p));++checks;v[0]=saved;
 v[0].w=2;assert(!o::ViewportPixelPanelUI(p));++checks;v[0]=saved;
 v[0].x+=.01f;assert(!o::ViewportPixelPanelUI(p));++checks;v[0]=saved;
 v[0].modify=MODIFY_XY;assert(!o::ViewportPixelPanelUI(p));++checks;v[0]=saved;
 auto original=v[0];for(auto&point:v)point.x+=point.y*.2f;assert(!o::ViewportPixelPanelUI(p));++checks;
 for(unsigned i=0;i<6;++i){const unsigned c[]={0,1,2,2,1,3};v[i].x=c[i]&1?.5f:.2f;v[i].y=c[i]&2?.5f:.2f;v[i].z=0;v[i].w=v[i].a=1;v[i].modify=0;}
 gDP.otherMode._u64=0x2c3f00504a50ULL;
 for(auto b:std::vector<std::array<float,4>>{{21,150,39,168},{39,151,71,167},{44,155,52,163},{51,155,59,163},{58,155,66,163}}){assert(o::DepthViewportHudRect(b[0],b[1],b[2],b[3],true,false,false)&&o::HudRect(b[0],b[1],b[2],b[3],true,false,false));++checks;}
 assert(!o::HudRect(982,110,989.5,122,true,false,false));++checks;
 assert(!o::DepthViewportHudRect(21,150,39,168,true,false,true));++checks;
 gDP.otherMode.depthUpdate=1;assert(!o::DepthViewportHudRect(21,150,39,168,true,false,false));++checks;gDP.otherMode.depthUpdate=0;
 gDP.otherMode.depthSource=G_ZS_PRIM;assert(!o::DepthViewportHudRect(21,150,39,168,true,false,false));++checks;gDP.otherMode.depthSource=G_ZS_PIXEL;
 gDP.colorImage.address=gDP.depthImageAddress;assert(!o::HudRect(21,150,39,168,true,false,false));++checks;gDP.colorImage.address=2519168;
 gSP.viewport.vscale[0]=160;assert(!o::ViewportPixelUI());++checks;gSP.viewport.vscale[0]=152;
 gDP.scissor.lrx=300;assert(!o::ViewportPixelUI());++checks;gDP.scissor.lrx=304;
 gSP.matrix.projection[2][3]=-1;assert(!o::ViewportPixelUI());++checks;gSP.matrix.projection[2][3]=0;
 gSP.matrix.projection[0][0]*=1.2f;assert(!o::ViewportPixelUI());++checks;gSP.matrix.projection[0][0]=projection[0];
 o::gSharedPhase.Reset();assert(!o::DepthViewportHudRect(21,150,39,168,true,false,false)&&!o::ViewportPixelPanelUI(p));++checks;
 std::cout<<checks<<" viewport HUD checks PASS: captured map/frame/bar/health bounds, compare-only texrects, near-full source-pixel viewport; sky PixelUI unchanged, target/depth/feedback/lens/viewport/scissor/offscreen guards\n";
}
