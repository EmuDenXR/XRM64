#include "RMGXRTriangleClassification.h"
#include "Graphics/Context.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){_putenv_s("RMG_XR_SHARED_2D","1");namespace o=rmgxr::overlay;
 VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=1;gDP.depthImageAddress=2;
 gDP.otherMode._u64=0x82c6f00552048ULL;gDP.combine.mux=0x38fffffffffdf6fbULL;gDP.primColor.r=.709803939f;gDP.primColor.g=.376470625f;gDP.primColor.b=.0784313753f;gDP.primColor.a=1;
 gSP.geometryMode=8192;gSP.texture.on=1;o::gSharedPhase.world=true;
 float lens[]={0.75f,0.0f,0.0f,0.0f,0.0f,1.0f,0.0f,0.0f,0.0f,0.0f,-1.00836182f,-1.0f,0.0f,0.0f,118.995819f,120.0f},model[]={0.820358276f,0.57182312f,0.0f,0.0f,-0.57182312f,0.820358276f,0.0f,0.0f,0.0f,0.0f,1.0f,0.0f,114.0f,-78.0f,0.0f,1.0f};std::copy_n(lens,16,&gSP.matrix.projection[0][0]);std::copy_n(model,16,&gSP.matrix.modelView[0][0][0]);
 float clip[3][4]={{75.2071838f,-58.3114014f,118.995819f,120.0f},{77.6500549f,-68.2304535f,118.995819f,120.0f},{81.3416595f,-64.7995148f,118.995819f,120.0f}};SPVertex v[3]{};for(unsigned i=0;i<3;++i){v[i].x=clip[i][0];v[i].y=clip[i][1];v[i].z=clip[i][2];v[i].w=clip[i][3];v[i].a=0;}
 graphics::Context::DrawTriangleParameters p{};p.vertices=v;p.verticesCount=3;p.mode=graphics::DrawModeParam(4);
 assert(o::TranslatedVectorHud(p));auto c=o::ClassifyTriangles(p,false,[](const auto&){return false;});assert(c.hudDraw&&c.family==o::TriangleFamily::EncodedVectorUi);
 for(float angle:{-3.f,-1.f,0.f,1.f,3.f}){gSP.matrix.modelView[0][0][0]=gSP.matrix.modelView[0][1][1]=std::cos(angle);gSP.matrix.modelView[0][0][1]=std::sin(angle);gSP.matrix.modelView[0][1][0]=-std::sin(angle);assert(o::TranslatedVectorHud(p));}
 gDP.otherMode.depthCompare=1;assert(!o::TranslatedVectorHud(p));gDP.otherMode.depthCompare=0;
 gDP.combine.mux=0;assert(!o::TranslatedVectorHud(p));gDP.combine.mux=0x38fffffffffdf6fbULL;
 gSP.matrix.modelView[0][0][2]=.1;assert(!o::TranslatedVectorHud(p));gSP.matrix.modelView[0][0][2]=0;
 v[0].w+=1;assert(!o::TranslatedVectorHud(p));v[0].w-=1;v[0].modify=MODIFY_XY;assert(!o::TranslatedVectorHud(p));v[0].modify=0;
 assert(!o::TranslatedVectorHud(p,true));o::gSharedPhase.world=false;assert(!o::TranslatedVectorHud(p));
 std::cout<<"Translated vector HUD PASS: captured3-ref arrow at source placement; unit XY rotation/unused texture+shade alpha; world-depth/tilt/variableW/material/modified/LLE guards\n";
}
