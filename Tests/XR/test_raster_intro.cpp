#include "RMGXRNativeOverlayPolicy.h"
#include "fixtures/raster_intro_rows.h"
#include "fixtures/raster_intro_poster_rows.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){namespace o=rmgxr::overlay;_putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=4040704;gDP.colorImage.size=G_IM_SIZ_16b;gDP.depthImageAddress=1010368;gSP.geometryMode=1;gSP.texture.on=0;gDP.textureImage.format=G_IM_FMT_RGBA;
 const float stale[]={1.81065369f,0,0,0,0,.585499465f,.979879022f,.97013855f,0,2.34210825f,-.244958192f,-.242523193f,0,0,300.99942f,329.84845f};std::copy_n(stale,16,&gSP.matrix.projection[0][0]);for(unsigned i=0;i<16;++i)(&gSP.matrix.modelView[0][0][0])[i]=i%5==0?1:0;
 gDP.scissor.ulx=18;gDP.scissor.uly=14;gDP.scissor.lrx=302;gDP.scissor.lry=226;
 auto clear=[&]{o::gSharedPhase.Reset();gDP.otherMode.cycleType=G_CYC_FILL;gDP.fillColor.color=65537;gDP.rectColor.a=1;o::ObserveCanvasClear(18,14,302,226,0xfffcfffc);o::ObserveRasterIntroClear(18,14,302,226,0xfffcfffc);gDP.otherMode._u64=0x8c7f00504241ULL;};
 clear();for(const auto&r:rasterIntroRows){o::ObserveRasterIntroRow(r[0],r[1],r[2],r[3],true,false,false,r+4);assert(o::SharedBackdrop(r[0],r[1],r[2],r[3],true,false,false));o::gSharedPhase.Backdrop();}
 assert(o::gSharedPhase.PureRaster());
 auto rows=[&](unsigned count=34,bool feedback=false,bool scaled=false){for(unsigned i=0;i<count;++i){const auto&r=rasterIntroRows[i];float uv[8];std::copy_n(r+4,8,uv);if(scaled)uv[2]+=284;o::ObserveRasterIntroRow(r[0],r[1],r[2],r[3],true,false,feedback,uv);}};
 assert(o::gSharedPhase.PresentationMenu(false));o::gSharedPhase.World();assert(!o::gSharedPhase.PresentationMenu(true));
 clear();rows();o::gSharedPhase.geometry=true;assert(!o::gSharedPhase.PureRaster());
 clear();rows(10);assert(!o::gSharedPhase.PureRaster());
 o::gSharedPhase.Reset();gDP.otherMode._u64=0x8c7f00504241ULL;rows();assert(!o::gSharedPhase.PureRaster());
 clear();rows(34,true);assert(!o::gSharedPhase.PureRaster());clear();rows(34,false,true);assert(!o::gSharedPhase.PureRaster());
 gSP.matrix.combined[0][0]=1;clear();rows();assert(!o::gSharedPhase.PureRaster());gSP.matrix.combined[0][0]=0;
 gSP.matrix.modelView[0][3][0]=10;clear();rows();assert(!o::gSharedPhase.PureRaster());gSP.matrix.modelView[0][3][0]=0;
 gSP.texture.on=1;clear();rows();assert(!o::gSharedPhase.PureRaster());gSP.texture.on=0;
 clear();gDP.otherMode.depthCompare=1;rows();assert(!o::gSharedPhase.PureRaster());gDP.otherMode.depthCompare=0;
 clear();gDP.textureImage.format=G_IM_FMT_I;rows();assert(!o::gSharedPhase.PureRaster());gDP.textureImage.format=G_IM_FMT_RGBA;
 clear();gDP.colorImage.address+=153600;rows();assert(!o::gSharedPhase.PureRaster());gDP.colorImage.address-=153600;
 clear();gDP.scissor.uly=20;rows();assert(!o::gSharedPhase.PureRaster());gDP.scissor.uly=14;
 clear();rows();assert(o::gSharedPhase.PureRaster());o::gSharedPhase.Reset();assert(!o::gSharedPhase.PresentationMenu(false)&&o::gSharedPhase.PresentationMenu(true));
 clear();for(const auto&r:rasterIntroPosterRows)o::ObserveRasterIntroRow(r[0],r[1],r[2],r[3],true,false,false,r+4);assert(o::gSharedPhase.PureRaster());
 clear();for(const auto&r:rasterIntroPosterRows)o::ObserveRasterIntroRow(r[0]+8,r[1],r[2]+8,r[3],true,false,false,r+4);assert(!o::gSharedPhase.PureRaster());
 clear();for(const auto&r:rasterIntroPosterRows)o::ObserveRasterIntroRow(r[0],r[1]+8,r[2],r[3]+8,true,false,false,r+4);assert(!o::gSharedPhase.PureRaster());
 clear();for(unsigned i=0;i<std::size(rasterIntroPosterRows);++i)if(i!=10){const auto&r=rasterIntroPosterRows[i];o::ObserveRasterIntroRow(r[0],r[1],r[2],r[3],true,false,false,r+4);}assert(!o::gSharedPhase.PureRaster());
 clear();for(unsigned i=0;i<20;++i){const auto&r=rasterIntroPosterRows[0];o::ObserveRasterIntroRow(r[0],r[1],r[2],r[3],true,false,false,r+4);}assert(!o::gSharedPhase.PureRaster());
 std::cout<<"Raster intro PASS:34 captured reverse-UV/inset rows under stale baked projection establish pure image presentation\n";
}
