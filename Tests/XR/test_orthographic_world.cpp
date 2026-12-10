#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;namespace c=rmgxr::camera;
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403,rmgxrRoute=1;bool rmgxrScreenSpace=false;};
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");
 c::Matrix p{.00624084473f,0,0,0,0,.00833129883f,0,0,0,0,-.00221252441f,0,0,0,-.114883423f,.999893188f};
 c::Matrix m{.707092285f,-.499979496f,.499979496f,0,0,.707092285f,.707092285f,0,-.707092285f,-.499979496f,.499979496f,0,-11.3137054f,-59.8822479f,-75.8822479f,1};
 c::Matrix identity{};identity[0]=identity[5]=identity[10]=identity[15]=1;
 rmgxr::orthographic_scene::Camera camera;assert(camera.Seed(p.data(),m.data(),3000000));assert(camera.Matches(p.data(),3000000));assert(!camera.Matches(p.data(),1));
 for(float z:{-1.f,1.f})for(float y:{-1.f,1.f})for(float x:{-1.f,1.f}){const auto&i=camera.inverse;float w=i[3]*x+i[7]*y+i[11]*z+i[15];float vz=(i[2]*x+i[6]*y+i[10]*z+i[14])/w;assert(std::isfinite(vz)&&vz<0);}
 auto bad=p;bad[11]=-1;assert(!camera.Seed(bad.data(),m.data(),3));bad=p;bad[10]=-.5;assert(!camera.Seed(bad.data(),m.data(),3));bad=p;bad[0]=NAN;assert(!camera.Seed(bad.data(),m.data(),3));assert(!camera.Seed(p.data(),identity.data(),3));auto scaled=m;scaled[0]*=2;assert(!camera.Seed(p.data(),scaled.data(),3));
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=3000000;gDP.depthImageAddress=1000000;gSP.geometryMode=G_ZBUFFER;gDP.otherMode.depthCompare=gDP.otherMode.depthUpdate=1;
 for(unsigned a=0;a<2;++a)gSP.viewport.vscale[a]=gSP.viewport.vtrans[a]=a?120:160;
 std::copy(p.begin(),p.end(),&gSP.matrix.projection[0][0]);std::copy(m.begin(),m.end(),&gSP.matrix.modelView[0][0][0]);
 SPVertex v[3]{};Params draw{v,3};for(unsigned j=0;j<3;++j){v[j].x=j==1?.3f:-.3f;v[j].y=j==2?.3f:-.3f;v[j].z=-.38f-j*.035f;v[j].w=p[15];v[j].a=1;}
 assert(o::ObserveOrthographicWorld(draw,false));assert(o::gSharedPhase.depthWorld);assert(!o::HudTriangles(draw));
 std::copy(identity.begin(),identity.end(),&gSP.matrix.modelView[0][0][0]);gSP.matrix.modelView[0][3][2]=374;
 for(auto&q:v)q.z=-.942f*p[15];assert(o::HudTriangles(draw));
 for(auto&q:v)q.z=-.4f;assert(!o::HudTriangles(draw));gDP.otherMode.depthUpdate=0;assert(!o::HudTriangles(draw));
 v[0].z=-.942f*p[15];v[1].z=v[2].z=v[0].z;v[0].modify=MODIFY_XY;assert(!camera.NearPanel(draw,identity.data()));v[0].modify=0;assert(camera.NearPanel(draw,identity.data()));
 o::gSharedPhase.Reset();assert(!o::gSharedPhase.orthographicWorld.valid);assert(!o::ObserveOrthographicWorld(draw,false));
 std::copy(m.begin(),m.end(),&gSP.matrix.modelView[0][0][0]);gDP.otherMode.depthUpdate=1;assert(!o::ObserveOrthographicWorld(draw,true));draw.rmgxrScreenSpace=true;assert(!o::ObserveOrthographicWorld(draw,false));draw.rmgxrScreenSpace=false;draw.rmgxrRoute=2;assert(!o::ObserveOrthographicWorld(draw,false));draw.rmgxrRoute=1;gSP.viewport.vscale[0]=80;assert(!o::ObserveOrthographicWorld(draw,false));gSP.viewport.vscale[0]=160;assert(o::ObserveOrthographicWorld(draw,false));
 std::cout<<"Orthographic world PASS: captured tilted camera and fixed-point W; native front-facing volume, near HUD, actor/shadow/world separation, reset and admission guards\n";
}
