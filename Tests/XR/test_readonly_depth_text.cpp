#include "RMGXRNativeOverlayPolicy.h"
#include "fixtures/readonly_depth_text.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){namespace o=rmgxr::overlay;_putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=2097152;gDP.depthImageAddress=1943552;gSP.geometryMode=517;gSP.texture.on=1;gDP.textureImage.format=G_IM_FMT_I;gDP.textureImage.size=G_IM_SIZ_16b;gDP.otherMode._u64=0x2c3f00504a50ULL;
 const float lens[]={1.81065369f,0,0,0,0,2.41419983f,0,0,0,0,1.00802612f,1,0,0,-200.803207f,0};std::copy_n(lens,16,&gSP.matrix.projection[0][0]);gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;gSP.viewport.vscale[2]=gSP.viewport.vtrans[2]=.499023438f;gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;o::gSharedPhase.World();
 for(const auto&r:readonlyGlyphRects){assert(!o::PixelUI());assert(o::HudRect(r[0],r[1],r[2],r[3],true,false,false));assert(!o::SharedBackdrop(r[0],r[1],r[2],r[3],true,false,false));}
 auto admit=[&]{return o::HudRect(58,57,74,70,true,false,false);};
 gDP.otherMode.depthUpdate=1;assert(!admit());gDP.otherMode.depthUpdate=0;
 gDP.textureImage.format=G_IM_FMT_RGBA;assert(!admit());gDP.textureImage.format=G_IM_FMT_IA;assert(admit());gDP.textureImage.format=G_IM_FMT_I;
 gDP.colorImage.width=64;assert(!admit());gDP.colorImage.width=320;gDP.colorImage.address=gDP.depthImageAddress;assert(!admit());gDP.colorImage.address=2097152;
 assert(!o::HudRect(58,57,74,70,true,false,true));assert(!o::HudRect(58,57,74,70,true,true,false));
 gSP.viewport.vtrans[2]=.7f;assert(!admit());gSP.viewport.vtrans[2]=.499023438f;
 gDP.scissor.lry=60;assert(!admit());gDP.scissor.lry=240;
 gDP.tiles[0].textureMode=TEXTUREMODE_FRAMEBUFFER;gSP.textureTile[0]=&gDP.tiles[0];assert(!admit());gSP.textureTile[0]=nullptr;
 o::gSharedPhase.Reset();assert(!admit());
 std::cout<<"Read-only depth text PASS: "<<std::size(readonlyGlyphRects)<<" captured I glyphs use HUD despite stale perspective; IA continuation, depth-write/color/world/target/scissor/feedback/near-depth negatives\n";
}
