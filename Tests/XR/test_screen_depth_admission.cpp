#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRManualDraw.h"
#include "RMGXRInspectorRoutes.h"
#include "RMGXRScreenDepthGeometry.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace rmgxr::native_stereo_probe {
using namespace ::rmgxr;
inline screen_depth::Scene gScreenDepthScene;
inline std::uint64_t gDirectSerial=7;
bool Enabled(){return true;}bool DirectEnabled(){return true;}std::uint64_t SharedRomKey(){return 123;}
#define LOG(...) ((void)0)
#include "NativeScreenDepthGeometry.inl"
}
struct Combiner {bool texture=false;bool usesTile(unsigned tile)const{return texture&&tile==0;}}combiner;
struct Params {SPVertex*vertices;unsigned verticesCount=6;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403,rmgxrRoute=0;Combiner*combiner=&::combiner;};
int main(){using namespace rmgxr;using namespace native_stereo_probe;_putenv_s("RMG_XR_SHARED_2D","1");
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=3733504;gDP.depthImageAddress=1024;
 gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;gDP.scissor.ulx=gDP.scissor.uly=8;gDP.scissor.lrx=312;gDP.scissor.lry=232;
 const float ortho[]={.00624084473f,0,0,0,0,.00833129883f,0,0,0,0,-.00199890137f,0,0,0,-1.0019989f,1};
 const float flagP[]={-1.69218445f,.0321807861f,.355743408f,.355514526f,0,-2.4125061f,.0374908447f,.0374603271f,-.644180298f,-.0845489502f,-.934494019f,-.933914185f,4742.37744f,-533.610291f,1438.63843f,1457.73315f};
 std::copy(ortho,ortho+16,&gSP.matrix.projection[0][0]);camera::Matrix inverse;assert(camera::InverseCameraProjection(flagP,inverse,true));
 gScreenDepthScene={true,7,123,gDP.colorImage.address,gDP.depthImageAddress,{},inverse};
 SPVertex v[6]{};const float xy[][2]={{125,115},{135,115},{135,117},{125,115},{135,117},{125,117}};
 for(unsigned i=0;i<6;++i){v[i].x=xy[i][0];v[i].y=xy[i][1];v[i].z=.988586426f;v[i].w=1;v[i].modify=MODIFY_XY|MODIFY_RGBA;}Params p{v};
 gDP.otherMode._u64=0x882c3f00504b54ULL;assert(gDP.otherMode.depthCompare&&gDP.otherMode.depthSource==G_ZS_PRIM);
 const bool oldPixelOnly=(gDP.otherMode.depthSource==G_ZS_PIXEL);assert(!oldPixelOnly);assert(ScreenDepthGeometry(p,false));
 // Pixel-depth callers retain admission; primitive depth is no longer an
 // unconditional rejection when the captured quad already carries clip Z/W.
 gDP.otherMode.depthSource=G_ZS_PIXEL;assert(ScreenDepthGeometry(p,false));gDP.otherMode.depthSource=G_ZS_PRIM;
 gScreenDepthScene.frame=6;assert(!ScreenDepthGeometry(p,false));gScreenDepthScene.frame=7;gScreenDepthScene.color+=2;assert(!ScreenDepthGeometry(p,false));gScreenDepthScene.color-=2;
 gDP.otherMode.depthCompare=0;assert(!ScreenDepthGeometry(p,false));gDP.otherMode.depthCompare=1;
 v[0].modify|=MODIFY_Z;assert(!ScreenDepthGeometry(p,false));v[0].modify&=~MODIFY_Z;
 gDP.scissor.ulx=128;gDP.scissor.lrx=192;assert(!ScreenDepthGeometry(p,false));gDP.scissor.ulx=8;gDP.scissor.lrx=312;
 // Same submitted conventions for the captured narrow flag-stick quad.
 std::copy(flagP,flagP+16,&gSP.matrix.projection[0][0]);gDP.otherMode._u64=0x888cff00552234ULL;assert(gDP.otherMode.depthSource==G_ZS_PRIM);combiner.texture=true;gDPTile tile{};tile.textureMode=TEXTUREMODE_NORMAL;gSP.textureTile[0]=&tile;
 for(unsigned i=0;i<6;++i){const bool right=i==1||i==2||i==4;v[i].x=right?142.5f:141.5f;v[i].y=i==2||i==4||i==5?141:66;v[i].w=right?170.558395f:168.804443f;v[i].z=right?158.982407f:157.347504f;v[i].modify=MODIFY_XY;}
 bool originalW=false;assert(ScreenDepthGeometry(p,false,&originalW)&&originalW); for(auto&vertex:v)vertex.w=1,vertex.z=.95f;assert(ScreenDepthGeometry(p,false,&originalW)&&!originalW);for(unsigned i=0;i<6;++i){v[i].w=(i==1||i==2||i==4)?170.558395f:168.804443f;v[i].z=.9321289f*v[i].w;}assert(ScreenDepthGeometry(p,false));tile.textureMode=TEXTUREMODE_FRAMEBUFFER;assert(!ScreenDepthGeometry(p,false));tile.textureMode=TEXTUREMODE_NORMAL;
 auto saved=gScreenDepthScene.inverse;gScreenDepthScene.inverse[0]*=1.1f;assert(!ScreenDepthGeometry(p,false));gScreenDepthScene.inverse=saved;
 assert(!ScreenDepthGeometry(p,true));p.rmgxrRoute=2;assert(!ScreenDepthGeometry(p,false));
 std::cout<<"Screen depth production admission PASS: captured primitive-depth grid and flag modes, old pixel-only rejection reproduced; actual viewport/scissor/P; pixel caller, frame/target/depth/modifiedZ/feedback/local/lens/route/LLE guards\n";
}
