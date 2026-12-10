#include "RMGXR2DSemantics.h"
#include <cassert>
#include <iostream>
#include <vector>
#include <algorithm>
#include <limits>
#include "RMGXRNativeOverlayPolicy.h"
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace d=rmgxr::two_d;namespace o=rmgxr::overlay;
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403;bool rmgxrScreenSpace=false,rmgxrScreenBackdrop=false;};
void projection(float sx,float sy,float ox,float oy){auto*p=&gSP.matrix.projection[0][0];std::fill(p,p+16,0);p[0]=sx*2/320;p[5]=sy*2/240;p[10]=-.01f;p[12]=ox;p[13]=oy;p[15]=1;}
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");
 unsigned checks=0;
 // Captured interlaced 480x360 early FILL clears: depth target stays excluded,
 // main-color full opaque clear is an eye base independent of stale RSP P.
 VI.width=480;VI.height=360;gDP.colorImage.width=480;gDP.colorImage.address=6982656;gDP.depthImageAddress=7340032;
 gDP.colorImage.size=G_IM_SIZ_16b;gDP.fillColor.color=0x7bdf7bdfU;gDP.rectColor.a=1;
 gDP.otherMode.cycleType=G_CYC_FILL;gDP.scissor.lrx=479;gDP.scissor.lry=359;
 assert(o::SharedColorClear(0,0,480,360,0xFFFCFFFCU));++checks;
 gDP.colorImage.address=gDP.depthImageAddress;assert(!o::SharedColorClear(0,0,480,360,0xFFFCFFFCU));gDP.colorImage.address=6982656;++checks;
 gDP.fillColor.color=0xFFFCFFFCU;assert(!o::SharedColorClear(0,0,480,360,0xFFFCFFFCU));gDP.fillColor.color=0x7bdf7bdfU;++checks;
 o::gSharedPhase.World();assert(!o::SharedColorClear(0,0,480,360,0xFFFCFFFCU));o::gSharedPhase.Reset();++checks;
 for(unsigned cycle:{G_CYC_1CYCLE,G_CYC_2CYCLE,G_CYC_COPY}){gDP.otherMode.cycleType=cycle;assert(!o::SharedColorClear(0,0,480,360,0xFFFCFFFCU));++checks;}gDP.otherMode.cycleType=G_CYC_FILL;
 assert(!o::SharedColorClear(0,0,480,70,0xFFFCFFFCU)&&!o::SharedColorClear(2,0,480,360,0xFFFCFFFCU)&&!o::SharedColorClear(0,0,479,360,0xFFFCFFFCU));++checks;
 gDP.otherMode.depthUpdate=1;assert(!o::SharedColorClear(0,0,480,360,0xFFFCFFFCU));gDP.otherMode.depthUpdate=0;++checks;
 gDP.otherMode.depthCompare=1;assert(!o::SharedColorClear(0,0,480,360,0xFFFCFFFCU));gDP.otherMode.depthCompare=0;++checks;
 gDP.rectColor.a=.5;assert(!o::SharedColorClear(0,0,480,360,0xFFFCFFFCU));gDP.rectColor.a=1;++checks;
 gDP.fillColor.color=0x7bdf1234U;assert(!o::SharedColorClear(0,0,480,360,0xFFFCFFFCU));gDP.fillColor.color=0x7bdf7bdfU;++checks;
 gDP.colorImage.width=64;assert(!o::SharedColorClear(0,0,480,360,0xFFFCFFFCU));gDP.colorImage.width=480;++checks;
 gDP.scissor.ulx=10;assert(!o::SharedColorClear(0,0,480,360,0xFFFCFFFCU));gDP.scissor.ulx=0;++checks;
 assert(!o::SharedColorClear(0,0,NAN,360,0xFFFCFFFCU));++checks;
 gDP.colorImage.size=G_IM_SIZ_32b;assert(o::SharedColorClear(0,0,480,360,0xFFFCFFFCU));++checks;
 assert(!o::SharedColorClear(0,0,480,360,gDP.fillColor.color));++checks;
 // The captured letterbox is CPU metadata; original veil classifier is unchanged.
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=3887104;gDP.depthImageAddress=1024;gDP.colorImage.size=G_IM_SIZ_16b;gDP.fillColor.color=0xffffffff;gDP.rectColor.r=gDP.rectColor.g=gDP.rectColor.b=gDP.rectColor.a=1;gDP.scissor.ulx=0;gDP.scissor.uly=8;gDP.scissor.lrx=320;gDP.scissor.lry=232;
 assert(!o::SharedColorClear(0,8,320,232,0xfffcfffc));assert(o::QueueLetterboxedBase(0,8,320,232,0xfffcfffc));assert(rmgxr::frame_base::current.Color(3887104)[0]==1&&rmgxr::frame_base::current.Color(123)[3]==0);checks+=3;rmgxr::frame_base::current.Reset();
 gDP.colorImage.address=1024;assert(!o::QueueLetterboxedBase(0,8,320,232,0xfffcfffc));gDP.colorImage.address=3887104;
 assert(!o::QueueLetterboxedBase(0,9,320,232,0xfffcfffc));gDP.scissor.lry=230;assert(!o::QueueLetterboxedBase(0,8,320,230,0xfffcfffc));gDP.scissor.lry=232;
 o::gSharedPhase.World();assert(!o::QueueLetterboxedBase(0,8,320,232,0xfffcfffc));o::gSharedPhase.Reset();gDP.rectColor.r=NAN;assert(!o::QueueLetterboxedBase(0,8,320,232,0xfffcfffc));gDP.rectColor.r=1;
 assert(!rmgxr::frame_base::current.Matches(3887104));checks+=6;
 gDP={};gSP={};VI.width=VI.height=0;

 // Original early FILL pixel marks: captured starfield, not clear/UI/world.
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=4040704;gDP.depthImageAddress=2629632;gDP.otherMode._u64=0x382c200f0a4000ULL;gDP.scissor.ulx=8;gDP.scissor.uly=8;gDP.scissor.lrx=312;gDP.scissor.lry=232;
 assert(o::SharedPixelBackdrop(46,20,47,21));assert(o::SharedPixelBackdrop(160,120,162,122));assert(o::SharedPixelBackdrop(7,20,9,21));
 assert(!o::SharedPixelBackdrop(8,8,312,233));assert(!o::SharedPixelBackdrop(0,0,320,240));assert(!o::SharedPixelBackdrop(40,40,45,45));assert(!o::SharedPixelBackdrop(46,2,47,3));assert(!o::SharedPixelBackdrop(46,20,46,21));assert(!o::SharedPixelBackdrop(46,20,NAN,21));
 o::gSharedPhase.World();assert(!o::SharedPixelBackdrop(46,20,47,21));o::gSharedPhase.Reset();
 for(unsigned cycle:{G_CYC_1CYCLE,G_CYC_2CYCLE,G_CYC_COPY}){gDP.otherMode.cycleType=cycle;assert(!o::SharedPixelBackdrop(46,20,47,21));}gDP.otherMode.cycleType=G_CYC_FILL;
 gDP.otherMode.depthCompare=1;assert(!o::SharedPixelBackdrop(46,20,47,21));gDP.otherMode.depthCompare=0;gDP.otherMode.depthUpdate=1;assert(!o::SharedPixelBackdrop(46,20,47,21));gDP.otherMode.depthUpdate=0;
 gDP.otherMode.depthSource=G_ZS_PRIM;assert(!o::SharedPixelBackdrop(46,20,47,21));gDP.otherMode.depthSource=G_ZS_PIXEL;gDP.colorImage.address=gDP.depthImageAddress;assert(!o::SharedPixelBackdrop(46,20,47,21));gDP.colorImage.address=4040704;gDP.colorImage.width=64;assert(!o::SharedPixelBackdrop(46,20,47,21));gDP.colorImage.width=320;
 gDP={};gSP={};VI.width=VI.height=0;checks+=18;
 for(unsigned route=0;route<3;++route)for(unsigned flags=0;flags<64;++flags){
  d::Evidence e{route,bool(flags&1),bool(flags&2),bool(flags&4),bool(flags&8),bool(flags&16),bool(flags&32)};
  auto role=d::Resolve(e);if(route==2)assert(role==d::Role::AlreadyDrawn);else if(e.copy)assert(role==d::Role::Resolve);
  else if(!e.stereo&&e.background)assert(role==d::Role::Background);else if(e.veil)assert(role==d::Role::Veil);else if(e.ui)assert(role==d::Role::Ui);else if(e.stereo||e.rasterWorld)assert(role==d::Role::World);else assert(role==d::Role::Unknown);
  assert(d::NaturalAlpha(role)==(role==d::Role::Ui));++checks;
 }
 std::vector<u8>header(64);HEADER=header.data();HEADER[0x3e^3]='P';VI.width=320;VI.height=236;gDP.colorImage.width=320;gDP.colorImage.address=0x300000;gDP.depthImageAddress=0x350000;gDP.otherMode.cycleType=G_CYC_1CYCLE;
 for(float sx:{-1.f,1.f})for(float sy:{-1.f,1.f})for(float ox:{-1.f,0.f,1.f})for(float oy:{-1.f,0.f,1.f}){projection(sx,sy,ox,oy);assert(o::PixelUI());++checks;}
 projection(1,-1,-1,1);assert(o::HudRect(8,20,312,80,true,false,false));assert(o::HudRect(8,233,312,240,true,false,false));assert(!o::HudRect(0,0,320,240,true,false,false));assert(!o::HudRect(0,0,200,200,true,false,false));assert(!o::HudRect(8,20,312,80,true,true,false));assert(!o::HudRect(8,20,312,80,true,false,true));assert(!o::HudRect(8,20,312,80,false,false,false));checks+=7;
 for(unsigned cycle:{G_CYC_COPY,G_CYC_FILL}){gDP.otherMode.cycleType=cycle;assert(o::HudRect(8,20,312,80,true,false,false)==(cycle==G_CYC_COPY));++checks;}gDP.otherMode.cycleType=G_CYC_1CYCLE;
 gDP.otherMode.depthCompare=1;assert(!o::HudRect(8,20,312,80,true,false,false));gDP.otherMode.depthCompare=0;gDP.otherMode.depthUpdate=1;assert(!o::HudRect(8,20,312,80,true,false,false));gDP.otherMode.depthUpdate=0;gDP.colorImage.address=gDP.depthImageAddress;assert(!o::HudRect(8,20,312,80,true,false,false));gDP.colorImage.address=0x300000;gDP.colorImage.width=640;assert(!o::HudRect(8,20,312,80,true,false,false));gDP.colorImage.width=320;checks+=4;
 std::vector<SPVertex>v(384);for(unsigned i=0;i<v.size();++i){v[i].x=(i%2)? .98f:-.98f;v[i].y=(i%3)? .98f:-.98f;v[i].w=1;}
 Params p{v.data(),unsigned(v.size())};assert(o::HudTriangles(p));++checks;
 gSP.geometryMode=G_ZBUFFER;assert(o::HudTriangles(p));gSP.geometryMode=0;gDP.otherMode.depthCompare=1;assert(!o::HudTriangles(p));gDP.otherMode.depthCompare=0;v[3].modify=MODIFY_XY;assert(!o::HudTriangles(p));v[3].modify=0;v[3].x=std::numeric_limits<float>::infinity();assert(!o::HudTriangles(p));v[3].x=.5f;checks+=4;
 uint16_t bad[]={0,1,999};p.elements=bad;p.elementsCount=3;assert(!o::HudTriangles(p));p.elements=nullptr;p.verticesCount=4097;assert(!o::HudTriangles(p));p.verticesCount=v.size();checks+=2;
 auto*m=&gSP.matrix.projection[0][0];m[11]=-1;m[15]=0;assert(!o::PixelUI()&&!o::HudTriangles(p));projection(1,-1,-1,1);m[1]=.1f;assert(!o::PixelUI());projection(1,-1,-1,1);m[9]=.1f;assert(!o::PixelUI());projection(1,-1,-1,1);m[12]=.4f;assert(!o::PixelUI());projection(1,-1,-1,1);m[10]=std::numeric_limits<float>::quiet_NaN();assert(!o::PixelUI());checks+=5;
 // Exact fixed-point projection from the paused retail DK64 EU Dolby screen.
 VI.width=640;VI.height=480;gDP.colorImage.width=640;gSP.geometryMode=0x200004;
 std::fill(m,m+16,0);m[0]=.000778198f;m[5]=-.0010376f;m[10]=-.0000457764f;m[12]=-1;m[13]=1;m[15]=1;
 assert(o::PixelUI());assert(o::HudRect(200,140,440,220,true,false,false));assert(o::HudTriangles(p));checks+=3;
 m[5]*=4;assert(!o::PixelUI());m[5]/=4;gDP.otherMode.depthCompare=1;assert(!o::HudTriangles(p));gDP.otherMode.depthCompare=0;checks+=2;
 // Shared solids are admitted only on the same guarded pixel UI target.
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gSP.geometryMode=0;projection(1,-1,-1,1);
 assert(o::HudFillRect(30,50,290,140));assert(!o::HudFillRect(0,0,320,240));assert(!o::HudFillRect(0,0,0,30));assert(!o::HudFillRect(-5,5,200,100));checks+=4;
 for(unsigned cycle:{G_CYC_1CYCLE,G_CYC_2CYCLE}){gDP.otherMode.cycleType=cycle;assert(o::HudFillRect(30,50,290,140));++checks;}
 for(unsigned cycle:{G_CYC_COPY,G_CYC_FILL}){gDP.otherMode.cycleType=cycle;assert(!o::HudFillRect(30,50,290,140));assert(o::SharedUiGate()==d::UiGate::CopyOrFill);checks+=2;}
 gDP.otherMode.cycleType=G_CYC_1CYCLE;
 gDP.colorImage.address=gDP.depthImageAddress;assert(!o::HudFillRect(30,50,290,140));assert(o::SharedUiGate()==d::UiGate::DepthTarget);gDP.colorImage.address=0x300000;checks+=2;
 gDP.colorImage.width=640;assert(!o::HudFillRect(30,50,290,140));assert(o::SharedUiGate()==d::UiGate::OtherTarget);gDP.colorImage.width=320;checks+=2;
 for(unsigned mask=1;mask<4;++mask){gDP.otherMode.depthCompare=mask&1;gDP.otherMode.depthUpdate=(mask>>1)&1;assert(!o::HudFillRect(30,50,290,140));assert(o::SharedUiGate()==d::UiGate::DepthTest);checks+=2;}
 gDP.otherMode.depthCompare=0;gDP.otherMode.depthUpdate=0;
 m[11]=-1;m[15]=0;assert(!o::HudFillRect(30,50,290,140));assert(o::SharedUiGate()==d::UiGate::Projection);projection(1,-1,-1,1);checks+=2;
 _putenv_s("RMG_XR_SHARED_2D","0");assert(!o::HudFillRect(30,50,290,140));assert(o::SharedUiGate()==d::UiGate::Disabled);_putenv_s("RMG_XR_SHARED_2D","1");checks+=2;
 VI.width=0;assert(o::SharedUiGate()==d::UiGate::InvalidVI);VI.width=320;++checks;
 for(unsigned gate=0;gate<unsigned(d::UiGate::Count);++gate){assert(d::GateName(d::UiGate(gate))[0]);++checks;}
 // Runtime-observed DK64 rap UI: 228 active rows, 240 authored rows.
 VI.width=320;VI.height=228;gDP.colorImage.width=320;gSP.geometryMode=0x200004;
 std::fill(m,m+16,0);m[0]=.0015564f;m[5]=-.0020752f;m[10]=-.0000457764f;m[12]=-1;m[13]=1;m[15]=1;
 assert(o::PixelUI());assert(o::HudTriangles(p));assert(o::HudRect(20,210,300,240,true,false,false));checks+=3;
 VI.height=224;assert(!o::PixelUI());VI.height=228;++checks;
 m[5]*=2;assert(!o::PixelUI());m[5]/=2;++checks;
 VI.width=640;VI.height=456;gDP.colorImage.width=640;m[0]/=2;m[5]/=2;assert(o::PixelUI());VI.height=449;assert(!o::PixelUI());checks+=2;
 // Captured late solid RDP overlays inherit the live world projection.
 _putenv_s("RMG_XR_LEGACY_2D","0");VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=4040704;gDP.depthImageAddress=1230592;gDP.otherMode._u64=0x2cf000504341ULL;
 const float captured[]={.648591578f,2.01237893f,.31715852f,.316665649f,0,.788644493f,-.941327929f,-.939865112f,1.60584748f,-.812780917f,-.128098235f,-.12789917f,1.05836463f,3.57275486f,348.191193f,367.634644f};std::copy(captured,captured+16,m);
 assert(!o::PixelUI());o::gSharedPhase.Reset();assert(!o::SharedVeil(0,0,319,240));o::gSharedPhase.World();
 assert(o::SharedVeil(0,0,319,240));gDP.otherMode._u64=0x2cf00f0a4001ULL;assert(o::SharedVeil(0,0,319,240));
 assert(d::Resolve({0,false,false,false,false,false,o::SharedVeil(0,0,319,240)})==d::Role::Veil);
 assert(!o::SharedVeil(0,32,320,208));assert(!o::SharedVeil(10,10,200,100));assert(!o::SharedVeil(0,0,std::numeric_limits<float>::infinity(),240));
 for(unsigned cycle:{G_CYC_COPY,G_CYC_FILL}){gDP.otherMode.cycleType=cycle;assert(!o::SharedVeil(0,0,320,240));}
 gDP.otherMode.cycleType=G_CYC_1CYCLE;gDP.otherMode.depthCompare=1;assert(!o::SharedVeil(0,0,320,240));gDP.otherMode.depthCompare=0;gDP.otherMode.depthUpdate=1;assert(!o::SharedVeil(0,0,320,240));gDP.otherMode.depthUpdate=0;
 gDP.colorImage.address=gDP.depthImageAddress;assert(!o::SharedVeil(0,0,320,240));gDP.colorImage.address=4040704;gDP.colorImage.width=640;assert(!o::SharedVeil(0,0,320,240));gDP.colorImage.width=320;
 VI.height=236;assert(o::SharedVeil(0,0,319,240));o::gSharedPhase.Reset();checks+=15;
 // Captured late SOLID rect covers the full visible scissor despite inset2px.
 VI.width=292;VI.height=214;gDP.colorImage.width=292;gDP.colorImage.address=3896832;gDP.depthImageAddress=957824;gDP.otherMode._u64=0x82c3f00504340ULL;gDP.scissor.ulx=2;gDP.scissor.uly=0;gDP.scissor.lrx=290;gDP.scissor.lry=216;o::gSharedPhase.World();
 assert(o::SharedVeil(2,0,290,216));gSP.textureTile[0]=&gDP.tiles[0];gDP.tiles[0].textureMode=TEXTUREMODE_FRAMEBUFFER;assert(o::SharedVeil(2,0,290,216));
 assert(!o::SharedVeil(3,0,290,216));assert(!o::SharedVeil(2,0,289,216));assert(!o::SharedVeil(20,0,280,216));
 gDP.scissor.ulx=20;gDP.scissor.lrx=280;assert(!o::SharedVeil(20,0,280,216));gDP.scissor.ulx=2;gDP.scissor.lrx=290;gDP.scissor.uly=32;gDP.scissor.lry=208;assert(!o::SharedVeil(2,32,290,208));gDP.scissor.uly=0;gDP.scissor.lry=216;
 for(unsigned cycle:{G_CYC_COPY,G_CYC_FILL}){gDP.otherMode.cycleType=cycle;assert(!o::SharedVeil(2,0,290,216));}gDP.otherMode.cycleType=G_CYC_2CYCLE;
 gDP.otherMode.depthCompare=1;assert(!o::SharedVeil(2,0,290,216));gDP.otherMode.depthCompare=0;gDP.otherMode.depthUpdate=1;assert(!o::SharedVeil(2,0,290,216));gDP.otherMode.depthUpdate=0;o::gSharedPhase.Reset();assert(!o::SharedVeil(2,0,290,216));
 VI.width=320;VI.height=236;gDP.colorImage.width=320;gDP.colorImage.address=4040704;gDP.depthImageAddress=1230592;gSP.textureTile[0]=nullptr;checks+=12;
 // Captured late dialogue plates cross the old half-raster area boundary.
 VI.width=292;VI.height=214;gDP.colorImage.width=292;gDP.colorImage.address=4023040;gDP.depthImageAddress=957824;gDP.otherMode._u64=0x2c0f00504844ULL;gDP.scissor.ulx=2;gDP.scissor.uly=0;gDP.scissor.lrx=290;gDP.scissor.lry=216;
 o::gSharedPhase.Reset();assert(!o::HudRect(3,0,290,115,true,false,false));o::gSharedPhase.World();
 assert(o::HudRect(3,0,290,115,true,false,false));assert(o::HudRect(0,0,285,119,true,false,false));
 for(float h:{90.f,105.f,109.f,115.f,119.f,160.f,216.f})assert(o::HudRect(3,0,290,h,true,false,false));
 assert(!o::HudRect(3,0,290,115,false,false,false));assert(!o::HudRect(3,0,290,115,true,true,false));assert(!o::HudRect(3,0,290,115,true,false,true));
 gDP.otherMode.depthCompare=1;assert(!o::HudRect(3,0,290,115,true,false,false));gDP.otherMode.depthCompare=0;gDP.otherMode.depthUpdate=1;assert(!o::HudRect(3,0,290,115,true,false,false));gDP.otherMode.depthUpdate=0;
 gDP.otherMode.cycleType=G_CYC_FILL;assert(!o::HudRect(3,0,290,115,true,false,false));gDP.otherMode.cycleType=G_CYC_COPY;assert(o::HudRect(3,0,290,115,true,false,false));gDP.otherMode.cycleType=G_CYC_1CYCLE;
 gDP.colorImage.address=gDP.depthImageAddress;assert(!o::HudRect(3,0,290,115,true,false,false));gDP.colorImage.address=4023040;gDP.colorImage.width=64;assert(!o::HudRect(3,0,290,115,true,false,false));gDP.colorImage.width=292;
 assert(!o::HudRect(3,0,NAN,115,true,false,false));assert(o::HudRect(-10,0,290,115,true,false,false));assert(o::HudRect(3,0,300,115,true,false,false));assert(!o::HudRect(3,120,290,115,true,false,false));
 // Captured second bubble reaches the right screen edge: clipping is not rejection.
 assert(o::HudRect(122,12,350,57,true,false,false));assert(o::HudRect(-90,12,170,57,true,false,false));assert(o::HudRect(122,-20,350,57,true,false,false));assert(o::HudRect(122,190,350,250,true,false,false));
 assert(!o::HudRect(292,12,350,57,true,false,false));assert(!o::HudRect(-90,12,0,57,true,false,false));assert(!o::HudRect(122,216,350,250,true,false,false));assert(!o::HudRect(122,-90,350,0,true,false,false));
 assert(!o::HudRect(122,12,INFINITY,57,true,false,false));assert(!o::HudRect(-INFINITY,12,350,57,true,false,false));
 o::gSharedPhase.Reset();assert(!o::HudRect(122,12,350,57,true,false,false));o::gSharedPhase.World();gDP.otherMode.depthCompare=1;assert(!o::HudRect(122,12,350,57,true,false,false));gDP.otherMode.depthCompare=0;
 assert(!o::HudRect(122,12,350,57,true,false,true));assert(!o::HudRect(122,12,350,57,true,true,false));checks+=14;
 gDP.scissor.ulx=30;assert(!o::HudRect(3,0,290,115,true,false,false));o::gSharedPhase.Reset();
 VI.width=320;VI.height=236;gDP.colorImage.width=320;gDP.colorImage.address=4040704;gDP.depthImageAddress=1230592;checks+=26;
 // Explicit COPY image commands keep their source meaning after proxy geometry.
 gDP.otherMode._u64=0x20000000000001ULL;gSP.textureTile[0]=&gDP.tiles[0];gDP.tiles[0].textureMode=TEXTUREMODE_BGIMAGE;
 SPVertex imageVertices[4]{};for(unsigned i=0;i<4;++i){imageVertices[i].x=(i&1)?320:0;imageVertices[i].y=(i&2)?240:0;imageVertices[i].w=1;imageVertices[i].modify=MODIFY_XY|MODIFY_Z;}
 Params image{imageVertices,4};image.rmgxrScreenSpace=image.rmgxrScreenBackdrop=true;std::copy(captured,captured+16,m);
 assert(o::SharedImageBackground(image));o::gSharedPhase.World();assert(o::SharedImageBackground(image));
 for(unsigned mode:{TEXTUREMODE_NORMAL,TEXTUREMODE_FRAMEBUFFER,TEXTUREMODE_FRAMEBUFFER_BG}){gDP.tiles[0].textureMode=mode;assert(!o::SharedImageBackground(image));}gDP.tiles[0].textureMode=TEXTUREMODE_BGIMAGE;
 image.rmgxrScreenBackdrop=false;assert(!o::SharedImageBackground(image));image.rmgxrScreenBackdrop=true;image.rmgxrScreenSpace=false;assert(!o::SharedImageBackground(image));image.rmgxrScreenSpace=true;
 gDP.otherMode.depthCompare=1;assert(!o::SharedImageBackground(image));gDP.otherMode.depthCompare=0;gDP.colorImage.address=gDP.depthImageAddress;assert(!o::SharedImageBackground(image));gDP.colorImage.address=4040704;
 imageVertices[0].w=2;assert(!o::SharedImageBackground(image));imageVertices[0].w=1;gDP.otherMode.cycleType=G_CYC_FILL;assert(!o::SharedImageBackground(image));gDP.otherMode.cycleType=G_CYC_COPY;checks+=11;
 assert(o::FullImageBackground(image));imageVertices[0].x=10;imageVertices[2].x=10;assert(!o::FullImageBackground(image));imageVertices[0].x=imageVertices[2].x=0;
 // Captured 640x240 S2DEX filtered splash: image rectangle is authored
 // source pixels, inherited camera unrelated, signed near-depth is legal.
 VI.width=640;VI.height=240;gDP.colorImage.width=640;gDP.otherMode._u64=0x808cff005041c9ULL;
 for(unsigned i=0;i<4;++i){imageVertices[i].x=(i&1)?448:192;imageVertices[i].y=(i&2)?203:67;imageVertices[i].z=-.999023438f;}
 assert(o::SharedImageBackground(image)&&!o::FullImageBackground(image));
 for(auto z:{-1.f,0.f,1.f}){for(auto&v:imageVertices)v.z=z;assert(o::SharedImageBackground(image));}
 for(auto z:{-1.01f,1.01f}){imageVertices[0].z=z;assert(!o::SharedImageBackground(image));}
 imageVertices[0].z=0;gDP.otherMode.cycleType=G_CYC_2CYCLE;assert(!o::SharedImageBackground(image));
 gDP.otherMode.cycleType=G_CYC_1CYCLE;gDP.otherMode.depthUpdate=1;assert(!o::SharedImageBackground(image));gDP.otherMode.depthUpdate=0;
 // Actual late cropped image/sprites in the briefing scene use alpha
 // compare; keep original natural alpha on the transparent HUD target.
 gDP.otherMode.alphaCompare=G_AC_THRESHOLD;VI.height=216;o::gSharedPhase.Reset();
 for(unsigned i=0;i<4;++i){imageVertices[i].x=(i&1)?247:71;imageVertices[i].y=(i&2)?81:21;imageVertices[i].z=-.999023438f;}
 assert(!o::FilteredImageOverlay(image));o::gSharedPhase.World();assert(o::FilteredImageOverlay(image));
 gDP.otherMode.alphaCompare=G_AC_NONE;gDP.otherMode.forceBlender=0;assert(!o::FilteredImageOverlay(image));gDP.otherMode.alphaCompare=G_AC_THRESHOLD;
 gDP.otherMode.cycleType=G_CYC_COPY;assert(!o::FilteredImageOverlay(image));gDP.otherMode.cycleType=G_CYC_1CYCLE;
 gDP.tiles[0].textureMode=TEXTUREMODE_NORMAL;image.rmgxrScreenBackdrop=false;
 for(unsigned i=0;i<4;++i){imageVertices[i].x=(i&1)?164.5f:140.5f;imageVertices[i].y=(i&2)?207.5f:200.5f;}
 assert(o::ScreenQuadUI(image));gDP.otherMode.depthCompare=1;assert(!o::ScreenQuadUI(image));gDP.otherMode.depthCompare=0;
 imageVertices[0].z=.5f;assert(!o::ScreenQuadUI(image));imageVertices[0].z=-.999023438f;
 image.rmgxrScreenBackdrop=true;assert(!o::ScreenQuadUI(image));gDP.tiles[0].textureMode=TEXTUREMODE_BGIMAGE;VI.height=240;
 // Even full-coverage filtered images cannot request the old opaque COPY clear.
 for(unsigned i=0;i<4;++i){imageVertices[i].x=(i&1)?640:0;imageVertices[i].y=(i&2)?240:0;imageVertices[i].z=0;}
 assert(o::SharedImageBackground(image)&&!o::FullImageBackground(image));
 VI.width=320;VI.height=236;gDP.colorImage.width=320;
 gDP.otherMode._u64=0x82c1000504240ULL;gDP.tiles[0].textureMode=TEXTUREMODE_NORMAL;VI.height=240;
 std::fill(m,m+16,0);m[0]=m[5]=1.73204041f;m[10]=-1.3999939f;m[11]=-1;m[14]=-24;
 gSP.viewport.vscale[0]=gSP.viewport.vscale[1]=22.5f;gSP.viewport.vtrans[0]=208.5f;gSP.viewport.vtrans[1]=31.5f;gDP.scissor={};gDP.scissor.ulx=186;gDP.scissor.uly=9;gDP.scissor.lrx=231;gDP.scissor.lry=54;
 for(unsigned i=0;i<4;++i){imageVertices[i].x=(i&1)?.638f:-.638f;imageVertices[i].y=(i&2)?.638f:-.638f;imageVertices[i].modify=0;}
 assert(!o::PixelUI());assert(o::LocalPerspectiveUI()&&o::HudTriangles(image));imageVertices[0].x=imageVertices[2].x=-2;imageVertices[1].x=imageVertices[3].x=2;assert(o::HudTriangles(image));imageVertices[0].x=-17;assert(!o::HudTriangles(image));imageVertices[0].x=-2;gDP.otherMode.depthCompare=1;assert(!o::LocalPerspectiveUI()&&!o::HudTriangles(image));gDP.otherMode.depthCompare=0;
 gSP.viewport.vscale[0]=160;assert(!o::LocalPerspectiveUI());gSP.viewport.vscale[0]=22.5f;gDP.scissor.ulx=0;assert(!o::LocalPerspectiveUI());gDP.scissor.ulx=186;
 gDP.tiles[0].textureMode=TEXTUREMODE_FRAMEBUFFER;assert(!o::LocalPerspectiveUI());gDP.tiles[0].textureMode=TEXTUREMODE_NORMAL;o::gSharedPhase.Reset();assert(!o::LocalPerspectiveUI());checks+=10;
 std::cout<<checks<<" shared2D checks PASS: role priorities/copy exclusion; ROM-independent natural-alpha UI; pixel and quarter-pixel axes; observed DK64 Dolby projection; shared solid panels and explicit target exclusion reasons; wide text and large glyph batches; depth/clear/target/feedback/background/modified-sprite/index/shear/perspective/nonfinite guards\n";
}

