#include "RMGXRPrimitiveRasterAnchor.h"
#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRManualDraw.h"
#include "RMGXRPrimitiveClipDepth.h"
#include <cassert>
#include <iostream>
struct {bool LLE=false;}RSP;
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace rmgxr::native_stereo_probe {using namespace ::rmgxr;inline primitive_raster::Anchor gPrimitiveRasterAnchor;inline std::uint64_t gDirectSerial=21120;
#include "NativePrimitiveRaster.inl"
}
struct Combiner {bool usesTile(unsigned i)const{return i==0;}};
struct Params {bool rmgxrRasterWorld=true,rmgxrHud=false,rmgxrBackdrop=false,rmgxrCopyPass=false,texrect=true;SPVertex*vertices=nullptr;unsigned verticesCount=4;Combiner*combiner=nullptr;};
int main(){using namespace rmgxr;
 const float p[]={4.35447693f,1.81889343f,.599029541f,.598648071f,0,-7.05247498f,.371612549f,.371383667f,-3.67315674f,2.15628052f,.710144043f,.709701538f,-4770.4541f,-8681.65137f,-2390.19385f,-2368.70654f};
 const float m[]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1},origin[]={-.00390625f,-.0444335938f,60.8122559f,80.7521973f};
 float scale[]={160,120,.499023438f},translate[]={160,120,.499023438f};
 auto coeff=primitive_clip_depth::Recover(p,m,true);assert(coeff[2]);camera::Matrix identity{};identity[0]=identity[5]=identity[10]=identity[15]=1;
 primitive_raster::Anchor a;std::array<camera::Matrix,2>out,eyes{identity,identity};
 auto observe=[&]{a.Observe(21120,3733504,1024,p,origin,scale,translate,coeff,.501708984f,eyes);};observe();assert(a.valid);
 const std::array<float,4>rect{168,160,194,186};assert(a.Resolve(21120,3733504,1024,p,scale,translate,rect,.501342773f,out));
 float inferred=coeff[1]/(a.z-coeff[0]);assert(std::abs(inferred-80.7521973f)<.001f);assert(std::abs(inferred-81.6859131f)/81.6859131f<.02f); // Proxy is approximate, not the ball's own W.
 float previousZ=(.501342773f-translate[2])/scale[2];float oldW=coeff[1]/(previousZ-coeff[0]);assert(std::abs(oldW-inferred)>50);
 assert(!a.Resolve(21121,3733504,1024,p,scale,translate,rect,.501342773f,out));assert(!a.Resolve(21120,3733508,1024,p,scale,translate,rect,.501342773f,out));assert(!a.Resolve(21120,3733504,1028,p,scale,translate,rect,.501342773f,out));
 assert(!a.Resolve(21120,3733504,1024,p,scale,translate,{0,0,320,240},.501342773f,out));assert(!a.Resolve(21120,3733504,1024,p,scale,translate,{0,0,26,26},.501342773f,out));assert(!a.Resolve(21120,3733504,1024,p,scale,translate,rect,.7f,out));
 scale[0]=80;assert(!a.Resolve(21120,3733504,1024,p,scale,translate,rect,.501342773f,out));scale[0]=160;float changed[16];std::copy(p,p+16,changed);changed[0]+=1;assert(!a.Resolve(21120,3733504,1024,changed,scale,translate,rect,.501342773f,out));
 native_stereo_probe::gPrimitiveRasterAnchor=a;std::copy(p,p+16,&gSP.matrix.projection[0][0]);std::copy(scale,scale+3,gSP.viewport.vscale);std::copy(translate,translate+3,gSP.viewport.vtrans);gDP.colorImage.address=3733504;gDP.colorImage.width=VI.width=320;gDP.depthImageAddress=1024;gDP.otherMode._u64=0x3c0f0055307cULL;gDP.primDepth.z=.501342773f;
 SPVertex v[4]{};for(unsigned i=0;i<4;++i){v[i].x=i%2?194:168;v[i].y=i>1?186:160;v[i].z=.501342773f;v[i].w=1;}Combiner combiner;Params params;params.vertices=v;params.combiner=&combiner;gDPTile tile{};tile.textureMode=TEXTUREMODE_NORMAL;gSP.textureTile[0]=&tile;
 assert(native_stereo_probe::PrimitiveRasterDepth(params,out));params.rmgxrHud=true;assert(!native_stereo_probe::PrimitiveRasterDepth(params,out));params.rmgxrHud=false;params.rmgxrRasterWorld=false;assert(!native_stereo_probe::PrimitiveRasterDepth(params,out));params.rmgxrRasterWorld=true;tile.textureMode=TEXTUREMODE_FRAMEBUFFER;assert(!native_stereo_probe::PrimitiveRasterDepth(params,out));tile.textureMode=TEXTUREMODE_NORMAL;gDP.otherMode.depthUpdate=0;assert(!native_stereo_probe::PrimitiveRasterDepth(params,out));gDP.otherMode.depthUpdate=1;v[0].w=2;assert(!native_stereo_probe::PrimitiveRasterDepth(params,out));v[0].w=1;v[0].x=NAN;assert(!native_stereo_probe::PrimitiveRasterDepth(params,out));
 a={};assert(!a.Resolve(21120,3733504,1024,p,scale,translate,rect,.501342773f,out));
 std::cout<<"Primitive raster anchor PASS: captured frame21120 small ball rectangle; explicit approximate 80.752 focus versus 81.686 later model; old near-plane mismatch, same-frame/target/lens/viewport/proximity/depth/size/empty guards\n";
}
