#include "RMGXRNativeOverlayPolicy.h"
#include "fixtures/forced_pixel_hud.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
struct Mesh{SPVertex*vertices;unsigned verticesCount=6;void*elements=nullptr;unsigned elementsCount=0,elementsType=0;};
int main(){namespace o=rmgxr::overlay;_putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=480;VI.height=240;gDP.colorImage.address=3733504;gDP.depthImageAddress=1;gSP.texture.on=1;gSP.geometryMode=1028;gSP.matrix.rmgxrForcedCombined=true;gSP.matrix.modelViewi=0;for(unsigned i=0;i<16;++i)(&gSP.matrix.modelView[0][0][0])[i]=i%5==0?1:0;std::copy_n(forcedHudCombined,16,&gSP.matrix.combined[0][0]);gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=240;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;o::gSharedPhase.world=o::gSharedPhase.geometry=true;
 SPVertex v[6]{};unsigned n=0;for(const auto&row:forcedHudVertices){gDP.otherMode._u64=forcedHudModes[n++];for(unsigned i=0;i<6;++i){v[i].x=row[i][0];v[i].y=row[i][1];v[i].z=row[i][2];v[i].w=row[i][3];v[i].s=row[i][4];v[i].t=row[i][5];v[i].a=row[i][9];}assert(!o::PixelUI());assert(o::HudTriangles(Mesh{v}));}
 auto panel=Mesh{v};assert(o::ForcedPixelPanelUI(panel));assert(!o::ForcedPixelPanelUI(panel,true));
 gSP.matrix.rmgxrForcedCombined=false;assert(!o::ForcedPixelPanelUI(panel));gSP.matrix.rmgxrForcedCombined=true;
 gSP.matrix.projection[0][0]=1;assert(!o::ForcedPixelPanelUI(panel));gSP.matrix.projection[0][0]=0;
 gSP.matrix.modelView[0][3][0]=10;assert(!o::ForcedPixelPanelUI(panel));gSP.matrix.modelView[0][3][0]=0;
 for(unsigned flag:{G_ZBUFFER,G_LIGHTING,G_FOG}){gSP.geometryMode|=flag;assert(!o::ForcedPixelPanelUI(panel));gSP.geometryMode&=~flag;}
 gDP.otherMode.depthCompare=1;assert(!o::ForcedPixelPanelUI(panel));gDP.otherMode.depthCompare=0;gDP.otherMode.depthUpdate=1;assert(!o::ForcedPixelPanelUI(panel));gDP.otherMode.depthUpdate=0;
 gDP.colorImage.width=64;assert(!o::ForcedPixelPanelUI(panel));gDP.colorImage.width=480;
 gSP.viewport.vscale[0]=120;assert(!o::ForcedPixelPanelUI(panel));gSP.viewport.vscale[0]=240;
 gSP.matrix.combined[0][0]*=2;assert(!o::ForcedPixelPanelUI(panel));gSP.matrix.combined[0][0]*=.5f;
 v[0].modify=MODIFY_XY;assert(!o::ForcedPixelPanelUI(panel));v[0].modify=0;v[0].z+=.01f;assert(!o::ForcedPixelPanelUI(panel));v[0].z-=.01f;
 gSP.textureTile[0]=&gDP.tiles[0];gDP.tiles[0].textureMode=TEXTUREMODE_FRAMEBUFFER;assert(!o::ForcedPixelPanelUI(panel));gSP.textureTile[0]=nullptr;
 // No Mercy Rules menu, frame 12297, draw 244.
 const float menuCamera[16]={2.5319519f,0,0,0,0,-3.37593079f,0,0,0,0,1.00390625f,1,-243.067871f,-206.607574f,350.428589f,381};
 std::copy_n(menuCamera,16,&gSP.matrix.combined[0][0]);
 const float menuQuad[6][2]={{-316.494476f,-186.35199f},{-169.641266f,-186.35199f},{-169.641266f,-226.863159f},
                            {-316.494476f,-186.35199f},{-169.641266f,-226.863159f},{-316.494476f,-226.863159f}};
 for(unsigned i=0;i<6;++i){v[i].x=menuQuad[i][0];v[i].y=menuQuad[i][1];v[i].z=menuCamera[14];v[i].w=menuCamera[15];v[i].a=0;}
 gDP.otherMode._u64=0x8acef00504240ULL;gSP.geometryMode=2097668;gDP.scissor.lrx=480;gDP.scissor.lry=240;
 gDP.textureImage.format=G_IM_FMT_CI;gDP.textureImage.size=G_IM_SIZ_8b;
 assert(o::ForcedPixelPanelUI(panel)&&o::HudTriangles(panel));
 gDP.otherMode.depthCompare=1;assert(!o::ForcedPixelPanelUI(panel));gDP.otherMode.depthCompare=0;
 v[0].w+=1;assert(!o::ForcedPixelPanelUI(panel));v[0].w-=1;
 gSP.matrix.combined[0][1]=.5f;assert(!o::ForcedPixelPanelUI(panel));gSP.matrix.combined[0][1]=0;
 o::gSharedPhase.world=false;assert(!o::ForcedPixelPanelUI(panel));
 std::cout<<"Forced pixel HUD PASS: captured names/meters/word seven panels; zero P and active combined pixel lens; world projection unchanged\n";
}
