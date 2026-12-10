#include "RMGXREncodedUnitBanks.h"
#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){namespace camera=rmgxr::camera;namespace units=rmgxr::encoded_units;
camera::Matrix road{-0.433664173f,0.396675617f,0.968423426f,0.964523315f,-1.91393769f,-0.089882955f,-0.219435364f,-0.218551636f,0.0f,2.71715665f,-0.148639381f,-0.148040771f,440.89212f,-1406.02527f,339.900146f,346.515167f};
camera::Matrix base{-0.433664173f,0.396675617f,0.968423426f,0.964523315f,-1.91393769f,-0.089882955f,-0.219435364f,-0.218551636f,0.0f,2.71715665f,-0.148639381f,-0.148040771f,0.0f,0.0f,99.0939865f,118.654678f};
camera::Matrix bike{-0.433664173f,0.396675617f,0.97042501f,0.964523315f,-1.91393769f,-0.089882955f,-0.219888911f,-0.218551636f,0.0f,2.71715665f,-0.148946598f,-0.148040771f,2.99450476e-05f,-4.192302e-05f,993.194885f,1186.54688f};

 assert(std::abs(units::Ratio(bike,base)-.1f)<1e-6f);assert(std::abs(units::WorldRatio(bike,base,road)-.04f)<1e-6f);assert(units::Ratio(road,base)==1);assert(units::Ratio(base,bike)==1);
 auto wrong=bike;wrong[12]+=1;assert(units::Ratio(wrong,base)==1);wrong=bike;wrong[0]*=1.1f;assert(units::Ratio(wrong,base)==1);
 wrong=bike;wrong[14]+=10;assert(units::Ratio(wrong,base)==1);wrong=bike;wrong[15]=0;assert(units::Ratio(wrong,base)==1);
 camera::Matrix inverse,reference;assert(camera::InverseCameraProjection(bike.data(),inverse,true));reference=inverse;
 units::History h;assert(!h.Normalize(1,1,road.data(),inverse));assert(!h.Normalize(1,1,base.data(),inverse));assert(h.Normalize(1,1,bike.data(),inverse));
 for(unsigned c=0;c<4;++c)for(unsigned row=0;row<4;++row)assert(std::abs(inverse[c*4+row]-reference[c*4+row]*(row<3?.04f:1))<1e-6f);
 assert(!h.Normalize(1,2,bike.data(),inverse));assert(!h.Normalize(2,1,bike.data(),inverse));h.Reset();assert(!h.Normalize(1,1,bike.data(),inverse));
 _putenv_s("RMG_XR_SHARED_2D","1");namespace o=rmgxr::overlay;
 VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=1;gDP.depthImageAddress=2;
 gDP.otherMode._u64=0xac3f00552235ULL;gDP.combine.mux=0x39fffffffffcf279ULL;gSP.geometryMode=2163205;
 gDP.textureImage.format=G_IM_FMT_CI;gDP.primColor.a=0;gDP.primDepth.z=.999969482f;
 gSP.viewport.vscale[2]=gSP.viewport.vtrans[2]=.499023438f;gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;
 gDPTile tile{};tile.textureMode=TEXTUREMODE_NORMAL;gSP.textureTile[0]=&tile;o::gSharedPhase.world=true;
 unsigned accepted=0;for(unsigned y=0;y<240;y+=32)for(unsigned x=0;x<320;x+=64){const float bottom=std::min(y+32U,240U);float uv[]{0,31,64,31,0,-1,64,-1};assert(o::FarPrimitiveImageTile(x,y,x+64,bottom,true,false,false,uv));++accepted;}
 float uv[]{0,31,64,31,0,-1,64,-1};gDP.primDepth.z=.5f;assert(!o::FarPrimitiveImageTile(0,0,64,32,true,false,false,uv));gDP.primDepth.z=.999969482f;
 gDP.combine.mux=0;assert(!o::FarPrimitiveImageTile(0,0,64,32,true,false,false,uv));gDP.combine.mux=0x39fffffffffcf279ULL;
 assert(!o::FarPrimitiveImageTile(0,0,64,32,true,false,true,uv));tile.textureMode=TEXTUREMODE_FRAMEBUFFER;assert(!o::FarPrimitiveImageTile(0,0,64,32,true,false,false,uv));
 std::cout<<"Encoded units/raster PASS: captured10x camera bank; independent translation/basis/near rejects, source-frame/target reset,40 far CI background tiles with texture-owned alpha, no near/FB/mask admission\n";
}
