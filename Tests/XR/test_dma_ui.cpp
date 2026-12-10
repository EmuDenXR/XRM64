#include <cassert>
#include <iostream>
#include "RMGXRNativeOverlayPolicy.h"
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements;unsigned elementsCount;unsigned elementsType=0x1403;};
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");
 VI.width=320;VI.height=239;gDP.colorImage.width=320;gDP.colorImage.address=1584960;gDP.depthImageAddress=1431296;
 gDP.otherMode._u64=0x80c0f00504240ULL;gSP.geometryMode=66052;gSP.matrix.modelViewi=2;gSP.matrix.rmgxrDmaMatrix[2]=true;
 auto*p=&gSP.matrix.projection[0][0],*m=&gSP.matrix.combined[0][0],*bank=&gSP.matrix.modelView[2][0][0];
 p[0]=p[5]=p[10]=p[15]=1;std::copy(p,p+16,m);std::copy(p,p+16,bank);
 gSP.matrix.billboard=1;gSP.matrix.rmgxrDmaAnchorValid=true;gSP.matrix.rmgxrDmaAnchorZ=0;gSP.matrix.rmgxrDmaAnchorW=160;
 SPVertex v[4]{};u16 ix[]{0,1,2,2,1,3};Params ui{v,4,ix,6};
 for(auto bounds:{std::array<float,4>{-138,72,-111,103},std::array<float,4>{57,-98,136,-49},std::array<float,4>{91,-85,98,-80}}){
  for(unsigned i=0;i<4;++i){v[i]={};v[i].x=bounds[(i&1)?2:0];v[i].y=bounds[(i&2)?3:1];v[i].w=161;v[i].a=1;}
  assert(o::DmaRasterUI(ui));assert(!o::DmaRasterUI(ui,true,false)&&!o::DmaRasterUI(ui,false,true));
 }
 gSP.geometryMode|=G_ZBUFFER;assert(o::DmaRasterUI(ui));gSP.geometryMode&=~G_ZBUFFER;
 gDP.otherMode.depthCompare=1;assert(!o::DmaRasterUI(ui));gDP.otherMode.depthCompare=0;
 gDP.otherMode.depthUpdate=1;assert(!o::DmaRasterUI(ui));gDP.otherMode.depthUpdate=0;
 gSP.matrix.rmgxrDmaAnchorZ=71;assert(!o::DmaRasterUI(ui));gSP.matrix.rmgxrDmaAnchorZ=0;
 gSP.matrix.rmgxrDmaAnchorValid=false;assert(!o::DmaRasterUI(ui));gSP.matrix.rmgxrDmaAnchorValid=true;
 v[0].z=.001f;assert(!o::DmaRasterUI(ui));v[0].z=0;v[0].w=160;assert(!o::DmaRasterUI(ui));v[0].w=161;
 v[0].modify=MODIFY_XY;assert(!o::DmaRasterUI(ui));v[0].modify=0;
 ix[5]=4;assert(!o::DmaRasterUI(ui));ix[5]=3;
 gSP.changed|=CHANGED_MATRIX;assert(!o::DmaRasterUI(ui));gSP.changed=0;
 gSP.matrix.rmgxrDmaMatrix[2]=false;assert(!o::DmaRasterUI(ui));gSP.matrix.rmgxrDmaMatrix[2]=true;
 m[11]=bank[11]=-1;assert(!o::DmaRasterUI(ui));m[11]=bank[11]=0;
 gDP.colorImage.width=64;assert(!o::DmaRasterUI(ui));gDP.colorImage.width=320;
 std::cout<<"DMA UI PASS: captured balloon/map bounds and W161 zero-depth anchor; stale RSP Z allowed, actual depth/world anchors/projective banks/modified/indices/pending/target/provenance guards\n";
}
