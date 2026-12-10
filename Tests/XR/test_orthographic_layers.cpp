#include "RMGXRNativeOverlayPolicy.h"
#include "orthographic_layers_fixture.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace f=ortho_layers_fixture;namespace o=rmgxr::overlay;
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403,rmgxrRoute=1;bool rmgxrScreenSpace=false;};
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=3887104;gDP.depthImageAddress=1024;gSP.geometryMode=2097669;gSP.texture.on=1;
 std::copy_n(f::projection,16,&gSP.matrix.projection[0][0]);std::copy_n(f::camera,16,&gSP.matrix.modelView[0][0][0]);for(unsigned a=0;a<2;++a)gSP.viewport.vscale[a]=gSP.viewport.vtrans[a]=a?120:160;
 SPVertex v[6]{};Params p{v,6};auto load=[&](const float(&clip)[6][4],const float*model,float alpha=1){std::copy_n(model,16,&gSP.matrix.modelView[0][0][0]);for(unsigned i=0;i<6;++i){v[i]={};v[i].x=clip[i][0];v[i].y=clip[i][1];v[i].z=clip[i][2];v[i].w=clip[i][3];v[i].a=alpha;}};
 gDP.otherMode._u64=0x8acff00552038ULL;load(f::floor0,f::camera);assert(o::ObserveOrthographicWorld(p,false));load(f::floor1,f::camera);assert(o::ObserveOrthographicWorld(p,false));auto&bank=o::gSharedPhase.orthographicWorld;assert(bank.groundCount==1);
 gDP.otherMode._u64=0x88cff005049d8ULL;load(f::shadow,f::shadowModel,.376470625f);const auto before=v[0];assert(!o::ObserveOrthographicWorld(p,false));assert(bank.shadow&&!o::HudTriangles(p));assert(std::abs(bank.shadowDepth[6])>.1f);
 for(auto&q:v){const auto&s=bank.shadowDepth;float z=(s[2]*q.x+s[6]*q.y+s[14]*q.w)/q.w;assert(std::abs(z-(bank.grounds[0].a*q.x/q.w+bank.grounds[0].b*q.y/q.w+bank.grounds[0].c))<1e-6f);}assert(v[0].z==before.z&&v[0].x==before.x);
 gDP.otherMode._u64=0x8acff0f0a7008ULL;load(f::stone,f::stoneModel);assert(!o::ObserveOrthographicWorld(p,false));assert(!bank.shadow&&!o::HudTriangles(p));load(f::sheet,f::sheetModel);assert(!o::HudTriangles(p));
 load(f::shadow,f::shadowModel);for(auto&q:v)q.z=-.94f*q.w;assert(o::HudTriangles(p)); // Genuine near-plane depthless text stays HUD.
 load(f::shadow,f::shadowModel,1);assert(!bank.ProjectShadow(p,f::shadowModel));load(f::shadow,f::shadowModel,.376470625f);v[0].modify=MODIFY_XY;assert(!bank.ProjectShadow(p,f::shadowModel));v[0].modify=0;v[0].z+=.01f;assert(!bank.ProjectShadow(p,f::shadowModel));
 load(f::shadow,f::shadowModel,.376470625f);v[0].x+=.01f;assert(!bank.ProjectShadow(p,f::shadowModel));load(f::shadow,f::shadowModel,.376470625f);v[0].a=.5f;assert(!bank.ProjectShadow(p,f::shadowModel));
 load(f::shadow,f::shadowModel,.376470625f);gDP.otherMode._u64=0x88cff005049d8ULL;o::gSharedPhase.Reset();assert(!o::ObserveOrthographicWorld(p,false)&&!bank.shadow&&!bank.groundCount);
 std::cout<<"Orthographic layers PASS: captured depthless stone/sheet stay world; read-only translucent shadow lies on current ground plane; no source edits, no stale plane, opaque/modified/nonplanar rejects\n";
}
