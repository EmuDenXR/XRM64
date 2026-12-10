#include <cassert>
#include <iostream>
#include "RMGXRNativeOverlayPolicy.h"
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements;unsigned elementsCount;unsigned elementsType=0x1403;};
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");
 VI.width=384;VI.height=224;gDP.colorImage.width=384;gDP.colorImage.address=4022272;gDP.depthImageAddress=1015808;
 gDP.otherMode._u64=0x8ac0000552048ULL;gDP.combine.mux=0x3840fe81fffff7fbULL;gSP.geometryMode=0x220404;gSP.texture.on=1;
 auto*m=&gSP.matrix.projection[0][0];m[0]=.197357178f;m[5]=.267852783f;m[10]=-.0600585938f;m[14]=-30.0600586f;m[15]=30;
 SPVertex v[4]{};for(unsigned i=0;i<4;++i){v[i].x=(i&1)?-21.5117874f:-23.2963619f;v[i].y=(i&2)?21.0253315f:13.2598248f;v[i].z=(i&1)?-23.1920757f:-24.098875f;v[i].w=30;v[i].a=0;}
 u16 ix[]={0,1,2,2,1,3};Params p{v,4,ix,6};
 assert(!o::HomogeneousOrthoMeshUI(p));o::gSharedPhase.Backdrop();o::gSharedPhase.World();assert(!o::OrthoPanelUI(p)&&o::HomogeneousOrthoMeshUI(p));
 assert(!o::HomogeneousOrthoMeshUI(p,true,false)&&!o::HomogeneousOrthoMeshUI(p,false,true));
 for(unsigned flag:{G_ZBUFFER,G_FOG}){gSP.geometryMode|=flag;assert(!o::HomogeneousOrthoMeshUI(p));gSP.geometryMode&=~flag;}
 assert(gSP.geometryMode&G_LIGHTING);gDP.otherMode.depthCompare=1;assert(!o::HomogeneousOrthoMeshUI(p));gDP.otherMode.depthCompare=0;
 gDP.otherMode.depthUpdate=1;assert(!o::HomogeneousOrthoMeshUI(p));gDP.otherMode.depthUpdate=0;
 auto original=v[3];v[3].w=31;assert(!o::HomogeneousOrthoMeshUI(p));v[3]=original;
 v[3].x=15;assert(!o::HomogeneousOrthoMeshUI(p));v[3]=original;
 v[3].modify=MODIFY_XY;assert(!o::HomogeneousOrthoMeshUI(p));v[3]=original;
 v[3].z=NAN;assert(!o::HomogeneousOrthoMeshUI(p));v[3]=original;
 ix[5]=4;assert(!o::HomogeneousOrthoMeshUI(p));ix[5]=3;
 m[11]=-1;assert(!o::HomogeneousOrthoMeshUI(p));m[11]=0;m[15]=1;assert(!o::HomogeneousOrthoMeshUI(p));m[15]=30;
 gSP.texture.on=0;assert(!o::HomogeneousOrthoMeshUI(p));gSP.texture.on=1;
 gDP.colorImage.width=64;assert(!o::HomogeneousOrthoMeshUI(p));gDP.colorImage.width=384;
 gSP.textureTile[0]=&gDP.tiles[0];gSP.textureTile[0]->textureMode=TEXTUREMODE_FRAMEBUFFER;assert(!o::HomogeneousOrthoMeshUI(p));gSP.textureTile[0]=nullptr;
 m[6]=.01f;assert(!o::HomogeneousOrthoMeshUI(p));m[6]=0;
 assert(o::HomogeneousOrthoMeshUI(p));
 std::cout<<"Homogeneous ortho UI PASS: captured W30 lit depthless icon, nonplanar source depth and alpha0 ignored by texture alpha; late HUD; perspective/world-depth/large/untextured/modified/index/W/LLE guards\n";
}
