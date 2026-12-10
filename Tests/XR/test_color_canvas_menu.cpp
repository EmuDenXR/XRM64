#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
struct Params{bool rmgxrScreenSpace=true,rmgxrScreenBackdrop=false;SPVertex*vertices;unsigned verticesCount=4;void*elements=nullptr;};
int main(){namespace o=rmgxr::overlay;_putenv_s("RMG_XR_SHARED_2D","1");
 VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=154624;gDP.depthImageAddress=1048576;gDP.colorImage.size=G_IM_SIZ_16b;
 gDP.otherMode._u64=0x82cbf00504240ULL;gDP.combine.mux=0x39fffffffffdf6fbULL;
 gDP.primColor.r=gDP.primColor.g=gDP.primColor.b=0;gDP.primColor.a=40.f/255;
 gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=241;
 assert(!o::ObserveCanvasClear(0,0,320,240,0xfffcfffc)); // old FILL proof remains false
 assert(o::gSharedPhase.screenColorCanvasScope&&!o::gSharedPhase.PureRaster());
 gDP.otherMode._u64=0x82c7f0f0a4001ULL;gSP.geometryMode=8389124;gSP.textureTile[0]=&gDP.tiles[0];gDP.tiles[0].textureMode=TEXTUREMODE_BGIMAGE;
 SPVertex v[4]{};Params p{true,false,v};for(unsigned i=0;i<4;++i){v[i].x=(i&1)?320:0;v[i].y=(i&2)?47:12;v[i].w=1;v[i].modify=MODIFY_ALL;}
 assert(o::ScreenBgImageUI(p));o::gSharedPhase.screenImageUiScope=o::DmaMenuScope();assert(o::gSharedPhase.PureRaster());
 o::gSharedPhase.screenImageUiScope+=8;assert(!o::gSharedPhase.PureRaster());o::gSharedPhase.screenImageUiScope=o::DmaMenuScope();
 o::gSharedPhase.geometry=true;assert(!o::gSharedPhase.PureRaster());o::gSharedPhase.geometry=false;o::gSharedPhase.World();assert(!o::gSharedPhase.PureRaster());
 o::gSharedPhase.Reset();assert(!o::gSharedPhase.PureRaster()&&!o::gSharedPhase.screenColorCanvasScope);
 gDP.otherMode._u64=0x82cbf00504240ULL;
 assert(!o::ObserveScreenColorCanvas(0,0,160,240));
 gDP.otherMode.depthCompare=1;assert(!o::ObserveScreenColorCanvas(0,0,320,240));gDP.otherMode.depthCompare=0;
 gDP.otherMode.depthUpdate=1;assert(!o::ObserveScreenColorCanvas(0,0,320,240));gDP.otherMode.depthUpdate=0;
 gDP.colorImage.address=gDP.depthImageAddress;assert(!o::ObserveScreenColorCanvas(0,0,320,240));gDP.colorImage.address=154624;
 gDP.colorImage.width=160;assert(!o::ObserveScreenColorCanvas(0,0,320,240));gDP.colorImage.width=320;
 gDP.combine.mux=0;assert(!o::ObserveScreenColorCanvas(0,0,320,240));gDP.combine.mux=0x39fffffffffdf6fbULL;
 gDP.primColor.a=NAN;assert(!o::ObserveScreenColorCanvas(0,0,320,240));gDP.primColor.a=40.f/255;
 gDP.scissor.lrx=312;assert(!o::ObserveScreenColorCanvas(0,0,320,240));gDP.scissor.lrx=320;
 o::gSharedPhase.screenImageUiScope=o::DmaMenuScope();assert(!o::ObserveScreenColorCanvas(0,0,320,240));o::gSharedPhase.Reset();
 o::gSharedPhase.explicitUi=true;assert(!o::gSharedPhase.PureRaster()); // arbitrary HUD-only never promotes
 std::cout<<"Color canvas menu PASS: captured RGBA+BGIMAGE menu; target/frame scope; world/geometry/partial/depth/producer/combiner/nonfinite/late negatives\n";
}
