#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
struct Params{bool rmgxrScreenSpace=true,rmgxrScreenBackdrop=false;SPVertex*vertices;unsigned verticesCount=4;void*elements=nullptr;};
int main(){namespace o=rmgxr::overlay;_putenv_s("RMG_XR_SHARED_2D","1");
 VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=1432768;gDP.depthImageAddress=2128064;gDP.colorImage.size=G_IM_SIZ_16b;
 gDP.otherMode._u64=0xac3000504245ULL;gDP.combine.mux=0x18fffffffffcf279ULL;gSP.geometryMode=0;
 gSP.textureTile[0]=&gDP.tiles[0];gSP.textureTile[1]=&gDP.tiles[1];
 gDP.tiles[0].textureMode=gDP.tiles[1].textureMode=TEXTUREMODE_NORMAL;
 gSP.matrix.projection[0][0]=2.06060791f;gSP.matrix.projection[1][1]=2.74746704f;gSP.matrix.projection[2][2]=-1.01612854f;gSP.matrix.projection[2][3]=-1;gSP.matrix.projection[3][2]=-253.694595f;gSP.matrix.projection[3][3]=-170.302704f;
 SPVertex v[4]{};Params p{true,false,v};unsigned checks=0;
 const float bounds[][4]={{32,77,287,84},{32,70,287,77},{32,63,287,70},{32,56,287,63},{32,49,287,56},{32,42,287,49},{32,37,287,42},{28.25f,139.25f,110.25f,179.5f},{28.25f,99,110.25f,139.25f},{28.25f,97.5f,110.25f,99},{104.25f,138.75f,154.75f,163.5f},{104.25f,114,154.75f,138.75f},{104.25f,113,154.75f,114},{164.25f,138.75f,214.75f,163.5f},{164.25f,114,214.75f,138.75f},{164.25f,113,214.75f,114},{224.25f,138.75f,274.75f,163.5f},{224.25f,114,274.75f,138.75f},{224.25f,113,274.75f,114}};
 for(const auto&b:bounds){for(unsigned i=0;i<4;++i){v[i].x=(i&1)?b[2]:b[0];v[i].y=(i&2)?b[3]:b[1];v[i].w=1;v[i].z=0;v[i].modify=MODIFY_ALL;}
 assert(o::ScreenObjectUI(p)&&o::ScreenQuadUI(p));++checks;}
 assert(gDP.otherMode.depthSource==G_ZS_PRIM&&!o::gSharedPhase.world);
 // An original full opaque FILL + decoded object UI can present the final
 // source menu. Geometry/world and HUD-only updates cannot flatten gameplay.
 gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;
 auto mode=gDP.otherMode._u64;gDP.otherMode.cycleType=G_CYC_FILL;gDP.rectColor.a=1;gDP.fillColor.color=0;
 assert(o::ObserveCanvasClear(0,0,320,240,0xfffcfffc));gDP.otherMode._u64=mode;
 o::gSharedPhase.explicitUi=o::ScreenQuadUI(p);assert(o::gSharedPhase.PureRaster());++checks;
 o::gSharedPhase.World();assert(!o::gSharedPhase.PureRaster()&&o::ScreenQuadUI(p));o::gSharedPhase.Reset();assert(!o::gSharedPhase.PureRaster());++checks;
 gDP.otherMode.depthCompare=1;assert(!o::ScreenObjectUI(p));gDP.otherMode.depthCompare=0;++checks;
 gDP.otherMode.depthUpdate=1;assert(!o::ScreenObjectUI(p));gDP.otherMode.depthUpdate=0;++checks;
 gSP.geometryMode=G_ZBUFFER;assert(!o::ScreenObjectUI(p));gSP.geometryMode=G_FOG;assert(!o::ScreenObjectUI(p));gSP.geometryMode=0;++checks;
 gDP.colorImage.address=gDP.depthImageAddress;assert(!o::ScreenObjectUI(p));gDP.colorImage.address=1432768;++checks;
 gDP.colorImage.width=64;assert(!o::ScreenObjectUI(p));gDP.colorImage.width=320;++checks;
 p.rmgxrScreenSpace=false;assert(!o::ScreenObjectUI(p));p.rmgxrScreenSpace=true;p.rmgxrScreenBackdrop=true;assert(!o::ScreenObjectUI(p));p.rmgxrScreenBackdrop=false;++checks;
 gDP.tiles[1].textureMode=TEXTUREMODE_FRAMEBUFFER;assert(!o::ScreenObjectUI(p));gDP.tiles[1].textureMode=TEXTUREMODE_NORMAL;++checks;
 for(auto&x:v)x.z=.4f;assert(!o::ScreenObjectUI(p));for(auto&x:v)x.z=0;++checks;
 v[0].w=2;assert(!o::ScreenObjectUI(p));v[0].w=1;v[0].modify=0;assert(!o::ScreenObjectUI(p));v[0].modify=MODIFY_ALL;++checks;
 v[0].x+=2;assert(!o::ScreenObjectUI(p));v[0].x=NAN;assert(!o::ScreenObjectUI(p));++checks;
 std::cout<<checks<<" screen object UI checks PASS:19captured rectangle envelopes incl unused primitive depth and stale lens; main target, exact topology, background/depth/feedback/world guards\n";
}
