#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include "Graphics/OpenGLContext/RMGXRScreenGeometryMath.h"
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
struct Mesh {SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0;bool rmgxrScreenSpace=true,rmgxrScreenBackdrop=false;};
int main(){_putenv_s("RMG_XR_SHARED_2D","1");VI.width=320;VI.height=237;gDP.colorImage.width=320;gDP.colorImage.address=1;gDP.depthImageAddress=2;gSP.texture.on=1;gSP.geometryMode=516;gDP.otherMode._u64=0x8c2cff0f0a7009ULL;
const float projection[]{2.25062561f,0.f,0.f,0.f,0.f,-3.37593079f,0.f,0.f,0.f,0.f,1.22221375f,1.f,0.f,0.f,-2222.22217f,0.f};std::copy_n(projection,16,&gSP.matrix.projection[0][0]);
SPVertex v[6]{};
v[0].x=-42.7618866f;v[0].y=364.600525f;v[0].z=-1440.00537f;v[0].w=640.f;
v[1].x=-31.5087585f;v[1].y=364.600525f;v[1].z=-1440.00537f;v[1].w=640.f;
v[2].x=-42.7618866f;v[2].y=310.585632f;v[2].z=-1440.00537f;v[2].w=640.f;
v[3].x=-31.5087585f;v[3].y=364.600525f;v[3].z=-1440.00537f;v[3].w=640.f;
v[4].x=-31.5087585f;v[4].y=310.585632f;v[4].z=-1440.00537f;v[4].w=640.f;
v[5].x=-42.7618866f;v[5].y=310.585632f;v[5].z=-1440.00537f;v[5].w=640.f;
Mesh mesh{v,6};namespace o=rmgxr::overlay;assert(o::NearClippedPlaneUI(mesh));assert(o::HudTriangles(mesh));
auto saved=v[0];v[0].w*=1.1f;assert(!o::NearClippedPlaneUI(mesh));v[0]=saved;v[0].modify=1;assert(!o::NearClippedPlaneUI(mesh));v[0]=saved;
for(auto&x:v)x.z=0;assert(!o::NearClippedPlaneUI(mesh));for(auto&x:v)x.z=saved.z;
gDP.otherMode.depthCompare=1;assert(!o::NearClippedPlaneUI(mesh));gDP.otherMode.depthCompare=0;gSP.geometryMode|=G_LIGHTING;assert(!o::NearClippedPlaneUI(mesh));gSP.geometryMode=516;
gDP.colorImage.address=2;assert(!o::NearClippedPlaneUI(mesh));gDP.colorImage.address=1;

// Captured health fill is a convex trapezoid with a sloping left end.
SPVertex bar[6]{};
bar[0].x=13.5037537f;bar[0].y=357.848663f;bar[0].z=-1596.44873f;bar[0].w=512.f;
bar[1].x=407.36322f;bar[1].y=357.848663f;bar[1].z=-1596.44873f;bar[1].w=512.f;
bar[2].x=42.7618866f;bar[2].y=330.841217f;bar[2].z=-1596.44873f;bar[2].w=512.f;
bar[3].x=407.36322f;bar[3].y=357.848663f;bar[3].z=-1596.44873f;bar[3].w=512.f;
bar[4].x=407.36322f;bar[4].y=330.841217f;bar[4].z=-1596.44873f;bar[4].w=512.f;
bar[5].x=42.7618866f;bar[5].y=330.841217f;bar[5].z=-1596.44873f;bar[5].w=512.f;
Mesh sloped{bar,6};assert(o::NearClippedPlaneUI(sloped));assert(o::HudTriangles(sloped));
// Reject an overlapping/concave pair and a degenerate triangle.
auto corner=bar[4];bar[4].x=100.f;bar[4].y=350.f;assert(!o::NearClippedPlaneUI(sloped));bar[4]=corner;
bar[4]=bar[3];assert(!o::NearClippedPlaneUI(sloped));bar[4]=corner;
for(float edge:{14.f,30.f,70.f,150.f}){bar[0].x=edge;bar[2].x=bar[5].x=edge+29.f;assert(o::NearClippedPlaneUI(sloped));}
const float ki[]{2.5319519f,0,0,0,0,3.37593079f,0,0,0,0,-1.00019836f,-1,0,0,-4.00039673f,0};
rmgxr::camera::Matrix plane;assert(rmgxr::screen_geometry::ManualRasterPlane(ki,6,1,100,plane));assert(plane[14]==-600&&plane[15]==1);
auto larger=plane;assert(rmgxr::screen_geometry::ManualRasterPlane(ki,6,2,100,larger));assert(larger[0]==plane[0]*2&&larger[5]==plane[5]*2&&larger[14]==plane[14]);
assert(!rmgxr::screen_geometry::ManualRasterPlane(ki,-1,1,100,plane));assert(!rmgxr::screen_geometry::ManualRasterPlane(ki,6,0,100,plane));
float staged[16];std::copy_n(ki,16,staged);staged[10]=-1.00039673f;staged[14]=596.237244f;staged[15]=600;
assert(rmgxr::screen_geometry::RetainedRasterStage(staged,640,480,640,0,true,true));
assert(!rmgxr::screen_geometry::RetainedRasterStage(ki,640,480,640,0,true,true));
assert(!rmgxr::screen_geometry::RetainedRasterStage(staged,320,240,320,0,true,true));
assert(!rmgxr::screen_geometry::RetainedRasterStage(staged,640,480,640,123,true,true));
assert(!rmgxr::screen_geometry::RetainedRasterStage(staged,640,480,640,0,false,true));
assert(!rmgxr::screen_geometry::RetainedRasterStage(staged,640,480,640,0,true,false));
// Captured high-resolution character-preview camera and inset viewport.
VI.width=640;VI.height=474;gDP.colorImage.width=640;gDP.otherMode._u64=0x18ac1f0c192078ULL;gSP.geometryMode=2228741;
const float preview[]{8.65727234f,0,0,0,0,-7.64891052f,0,0,0,0,1.01004028f,1,0,-.0000305175781f,35.4522552f,55};std::copy_n(preview,16,&gSP.matrix.projection[0][0]);
gSP.viewport.vscale[0]=73;gSP.viewport.vscale[1]=106;gSP.viewport.vtrans[0]=505;gSP.viewport.vtrans[1]=174;
gDP.scissor.ulx=432;gDP.scissor.uly=68;gDP.scissor.lrx=578;gDP.scissor.lry=280;o::gSharedPhase.Reset();o::gSharedPhase.explicitUi=true;
SPVertex model[3]{};for(auto&v:model){v.w=54;v.z=34;v.a=1;}model[0].x=-12;model[0].y=-1;model[1].x=12;model[1].y=-1;model[2].x=0;model[2].y=37;Mesh inset{model,3};
assert(o::StagedPerspectiveUI(inset)&&o::HudTriangles(inset));
model[0].modify=1;assert(!o::StagedPerspectiveUI(inset));model[0].modify=0;
gSP.viewport.vscale[0]=320;assert(!o::StagedPerspectiveUI(inset));gSP.viewport.vscale[0]=73;
gDP.colorImage.width=320;assert(!o::StagedPerspectiveUI(inset));gDP.colorImage.width=640;
gDP.scissor.ulx=400;assert(!o::StagedPerspectiveUI(inset));gDP.scissor.ulx=432;
o::gSharedPhase.Reset();assert(!o::StagedPerspectiveUI(inset));
gDP.otherMode._u64=0xac1f0f0a7008ULL;gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=640;gDP.scissor.lry=480;
assert(!o::SharedBackdrop(25,12,614,19.5f,true,false,false));assert(o::gSharedPhase.explicitUi&&o::HudRect(25,12,614,19.5f,true,false,false));
o::gSharedPhase.Reset();o::gSharedPhase.retainedMenuUi.draws=132;for(unsigned i=0;i<168;++i)o::gSharedPhase.retainedMenuUi.cells.set(i);
const float globe[]{4.44444275f,0,0,0,0,5.71427917f,0,0,0,0,-1.08332825f,-1,0,0,-41.6666565f,0};std::copy_n(globe,16,&gSP.matrix.projection[0][0]);
gDP.otherMode._u64=0x182c1f0c192078ULL;gSP.viewport.vscale[0]=319.5f;gSP.viewport.vscale[1]=239.5f;gSP.viewport.vtrans[0]=319;gSP.viewport.vtrans[1]=241;gDP.scissor.ulx=gDP.scissor.uly=8;gDP.scissor.lrx=631;gDP.scissor.lry=471;
assert(o::StagedPerspectiveUI(inset)&&o::gSharedPhase.screenModelMenu&&o::gSharedPhase.PureRaster());
o::gSharedPhase.retainedMenuUi.cells.reset();assert(!o::StagedPerspectiveUI(inset));
o::gSharedPhase.world=true;assert(!o::gSharedPhase.PureRaster());o::gSharedPhase.Reset();assert(!o::gSharedPhase.screenModelMenu&&!o::gSharedPhase.PureRaster());
// Captured COPY samples another live framebuffer background, with a7px inset.
VI.width=gDP.colorImage.width=320;VI.height=237;gDP.colorImage.address=1;gDP.depthImageAddress=2;gSP.geometryMode=0;gDP.otherMode._u64=0x202cff00000001ULL;o::gSharedPhase.Reset();
gDP.scissor.ulx=0;gDP.scissor.uly=7;gDP.scissor.lrx=320;gDP.scissor.lry=239;
gDPTile copiedTile{};copiedTile.textureMode=TEXTUREMODE_FRAMEBUFFER_BG;copiedTile.frameBufferAddress=3;gSP.textureTile[0]=&copiedTile;
SPVertex image[4]{};for(unsigned i=0;i<4;++i){auto&v=image[i];v.x=i&1?320.f:0;v.y=i&2?239.f:7;v.w=1;v.modify=MODIFY_ALL;v.s=i&1?320.f:0;v.t=i&2?232.f:0;}
Mesh copied{image,4};assert(o::SampledCopyBackground(copied));
assert(!o::ScreenBgImageUI(copied)&&o::FullImageBackground(copied)&&!o::gSharedPhase.PureRaster());
o::gSharedPhase.nativeImageBackground=true;o::gSharedPhase.Reset();assert(!o::gSharedPhase.nativeImageBackground);
copiedTile.frameBufferAddress=1;assert(!o::SampledCopyBackground(copied));copiedTile.frameBufferAddress=3;
copiedTile.textureMode=TEXTUREMODE_FRAMEBUFFER;assert(!o::SampledCopyBackground(copied));copiedTile.textureMode=TEXTUREMODE_FRAMEBUFFER_BG;
image[3].s-=10;assert(!o::SampledCopyBackground(copied));image[3].s+=10;
image[0].w=2;assert(!o::SampledCopyBackground(copied));image[0].w=1;
gDP.otherMode.depthCompare=1;assert(!o::SampledCopyBackground(copied));gDP.otherMode.depthCompare=0;
gDP.colorImage.width=64;assert(!o::SampledCopyBackground(copied));gDP.colorImage.width=320;
o::gSharedPhase.world=true;assert(!o::SampledCopyBackground(copied));o::gSharedPhase.world=false;
std::cout<<"Near-clipped plane UI PASS: captured text plane admitted; world depth/nonplanar/modified/lit/auxiliary negatives\n";}
