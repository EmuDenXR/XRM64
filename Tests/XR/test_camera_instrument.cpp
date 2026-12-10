#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403;};
namespace o=rmgxr::overlay;
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=512;VI.height=446;
 gDP.colorImage.address=6881280;gDP.depthImageAddress=7929856;gDP.otherMode._u64=0xacff00504240ULL;
 gSP.geometryMode=8392709;gSP.texture.on=1;o::gSharedPhase.World();
 const float projection[]={1.13665771f,0,0,0,0,1.56967163f,0,0,0,0,1.00617981f,1,0,0,-60.1855927f,0};
 const float model[]={.130004883f,0,0,0,0,.130004883f,0,0,0,0,.199996948f,0,140.800003f,-95.2319946f,230.399994f,1};
 std::copy(projection,projection+16,&gSP.matrix.projection[0][0]);std::copy(model,model+16,&gSP.matrix.modelView[0][0][0]);
 gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=256;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=224;
 SPVertex v[12]{};Params p{v,12};
 const float captured[][2]={{160.041412f,149.482956f},{125.167442f,169.277252f},{145.707626f,197.642288f},
 {160.041412f,149.482956f},{125.167442f,129.68866f},{125.167442f,169.277252f},
 {160.041412f,149.482956f},{145.707626f,101.323624f},{125.167442f,129.68866f},
 {160.041412f,149.482956f},{174.375198f,101.323624f},{145.707626f,101.323624f}};
 for(unsigned i=0;i<12;++i){v[i].x=captured[i][0];v[i].y=captured[i][1];v[i].z=171.638229f;v[i].w=230.399994f;v[i].a=.823529482f;}
 assert(o::CameraInstrumentFanUI(p)&&o::HudTriangles(p));
 assert(!o::HudTriangles(p,true));
 // Actual orange sweep: clipped six-reference sector then three-reference sector.
 SPVertex sweep[6]{};const float points[][2]={{160.041412f,149.482956f},{182.798157f,113.159393f},{174.375198f,101.323624f},{160.041412f,149.482956f},{174.375198f,101.323624f},{145.707626f,101.323624f}};
 for(unsigned i=0;i<6;++i){sweep[i]=v[0];sweep[i].x=points[i][0];sweep[i].y=points[i][1];sweep[i].a=.733333349f;}
 Params sector{sweep,6};assert(o::CameraInstrumentFanUI(sector)&&o::HudTriangles(sector));
 sweep[1].x=145.707626f;sweep[1].y=101.323624f;sweep[2].x=126.349609f;sweep[2].y=128.260193f;sector.verticesCount=3;
 assert(o::CameraInstrumentFanUI(sector));
 const auto proof=o::gSharedPhase;
 gDP.colorImage.address+=4096;assert(!o::CameraInstrumentFanUI(sector));gDP.colorImage.address-=4096;
 gSP.matrix.modelView[0][3][0]+=1;assert(!o::CameraInstrumentFanUI(sector));gSP.matrix.modelView[0][3][0]-=1;
 sweep[2].x=100;assert(!o::CameraInstrumentFanUI(sector));sweep[2].x=126.349609f;
 o::gSharedPhase.Reset();o::gSharedPhase.World();assert(!o::CameraInstrumentFanUI(sector));
 o::gSharedPhase=proof;gDP.otherMode.depthCompare=1;assert(!o::CameraInstrumentFanUI(sector));gDP.otherMode.depthCompare=0;
 o::gSharedPhase.Reset();o::gSharedPhase.World();
 auto dp=gDP;auto sp=gSP;auto first=v[1];
 gDP.otherMode.depthCompare=1;assert(!o::CameraInstrumentFanUI(p));gDP=dp;
 gDP.otherMode.depthUpdate=1;assert(!o::CameraInstrumentFanUI(p));gDP=dp;
 gDP.colorImage.address=gDP.depthImageAddress;assert(!o::CameraInstrumentFanUI(p));gDP=dp;
 gSP.geometryMode|=G_FOG;assert(!o::CameraInstrumentFanUI(p));gSP=sp;
 gSP.matrix.modelView[0][1][0]=.01f;assert(!o::CameraInstrumentFanUI(p));gSP=sp;
 v[1].w+=1;assert(!o::CameraInstrumentFanUI(p));v[1]=first;
 v[1].z+=1;assert(!o::CameraInstrumentFanUI(p));v[1]=first;
 v[1].x+=10;assert(!o::CameraInstrumentFanUI(p));v[1]=first;
 v[1].x=NAN;assert(!o::CameraInstrumentFanUI(p));v[1]=first;
 o::gSharedPhase.Reset();assert(!o::CameraInstrumentFanUI(p));o::gSharedPhase.World();
 unsigned short ix[12];for(unsigned i=0;i<12;++i)ix[i]=i;p.elements=ix;p.elementsCount=12;
 assert(o::CameraInstrumentFanUI(p));ix[11]=12;assert(!o::CameraInstrumentFanUI(p));
 std::cout<<"Camera instrument fan PASS: captured plane/model/lens, source placement, indexed bounds and world/depth/fog/rotation/nonplanar/radial guards\n";
}

