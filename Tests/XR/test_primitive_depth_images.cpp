#include "RMGXRNativeOverlayPolicy.h"
#include "fixtures/primitive_depth_images.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){namespace o=rmgxr::overlay;_putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=3887104;gDP.depthImageAddress=1024;gSP.geometryMode=2294789;gDP.otherMode._u64=0xac7f00504a55ULL;gDP.primColor.a=1;gSP.viewport.vscale[2]=gSP.viewport.vtrans[2]=.499023438f;gDP.scissor.ulx=gDP.scissor.uly=14;gDP.scissor.lrx=306;gDP.scissor.lry=230;
 auto far=[&](auto r){gDP.primDepth.z=r.z;gDP.textureImage.format=r.format;return o::FarPrimitiveImageTile(r.x0,r.y0,r.x1,r.y1,true,false,false,r.uv);};
 o::gSharedPhase.Reset();for(unsigned i=0;i<80;++i)assert(far(menuPrimitiveRects[0]));assert(!o::gSharedPhase.farRaster.Complete()&&!o::gSharedPhase.PureRaster());
 o::gSharedPhase.Reset();for(auto r:menuPrimitiveRects)assert(far(r));assert(o::gSharedPhase.farRaster.Complete()&&o::gSharedPhase.PureRaster());o::gSharedPhase.World();assert(!o::gSharedPhase.PureRaster());o::gSharedPhase.Reset();o::gSharedPhase.geometry=true;for(auto r:menuPrimitiveRects)assert(far(r));assert(!o::gSharedPhase.PureRaster());
 o::gSharedPhase.Reset();o::gSharedPhase.World();unsigned visible=0;for(auto r:earthPrimitiveRects){const bool overlap=r.x1>14&&r.x0<306&&r.y1>14&&r.y0<230;assert(far(r)==overlap);visible+=overlap;}assert(visible>80&&!o::gSharedPhase.PureRaster());
 // Fresh capture changes only the cinematic aperture, not the far-image family.
 gDP.scissor.uly=28;gDP.scissor.lry=212;unsigned cinematic=0;for(auto tile:cinematicPrimitiveRects){const bool overlap=tile.x1>14&&tile.x0<306&&tile.y1>28&&tile.y0<212;assert(far(tile)==overlap);cinematic+=overlap;}assert(cinematic>60);
 unsigned scaled=0;for(auto tile:scaledPrimitiveRects){const bool overlap=tile.x1>14&&tile.x0<306&&tile.y1>28&&tile.y0<212;assert(far(tile)==overlap);scaled+=overlap;}assert(scaled>=30);
 auto reversed=scaledPrimitiveRects[0];std::swap(reversed.uv[0],reversed.uv[2]);std::swap(reversed.uv[4],reversed.uv[6]);assert(far(reversed));reversed=scaledPrimitiveRects[0];for(float&v:reversed.uv)v=0;assert(!far(reversed));
 auto probe=menuPrimitiveRects[32];gDP.scissor.uly=31;assert(!far(probe));gDP.scissor.uly=28;gDP.scissor.lry=200;assert(!far(probe));gDP.scissor.uly=14;gDP.scissor.lry=230;
 auto r=menuPrimitiveRects[0];gDP.otherMode.depthUpdate=1;assert(!far(r));gDP.otherMode.depthUpdate=0;r.z=.5f;assert(!far(r));r=menuPrimitiveRects[0];r.uv[2]+=1;assert(!far(r));
 gDP.otherMode._u64=0x2c7f00504a55ULL;for(auto n:nearPrimitiveRects){gDP.primDepth.z=n.z;gDP.textureImage.format=n.format;assert(o::NearScaledPrimitiveHud(n.x0,n.y0,n.x1,n.y1,true,false,false,n.uv));assert(!far(n));}
 auto n=nearPrimitiveRects[0];gDP.textureImage.format=n.format;gDP.primDepth.z=.5f;assert(!o::NearScaledPrimitiveHud(n.x0,n.y0,n.x1,n.y1,true,false,false,n.uv));gDP.primDepth.z=n.z;n.uv[2]=32;assert(!o::NearScaledPrimitiveHud(n.x0,n.y0,n.x1,n.y1,true,false,false,n.uv));o::gSharedPhase.Reset();n=nearPrimitiveRects[0];assert(!o::NearScaledPrimitiveHud(n.x0,n.y0,n.x1,n.y1,true,false,false,n.uv));
 // Source1179: full-screen translucent IA modal backing after80 far menu tiles.
 o::gSharedPhase.Reset();for(auto tile:menuPrimitiveRects)assert(far(tile));
 gDP.otherMode._u64=0x2c7f00504a55ULL;gDP.primDepth.z=.0122070312f;gDP.textureImage.format=G_IM_FMT_IA;
 const float modalUv[8]={0,0,.9375f,0,0,.9765625f,.9375f,.9765625f};
 assert(o::NearScaledPrimitiveHud(0,0,320,200,true,false,false,modalUv));assert(o::gSharedPhase.PureRaster());
 o::gSharedPhase.geometry=true;assert(!o::NearScaledPrimitiveHud(0,0,320,200,true,false,false,modalUv));
 o::gSharedPhase.Reset();assert(!o::NearScaledPrimitiveHud(0,0,320,200,true,false,false,modalUv));
 // Source12418 draw801: full-scene black IA mask after world, before title.
 o::gSharedPhase.Reset();o::gSharedPhase.World();gDP.combine.mux=0x39119623ff2fffffULL;gDP.primColor.r=gDP.primColor.g=gDP.primColor.b=0;gDP.primColor.a=.501960814f;
 const float fadeUv[8]={0,0,.9375f,0,0,.9375f,.9375f,.9375f};
 assert(o::NearScaledPrimitiveVeil(0,0,320,240,true,false,false,fadeUv));
 assert(!o::NearScaledPrimitiveVeil(0,0,320,200,true,false,false,fadeUv));
 gDP.primColor.r=1;assert(!o::NearScaledPrimitiveVeil(0,0,320,240,true,false,false,fadeUv));gDP.primColor.r=0;
 gDP.combine.aRGB1=3;assert(!o::NearScaledPrimitiveVeil(0,0,320,240,true,false,false,fadeUv));gDP.combine.mux=0x39119623ff2fffffULL;
 gDP.otherMode.depthUpdate=1;assert(!o::NearScaledPrimitiveVeil(0,0,320,240,true,false,false,fadeUv));gDP.otherMode.depthUpdate=0;
 assert(!o::NearScaledPrimitiveVeil(0,0,320,240,true,false,true,fadeUv));o::gSharedPhase.Reset();assert(!o::NearScaledPrimitiveVeil(0,0,320,240,true,false,false,fadeUv));
 std::cout<<"Primitive image depth PASS:80menu tiles complete only without geometry/world;115earth tiles stay background behind world;5near IA HUD panels; mid-depth/write/UV/phase guards\n";
}
