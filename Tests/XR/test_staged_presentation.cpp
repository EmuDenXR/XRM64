#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403;};
int main(){
 namespace o=rmgxr::overlay;_putenv_s("RMG_XR_SHARED_2D","1");
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=2097152;gDP.depthImageAddress=2752512;
 gDP.scissor.ulx=8;gDP.scissor.uly=20;gDP.scissor.lrx=311;gDP.scissor.lry=219;
 assert(o::SharedBackdrop(288,20,384,25,true,false,false));
 assert(!o::SharedBackdrop(384,20,480,25,true,false,false));
 assert(!o::SharedBackdrop(288,20,384,25,true,false,true));
 assert(!o::SharedBackdrop(288,240,384,245,true,false,false));
 assert(!o::SharedBackdrop(-8,20,96,25,true,false,false));
 gSP.viewport.vscale[0]=160;gSP.viewport.vscale[1]=120;gSP.viewport.vtrans[0]=226;gSP.viewport.vtrans[1]=156;
 gDP.scissor.ulx=161;gDP.scissor.uly=96;gDP.scissor.lrx=290;gDP.scissor.lry=215;
 const float camera[]{-1.60611343f,-.00947368704f,-.0796576589f,-.0795593262f,0,2.14501977f,-.0554884188f,-.0554199219f,-.128386796f,.118699729f,.996515155f,.995285034f,3099.38599f,-174.640015f,-842.272644f,-821.245239f};
 auto*m=&gSP.matrix.projection[0][0];std::copy(camera,camera+16,m);
 SPVertex v[3]{};for(auto&a:v){a.w=220;a.a=1;}Params p{v,3};
 assert(!o::StagedPerspectiveUI(p));o::gSharedPhase.Backdrop();
 gDP.otherMode.depthCompare=gDP.otherMode.depthUpdate=1;assert(o::StagedPerspectiveUI(p));assert(o::HudTriangles(p));
 gDP.colorImage.address=gDP.depthImageAddress;assert(!o::StagedPerspectiveUI(p));gDP.colorImage.address=2097152;
 gSP.viewport.vtrans[0]=160;gSP.viewport.vtrans[1]=120;assert(!o::StagedPerspectiveUI(p));
 gSP.viewport.vtrans[0]=226;gSP.viewport.vtrans[1]=156;m[11]=m[3]=m[7]=0;assert(!o::StagedPerspectiveUI(p));
 // Captured canonical 3D thumbnails with translated full-size source viewport.
 std::fill(m,m+16,0);m[0]=m[5]=3.37088013f;m[10]=-1.00784302f;m[11]=-1;m[14]=-32.1254883f;
 gSP.geometryMode=139781;gSP.viewport.vtrans[0]=59;gSP.viewport.vtrans[1]=74;
 gDP.scissor.ulx=8;gDP.scissor.uly=20;gDP.scissor.lrx=311;gDP.scissor.lry=219;
 for(auto&a:v){a.x=-15;a.y=69;a.w=700;}assert(o::StagedPerspectiveUI(p));
 v[0].w=-1;assert(!o::StagedPerspectiveUI(p));v[0].w=700;
 v[0].modify=MODIFY_XY;assert(!o::StagedPerspectiveUI(p));v[0].modify=0;
 gSP.geometryMode=0;assert(!o::StagedPerspectiveUI(p));gSP.geometryMode=139781;
 m[0]=1.3f;assert(!o::StagedPerspectiveUI(p));m[0]=3.37088013f;
 v[0].x=700;assert(!o::StagedPerspectiveUI(p));
 // Captured map panel follows ordinary native world content, no 2D backdrop.
 o::gSharedPhase.Reset();o::gSharedPhase.World();
 std::fill(m,m+16,0);m[0]=m[5]=1.56851196f;m[10]=-1.01574707f;m[11]=-1;m[14]=-129.007874f;
 gSP.viewport.vtrans[0]=105;gSP.viewport.vtrans[1]=115;
 gDP.scissor.ulx=31;gDP.scissor.uly=63;gDP.scissor.lrx=180;gDP.scissor.lry=167;
 gSP.geometryMode=8709;for(auto&a:v){a.x=-491;a.y=172;a.z=1768;a.w=1868;}
 assert(o::StagedPerspectiveUI(p)&&o::HudTriangles(p));
 // Enlarging scissor to the main raster cannot reclassify ordinary world.
 gDP.scissor.ulx=8;gDP.scissor.uly=20;gDP.scissor.lrx=311;gDP.scissor.lry=219;
 assert(!o::StagedPerspectiveUI(p));
 std::cout<<"Staged presentation PASS: captured scene aperture and lit thumbnails on source HUD; world/local/orthographic/depth-target/modified/oversized negatives, clipped backdrop tiles\n";
}
