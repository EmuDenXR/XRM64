#include "RMGXRNativeOverlayPolicy.h"
#include "Graphics/Context.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){
 namespace o=rmgxr::overlay;_putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");
 VI.width=gDP.colorImage.width=640;VI.height=480;gDP.colorImage.address=7158272;gDP.depthImageAddress=1610048;
 const float ortho[]{.00624084473f,0,0,0,0,.00833129883f,0,0,0,0,-.5f,0,-1,-1,0,1};std::copy(ortho,ortho+16,&gSP.matrix.projection[0][0]);
 gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=640;gDP.scissor.lry=480;
 assert(!o::PixelUI());assert(o::AssembledRasterProjection());
 RectVertex vertices[4]{};graphics::Context::DrawRectParameters submitted;submitted.vertices=vertices;submitted.verticesCount=4;
 auto rect=[&](const std::array<float,4>&r,bool textured){submitted.texrect=textured;vertices[0].x=vertices[2].x=r[0];vertices[1].x=vertices[3].x=r[2];vertices[0].y=vertices[1].y=r[1];vertices[2].y=vertices[3].y=r[3];o::ObserveModelBackdropRect(submitted);};
 gDP.otherMode._u64=0xb82c0f00000000ULL;rect({160,140,480,460},false);assert(o::gSharedPhase.modelBackdrop.cleared);
 gDP.otherMode._u64=0x902c0f0c184340ULL;gDP.textureImage.format=G_IM_FMT_I;gDP.primColor.a=.501960814f;
 rect({160,140,480,460},true);assert(o::gSharedPhase.modelBackdrop.armed);
 for(auto r:{std::array<float,4>{0,120,640,300},std::array<float,4>{200,0,440,480}}){o::gSharedPhase.Reset();gDP.otherMode._u64=0xb82c0f00000000ULL;rect(r,false);assert(o::gSharedPhase.modelBackdrop.cleared);gDP.otherMode._u64=0x902c0f0c184340ULL;rect(r,true);assert(o::gSharedPhase.modelBackdrop.armed);}
 o::gSharedPhase.Reset();gDP.otherMode._u64=0x802c0f0f0a4000ULL;gDP.textureImage.format=G_IM_FMT_RGBA;
 for(unsigned y=0;y<480;y+=32)for(unsigned x=0;x<640;x+=32)o::SharedBackdrop(x,y,x+32,y+32,true,false,false);
 assert(o::gSharedPhase.rasterCanvas.Complete(7158272,640,480));
 o::gSharedPhase.Reset();o::SharedBackdrop(608,0,640,32,true,false,false);assert(!o::gSharedPhase.rasterCanvas.Complete(7158272,640,480));assert(o::gSharedPhase.rasterCanvas.Continue(7158272,640,480,true));assert(!o::gSharedPhase.rasterCanvas.Continue(7158272,640,480,false));
 o::gSharedPhase.rasterCanvas.World(7158272);assert(!o::gSharedPhase.rasterCanvas.Continue(7158272,640,480,true));
 o::gSharedPhase.Reset();gDP.otherMode._u64=0xb82c0f00000000ULL;rect({160,140,480,460},false);gDP.otherMode._u64=0x902c0f0c184340ULL;gDP.primColor.a=.5;rect({160,140,480,460},true);
 gSP.matrix.projection[2][3]=-.960800171f;gSP.matrix.projection[3][3]=27.704895f;gDP.otherMode._u64=0x802c0f00504240ULL;gDP.primColor.r=gDP.primColor.g=gDP.primColor.b=0;gDP.primColor.a=1;gDP.textureImage.format=G_IM_FMT_I;
 rect({164,144,475,455},true);assert(o::gSharedPhase.modelBackdrop.mask);rect({1,1,30,30},true);assert(!o::gSharedPhase.modelBackdrop.mask);gDP.otherMode._u64=0xb02c0f00000000ULL;gDP.rectColor.r=gDP.rectColor.g=gDP.rectColor.b=0;gDP.rectColor.a=1;rect({164,30,476,145},false);assert(o::gSharedPhase.modelBackdrop.border);std::copy(ortho,ortho+16,&gSP.matrix.projection[0][0]);
 gSP.matrix.projection[0][0]*=1.2f;assert(!o::AssembledRasterProjection());std::copy(ortho,ortho+16,&gSP.matrix.projection[0][0]);gSP.matrix.projection[2][3]=-1;assert(!o::AssembledRasterProjection());
 std::cout<<"Captured RDP admission PASS: half-resolution authored ortho, real submitted DrawRectParameters clear/effect and SharedBackdrop tiles, exact full canvas, proved partial continuation, native world and asymmetric/perspective negatives\n";
}
