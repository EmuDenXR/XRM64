#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403;};
namespace o=rmgxr::overlay;
int main(){_putenv_s("RMG_XR_SHARED_2D","1");SPVertex v[6]{};Params p{v,6};SPVertex first{};VI.width=gDP.colorImage.width=640;VI.height=480;gDP.colorImage.address=2426816;gDP.depthImageAddress=3041344;
gDP.otherMode._u64=0x82c7f00552078ULL;gSP.geometryMode=2229253;gSP.texture.on=1;gDP.combine.mux=0x38121824ff33ffffULL;
{const float a[]={0.00624084473f,0.f,0.f,0.f,0.f,0.00833129883f,0.f,0.f,0.f,0.f,-0.000991821289f,0.f,0.f,0.f,-0.505081177f,1.f};std::copy(a,a+16,&gSP.matrix.projection[0][0]);}
{const float a[]={0.194351196f,-0.00764465332f,-0.0465545654f,0.f,-0.000305175781f,0.197128296f,-0.0337219238f,0.f,0.0471801758f,0.0328369141f,0.191543579f,0.f,38.f,20.f,60.f,1.f};std::copy(a,a+16,&gSP.matrix.modelView[0][0][0]);}
v[0].x=0.127426505f;v[0].y=-0.18385911f;v[0].z=-0.570240259f;v[0].w=1.f;v[0].a=1.f;v[0].modify=0;
v[1].x=0.163329661f;v[1].y=-0.176127374f;v[1].z=-0.580273986f;v[1].w=1.f;v[1].a=1.f;v[1].modify=0;
v[2].x=0.143915385f;v[2].y=-0.168538928f;v[2].z=-0.580878973f;v[2].w=1.f;v[2].a=1.f;v[2].modify=0;
v[3].x=0.127426505f;v[3].y=-0.18385911f;v[3].z=-0.570240259f;v[3].w=1.f;v[3].a=1.f;v[3].modify=0;
v[4].x=0.146840781f;v[4].y=-0.191447496f;v[4].z=-0.569635272f;v[4].w=1.f;v[4].a=1.f;v[4].modify=0;
v[5].x=0.163329661f;v[5].y=-0.176127374f;v[5].z=-0.580273986f;v[5].w=1.f;v[5].a=1.f;v[5].modify=0;
gSP.viewport.vscale[0]=320.f;gSP.viewport.vscale[1]=240.f;gSP.viewport.vscale[2]=0.499023438f;gSP.viewport.vtrans[0]=320.f;gSP.viewport.vtrans[1]=240.f;gSP.viewport.vtrans[2]=0.499023438f;gDP.scissor.ulx=0.f;gDP.scissor.uly=0.f;gDP.scissor.lrx=640.f;gDP.scissor.lry=480.f;
assert(!o::HalfPixelCanvasModelUI(p));o::gSharedPhase.Backdrop();assert(o::HalfPixelCanvasModelUI(p)&&o::HudTriangles(p));
o::gSharedPhase.World();assert(!o::HalfPixelCanvasModelUI(p));o::gSharedPhase.Reset();
VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=154624;
gDP.otherMode._u64=0xa2c3f005041c8ULL;gSP.geometryMode=2098180;gSP.texture.on=1;gDP.combine.mux=0x38fffffffffe793cULL;
{const float a[]={0.98739624f,0.f,0.f,0.f,0.f,1.31652832f,0.f,0.f,0.f,0.f,-0.150054932f,-0.149993896f,0.f,0.f,50.7186279f,50.9979248f};std::copy(a,a+16,&gSP.matrix.projection[0][0]);}
{const float a[]={0.322814941f,0.f,0.f,0.f,0.f,0.322814941f,0.f,0.f,0.f,0.f,0.322814941f,0.f,0.f,0.f,0.f,1.f};std::copy(a,a+16,&gSP.matrix.modelView[0][0][0]);}
v[0].x=-23.9059696f;v[0].y=-23.3747253f;v[0].z=50.7186279f;v[0].w=50.9979248f;v[0].a=0.0392156877f;v[0].modify=0;
v[1].x=-50.9994049f;v[1].y=-45.8994598f;v[1].z=50.7186279f;v[1].w=50.9979248f;v[1].a=0.0392156877f;v[1].modify=0;
v[2].x=50.9994049f;v[2].y=-45.8994598f;v[2].z=50.7186279f;v[2].w=50.9979248f;v[2].a=0.0392156877f;v[2].modify=0;
v[3].x=-23.9059696f;v[3].y=-23.3747253f;v[3].z=50.7186279f;v[3].w=50.9979248f;v[3].a=0.0392156877f;v[3].modify=0;
v[4].x=50.9994049f;v[4].y=-45.8994598f;v[4].z=50.7186279f;v[4].w=50.9979248f;v[4].a=0.0392156877f;v[4].modify=0;
v[5].x=27.0934334f;v[5].y=-23.3747253f;v[5].z=50.7186279f;v[5].w=50.9979248f;v[5].a=0.0392156877f;v[5].modify=0;
gSP.viewport.vscale[0]=160.f;gSP.viewport.vscale[1]=120.f;gSP.viewport.vscale[2]=0.499023438f;gSP.viewport.vtrans[0]=160.f;gSP.viewport.vtrans[1]=120.f;gSP.viewport.vtrans[2]=0.499023438f;gDP.scissor.ulx=0.f;gDP.scissor.uly=24.f;gDP.scissor.lrx=319.f;gDP.scissor.lry=216.f;
o::gSharedPhase.World();assert(o::CameraShadeMask(p));first=v[0];v[0].z+=1;assert(!o::CameraShadeMask(p));v[0]=first;
gDP.otherMode.depthCompare=1;assert(!o::CameraShadeMask(p));gDP.otherMode.depthCompare=0;
gSP.matrix.modelView[0][3][0]=10;assert(!o::CameraShadeMask(p));gSP.matrix.modelView[0][3][0]=0;
gDP.otherMode._u64=0xa2c3f005041c8ULL;gSP.geometryMode=2098180;gSP.texture.on=1;gDP.combine.mux=0x38fffffffffe793cULL;
{const float a[]={0.98739624f,0.f,0.f,0.f,0.f,1.31652832f,0.f,0.f,0.f,0.f,-0.150054932f,-0.149993896f,0.f,0.f,50.7186279f,50.9979248f};std::copy(a,a+16,&gSP.matrix.projection[0][0]);}
{const float a[]={0.322814941f,0.f,0.f,0.f,0.f,0.322814941f,0.f,0.f,0.f,0.f,0.322814941f,0.f,0.f,0.f,0.f,1.f};std::copy(a,a+16,&gSP.matrix.modelView[0][0][0]);}
v[0].x=27.0934334f;v[0].y=-23.3747253f;v[0].z=50.7186279f;v[0].w=50.9979248f;v[0].a=0.0392156877f;v[0].modify=0;
v[1].x=50.9994049f;v[1].y=-45.8994598f;v[1].z=50.7186279f;v[1].w=50.9979248f;v[1].a=0.0392156877f;v[1].modify=0;
v[2].x=50.9994049f;v[2].y=45.8994598f;v[2].z=50.7186279f;v[2].w=50.9979248f;v[2].a=0.0392156877f;v[2].modify=0;
v[3].x=27.0934334f;v[3].y=-23.3747253f;v[3].z=50.7186279f;v[3].w=50.9979248f;v[3].a=0.0392156877f;v[3].modify=0;
v[4].x=50.9994049f;v[4].y=45.8994598f;v[4].z=50.7186279f;v[4].w=50.9979248f;v[4].a=0.0392156877f;v[4].modify=0;
v[5].x=27.0934334f;v[5].y=27.6246758f;v[5].z=50.7186279f;v[5].w=50.9979248f;v[5].a=0.0392156877f;v[5].modify=0;
gSP.viewport.vscale[0]=160.f;gSP.viewport.vscale[1]=120.f;gSP.viewport.vscale[2]=0.499023438f;gSP.viewport.vtrans[0]=160.f;gSP.viewport.vtrans[1]=120.f;gSP.viewport.vtrans[2]=0.499023438f;gDP.scissor.ulx=0.f;gDP.scissor.uly=24.f;gDP.scissor.lrx=319.f;gDP.scissor.lry=216.f;
o::gSharedPhase.World();assert(o::CameraShadeMask(p));first=v[0];v[0].z+=1;assert(!o::CameraShadeMask(p));v[0]=first;
gDP.otherMode.depthCompare=1;assert(!o::CameraShadeMask(p));gDP.otherMode.depthCompare=0;
gSP.matrix.modelView[0][3][0]=10;assert(!o::CameraShadeMask(p));gSP.matrix.modelView[0][3][0]=0;
gDP.otherMode._u64=0xa2c3f005041c8ULL;gSP.geometryMode=2098180;gSP.texture.on=1;gDP.combine.mux=0x38fffffffffe793cULL;
{const float a[]={0.98739624f,0.f,0.f,0.f,0.f,1.31652832f,0.f,0.f,0.f,0.f,-0.150054932f,-0.149993896f,0.f,0.f,50.7186279f,50.9979248f};std::copy(a,a+16,&gSP.matrix.projection[0][0]);}
{const float a[]={0.322814941f,0.f,0.f,0.f,0.f,0.322814941f,0.f,0.f,0.f,0.f,0.322814941f,0.f,0.f,0.f,0.f,1.f};std::copy(a,a+16,&gSP.matrix.modelView[0][0][0]);}
v[0].x=27.0934334f;v[0].y=27.6246758f;v[0].z=50.7186279f;v[0].w=50.9979248f;v[0].a=0.0392156877f;v[0].modify=0;
v[1].x=50.9994049f;v[1].y=45.8994598f;v[1].z=50.7186279f;v[1].w=50.9979248f;v[1].a=0.0392156877f;v[1].modify=0;
v[2].x=-50.9994049f;v[2].y=45.8994598f;v[2].z=50.7186279f;v[2].w=50.9979248f;v[2].a=0.0392156877f;v[2].modify=0;
v[3].x=27.0934334f;v[3].y=27.6246758f;v[3].z=50.7186279f;v[3].w=50.9979248f;v[3].a=0.0392156877f;v[3].modify=0;
v[4].x=-50.9994049f;v[4].y=45.8994598f;v[4].z=50.7186279f;v[4].w=50.9979248f;v[4].a=0.0392156877f;v[4].modify=0;
v[5].x=-23.9059696f;v[5].y=27.6246758f;v[5].z=50.7186279f;v[5].w=50.9979248f;v[5].a=0.0392156877f;v[5].modify=0;
gSP.viewport.vscale[0]=160.f;gSP.viewport.vscale[1]=120.f;gSP.viewport.vscale[2]=0.499023438f;gSP.viewport.vtrans[0]=160.f;gSP.viewport.vtrans[1]=120.f;gSP.viewport.vtrans[2]=0.499023438f;gDP.scissor.ulx=0.f;gDP.scissor.uly=24.f;gDP.scissor.lrx=319.f;gDP.scissor.lry=216.f;
o::gSharedPhase.World();assert(o::CameraShadeMask(p));first=v[0];v[0].z+=1;assert(!o::CameraShadeMask(p));v[0]=first;
gDP.otherMode.depthCompare=1;assert(!o::CameraShadeMask(p));gDP.otherMode.depthCompare=0;
gSP.matrix.modelView[0][3][0]=10;assert(!o::CameraShadeMask(p));gSP.matrix.modelView[0][3][0]=0;
gDP.otherMode._u64=0xa2c3f005041c8ULL;gSP.geometryMode=2098180;gSP.texture.on=1;gDP.combine.mux=0x38fffffffffe793cULL;
{const float a[]={0.98739624f,0.f,0.f,0.f,0.f,1.31652832f,0.f,0.f,0.f,0.f,-0.150054932f,-0.149993896f,0.f,0.f,50.7186279f,50.9979248f};std::copy(a,a+16,&gSP.matrix.projection[0][0]);}
{const float a[]={0.322814941f,0.f,0.f,0.f,0.f,0.322814941f,0.f,0.f,0.f,0.f,0.322814941f,0.f,0.f,0.f,0.f,1.f};std::copy(a,a+16,&gSP.matrix.modelView[0][0][0]);}
v[0].x=-23.9059696f;v[0].y=27.6246758f;v[0].z=50.7186279f;v[0].w=50.9979248f;v[0].a=0.0392156877f;v[0].modify=0;
v[1].x=-23.9059696f;v[1].y=-23.3747253f;v[1].z=50.7186279f;v[1].w=50.9979248f;v[1].a=0.0392156877f;v[1].modify=0;
v[2].x=27.0934334f;v[2].y=-23.3747253f;v[2].z=50.7186279f;v[2].w=50.9979248f;v[2].a=0.0392156877f;v[2].modify=0;
v[3].x=-23.9059696f;v[3].y=27.6246758f;v[3].z=50.7186279f;v[3].w=50.9979248f;v[3].a=0.0392156877f;v[3].modify=0;
v[4].x=27.0934334f;v[4].y=-23.3747253f;v[4].z=50.7186279f;v[4].w=50.9979248f;v[4].a=0.0392156877f;v[4].modify=0;
v[5].x=27.0934334f;v[5].y=27.6246758f;v[5].z=50.7186279f;v[5].w=50.9979248f;v[5].a=0.0392156877f;v[5].modify=0;
gSP.viewport.vscale[0]=160.f;gSP.viewport.vscale[1]=120.f;gSP.viewport.vscale[2]=0.499023438f;gSP.viewport.vtrans[0]=160.f;gSP.viewport.vtrans[1]=120.f;gSP.viewport.vtrans[2]=0.499023438f;gDP.scissor.ulx=0.f;gDP.scissor.uly=24.f;gDP.scissor.lrx=319.f;gDP.scissor.lry=216.f;
o::gSharedPhase.World();assert(o::CameraShadeMask(p));first=v[0];v[0].z+=1;assert(!o::CameraShadeMask(p));v[0]=first;
gDP.otherMode.depthCompare=1;assert(!o::CameraShadeMask(p));gDP.otherMode.depthCompare=0;
gSP.matrix.modelView[0][3][0]=10;assert(!o::CameraShadeMask(p));gSP.matrix.modelView[0][3][0]=0;
gDP.otherMode._u64=0x182cff0c184240ULL;gSP.geometryMode=0;gSP.texture.on=1;gDP.combine.mux=0x3a2197fffffffe38ULL;
{const float a[]={0.00624084473f,0.f,0.f,0.f,0.f,0.00833129883f,0.f,0.f,0.f,0.f,-0.000991821289f,0.f,0.f,0.f,-1.00099182f,1.f};std::copy(a,a+16,&gSP.matrix.projection[0][0]);}
{const float a[]={1.f,0.f,0.f,0.f,0.f,1.f,0.f,0.f,0.f,0.f,1.f,0.f,-147.800095f,11.1333618f,-100.f,1.f};std::copy(a,a+16,&gSP.matrix.modelView[0][0][0]);}
v[0].x=-1.04097342f;v[0].y=0.684277594f;v[0].z=-0.901809692f;v[0].w=1.f;v[0].a=1.f;v[0].modify=0;
v[1].x=-0.822543919f;v[1].y=0.392682135f;v[1].z=-0.901809692f;v[1].w=1.f;v[1].a=1.f;v[1].modify=0;
v[2].x=-0.822543919f;v[2].y=0.684277594f;v[2].z=-0.901809692f;v[2].w=1.f;v[2].a=1.f;v[2].modify=0;
v[3].x=-1.04097342f;v[3].y=0.684277594f;v[3].z=-0.901809692f;v[3].w=1.f;v[3].a=1.f;v[3].modify=0;
v[4].x=-1.04097342f;v[4].y=0.392682135f;v[4].z=-0.901809692f;v[4].w=1.f;v[4].a=1.f;v[4].modify=0;
v[5].x=-0.822543919f;v[5].y=0.392682135f;v[5].z=-0.901809692f;v[5].w=1.f;v[5].a=1.f;v[5].modify=0;
gSP.viewport.vscale[0]=160.f;gSP.viewport.vscale[1]=120.f;gSP.viewport.vscale[2]=0.499023438f;gSP.viewport.vtrans[0]=160.f;gSP.viewport.vtrans[1]=120.f;gSP.viewport.vtrans[2]=0.499023438f;gDP.scissor.ulx=0.f;gDP.scissor.uly=24.f;gDP.scissor.lrx=319.f;gDP.scissor.lry=215.f;
o::gSharedPhase.Reset();o::gSharedPhase.World();assert(!o::PixelImageSceneLayer(p));
o::gSharedPhase.pixelImageScope=o::DmaMenuScope();o::gSharedPhase.pixelImageDepth=v[0].z;std::copy(&gSP.matrix.projection[0][0],&gSP.matrix.projection[0][0]+16,o::gSharedPhase.pixelImageProjection.begin());
assert(o::PixelImageSceneLayer(p));v[0].z+=.01f;assert(!o::PixelImageSceneLayer(p));v[0].z-=.01f;
gDP.colorImage.address+=4096;assert(!o::PixelImageSceneLayer(p));gDP.colorImage.address-=4096;
o::gSharedPhase.Reset();o::gSharedPhase.World();assert(!o::PixelImageSceneLayer(p));
// Captured camera-plane intensity glow belongs with the same source image.
gDP.colorImage.address=154624;gDP.textureImage.format=G_IM_FMT_I;
o::gSharedPhase.pixelImageScope=o::DmaMenuScope();o::gSharedPhase.pixelImageDepth=-.901809692f;std::copy(&gSP.matrix.projection[0][0],&gSP.matrix.projection[0][0]+16,o::gSharedPhase.pixelImageProjection.begin());
v[0].x=-0.320156008f;v[0].y=-0.41545397f;v[0].z=-0.00321960449f;v[0].w=1.f;v[0].a=1;v[0].modify=0;
v[1].x=-0.263988405f;v[1].y=-0.515429556f;v[1].z=-0.00321960449f;v[1].w=1.f;v[1].a=1;v[1].modify=0;
v[2].x=-0.263988405f;v[2].y=-0.41545397f;v[2].z=-0.00321960449f;v[2].w=1.f;v[2].a=1;v[2].modify=0;
v[3].x=-0.320156008f;v[3].y=-0.41545397f;v[3].z=-0.00321960449f;v[3].w=1.f;v[3].a=1;v[3].modify=0;
v[4].x=-0.320156008f;v[4].y=-0.515429556f;v[4].z=-0.00321960449f;v[4].w=1.f;v[4].a=1;v[4].modify=0;
v[5].x=-0.263988405f;v[5].y=-0.515429556f;v[5].z=-0.00321960449f;v[5].w=1.f;v[5].a=1;v[5].modify=0;

assert(o::PixelImageSceneLayer(p));gDP.textureImage.format=G_IM_FMT_RGBA;assert(!o::PixelImageSceneLayer(p));
gDP.textureImage.format=G_IM_FMT_I;o::gSharedPhase.Reset();o::gSharedPhase.World();assert(!o::PixelImageSceneLayer(p));
std::cout<<"Source composition PASS: captured half-pixel lit logo, four camera-origin shade masks and proved same-plane image continuation; depth/model/phase/target/plane guards\n";
}
