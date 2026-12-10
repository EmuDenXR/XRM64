#include "RMGXRNativeOverlayPolicy.h"
#include "orthographic_props_fixture.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace f=ortho_props_fixture;namespace o=rmgxr::overlay;
struct Params{SPVertex*vertices;unsigned verticesCount=6;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403,rmgxrRoute=1;bool rmgxrScreenSpace=false;};
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=3887104;gDP.depthImageAddress=1024;gSP.geometryMode=2097669;gSP.texture.on=1;gDP.otherMode._u64=0x8acff00552038ULL;
 std::copy_n(f::projection,16,&gSP.matrix.projection[0][0]);for(unsigned a=0;a<2;++a)gSP.viewport.vscale[a]=gSP.viewport.vtrans[a]=a?120:160;
 SPVertex v[6]{};Params p{v};auto load=[&](const float(&q)[6][4],const float*m){std::copy_n(m,16,&gSP.matrix.modelView[0][0][0]);for(unsigned i=0;i<6;++i){v[i]={};v[i].x=q[i][0];v[i].y=q[i][1];v[i].z=q[i][2];v[i].w=q[i][3];v[i].a=1;}};
 load(f::wall0,f::camera);assert(o::ObserveOrthographicWorld(p,false));load(f::wall1,f::camera);assert(o::ObserveOrthographicWorld(p,false));load(f::top0,f::camera);assert(o::ObserveOrthographicWorld(p,false));load(f::top1,f::camera);assert(o::ObserveOrthographicWorld(p,false));auto&b=o::gSharedPhase.orthographicWorld;assert(b.wallCount==1&&b.groundCount==1);
 gDP.otherMode._u64=0x8acff00553078ULL;
 load(f::book,f::bookModel);auto source=v[0];assert(o::ObserveOrthographicWorld(p,false));assert(b.decal&&!b.shadow&&!o::HudTriangles(p));assert(std::abs(b.shadowDepth[2])<.0001f&&b.shadowDepth[6]>.2f);assert(v[0].x==source.x&&v[0].z==source.z);
 load(f::antenna,f::antennaModel);assert(o::ObserveOrthographicWorld(p,false));assert(!b.decal&&!b.shadow);
 gDP.otherMode._u64=0x8acff00553048ULL;load(f::calendar,f::calendarModel);assert(!o::ObserveOrthographicWorld(p,false));assert(b.decal&&!b.shadow&&!o::HudTriangles(p));assert(b.shadowDepth[2]<-.4f&&b.shadowDepth[6]<-.2f);
 gDP.otherMode._u64=0x8acff00553078ULL;
 load(f::actor,f::actorModel);assert(o::ObserveOrthographicWorld(p,false));assert(!b.decal&&!b.shadow);
 load(f::calendar,f::calendarModel);v[0].modify=MODIFY_XY;assert(!b.ProjectShadow(p,f::calendarModel,true));v[0].modify=0;v[0].z+=.01f;assert(!b.ProjectShadow(p,f::calendarModel,true));load(f::calendar,f::calendarModel);for(auto&q:v)q.z=-.94f*q.w;assert(!b.ProjectShadow(p,f::calendarModel,true));
 load(f::calendar,f::calendarModel);o::gSharedPhase.Reset();assert(!b.ProjectShadow(p,f::calendarModel,true));assert(!b.wallCount&&!b.groundCount);
 std::cout<<"Orthographic props PASS: captured square book -> tabletop; parallel calendar -> wall; tall actor and antenna unchanged; source data unchanged; near HUD, modified, nonplanar and stale surface rejected\n";
}
