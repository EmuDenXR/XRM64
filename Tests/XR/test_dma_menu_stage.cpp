#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements;unsigned elementsCount;unsigned elementsType=0x1403;};
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=1024;gDP.depthImageAddress=2048;
 gSP.texture.on=1;gSP.geometryMode=516;gSP.matrix.modelViewi=0;gSP.matrix.rmgxrDmaMatrix[0]=gSP.matrix.rmgxrDmaMatrix[1]=true;
 auto*projection=&gSP.matrix.projection[0][0];for(unsigned i=0;i<16;++i)projection[i]=i%5==0?1:0;
 float affine[16]={1,0,0,0,0,1,0,0,0,0,0,0,0,0,0,160};auto*combined=&gSP.matrix.combined[0][0];std::copy(affine,affine+16,combined);std::copy(affine,affine+16,&gSP.matrix.modelView[0][0][0]);
 gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=160;gSP.viewport.vtrans[1]=120;
 gDP.otherMode._u64=0x80c0f0f0a4000ULL;SPVertex v[4]{};for(unsigned i=0;i<4;++i){v[i].x=i&1?160:-160;v[i].y=i&2?120:-120;v[i].w=160;v[i].a=1;}
 u16 ix[]{0,1,2,2,1,3};Params p{v,4,ix,6};assert(o::DmaRasterUI(p));o::gSharedPhase.Reset();gSP.viewport.vscale[1]=80;o::ObserveDmaMenuCanvas(p);assert(!o::gSharedPhase.dmaMenuCanvas);gSP.viewport.vscale[1]=320;o::ObserveDmaMenuCanvas(p);assert(!o::gSharedPhase.dmaMenuCanvas);gSP.viewport.vscale[1]=160;o::ObserveDmaMenuCanvas(p);assert(o::gSharedPhase.dmaMenuCanvas&&!o::gSharedPhase.dmaStageValid);
 gSP.viewport.vscale[1]=120; // actual transition from square affine canvas to perspective scene
 const float camera[16]={-.585769653f,0,0,0,0,.781036377f,0,0,0,0,.380508423f,.380004883f,0,0,261.361572f,281};
 gSP.matrix.modelViewi=1;std::copy(camera,camera+16,combined);std::copy(camera,camera+16,&gSP.matrix.modelView[1][0][0]);gDP.otherMode._u64=0x182c0fc8112078ULL;
 for(unsigned i=0;i<4;++i){v[i].x=i&1?100:-100;v[i].y=i&2?60:-60;v[i].w=281;v[i].z=261.361572f;}
 assert(o::DmaMenuStageUI(p)&&o::HudTriangles(p));assert(o::gSharedPhase.dmaStageValid);
 // Captured late RDP glyph used to carry BOTH HUD and backdrop flags (6),
 // because this staged menu correctly leaves native world=false.
 assert(o::DmaMenuStageActive()&&!o::gSharedPhase.world);gDP.otherMode._u64=0xc0f00504240ULL;gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;
 assert(o::HudRect(143,104,149,112,true,false,false));assert(!o::SharedBackdrop(143,104,149,112,true,false,false));
 assert(o::HudRect(0,0,320,240,true,false,false)&&!o::SharedBackdrop(0,0,320,240,true,false,false));
 auto savedPhase=o::gSharedPhase;o::gSharedPhase.Reset();assert(o::SharedBackdrop(143,104,149,112,true,false,false));o::gSharedPhase=savedPhase;
 assert(!o::HudRect(143,104,149,112,true,false,true));gDP.otherMode._u64=0x182c0fc8112078ULL;
 const float rotating[16]={-.585779011f,0,0,0,0,-.781040609f,.000580603722f,.000579833984f,0,-.00119175809f,-.380509347f,-.380004883f,0,-6.8944459f,261.361572f,281};std::copy(rotating,rotating+16,combined);std::copy(rotating,rotating+16,&gSP.matrix.modelView[1][0][0]);assert(o::DmaMenuStageUI(p));
 o::gSharedPhase.dmaStageValid=false;assert(!o::DmaMenuStageUI(p));std::copy(camera,camera+16,combined);std::copy(camera,camera+16,&gSP.matrix.modelView[1][0][0]);assert(o::DmaMenuStageUI(p));
 gDP.colorImage.address=4096;assert(!o::DmaMenuStageUI(p));gDP.colorImage.address=1024;
 gSP.changed|=CHANGED_MATRIX;assert(!o::DmaMenuStageUI(p));gSP.changed&=~CHANGED_MATRIX;
 v[0].modify=MODIFY_XY;assert(!o::DmaMenuStageUI(p));v[0].modify=0;ix[5]=4;assert(!o::DmaMenuStageUI(p));ix[5]=3;
 combined[14]+=10;(&gSP.matrix.modelView[1][0][0])[14]+=10;assert(!o::DmaMenuStageUI(p));combined[14]-=10;(&gSP.matrix.modelView[1][0][0])[14]-=10;
 o::gSharedPhase.World();assert(!o::DmaMenuStageUI(p));o::gSharedPhase.Reset();assert(!o::DmaMenuStageUI(p));assert(!o::gSharedPhase.dmaMenuCanvas&&!o::gSharedPhase.dmaStageValid);
 std::cout<<"DMA menu stage PASS: captured large affine canvas and perspective frame, rotating child inherits same depth law; epoch/world/target/bank/pending/modified/index/depth-change guards\n";
}
