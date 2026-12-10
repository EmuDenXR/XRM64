#include "RMGXREnvironmentMesh.h"
#include "RMGXRProjectiveSky.h"
#include "RMGXRInspectorRoutes.h"
#include "RMGXRCameraProjectionFactor.h"
#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRForcedProjection.h"
#include <GL/glcorearb.h>
#include "RMGXRBillboardMath.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace camera=rmgxr::camera;namespace overlay=rmgxr::overlay;namespace two_d=rmgxr::two_d;
bool DirectEnabled(){return true;}
#define LOG(...) ((void)0)
std::uint64_t gDirectSerial=1;
#include "NativeEnvironmentMesh.inl"
namespace billboard=rmgxr::billboard;
std::array<float,3> gHeadPositionGame{};
int ensures=0;bool EnsureTargets(){++ensures;return true;}
struct Combiner{bool usesTexture()const{return true;}} combiner;
#include "BillboardDetect.inl"
using Matrix=rmgxr::camera::Matrix;
std::array<float,4>project(const Matrix&m,const std::array<float,4>&v){std::array<float,4>o{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)o[r]+=m[c*4+r]*v[c];return o;}

int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");
 const Matrix source{0,.081451416f,1.00186157f,.999420166f,0,-2.41282654f,.0338134766f,.0337371826f,-1.81065369f,0,0,0,0,0,-60.0733185f,0};
 const Matrix combined{.736434519f,.0744094253f,.915244341f,.913013995f,0,1.4476738f,-.0202877764f,-.020242f,1.65411127f,-.0331281647f,-.40748018f,-.406487197f,0,48.2565308f,-60.749588f,-.674743652f};
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=3887104;gDP.depthImageAddress=3733504;gDP.otherMode.cycleType=G_CYC_2CYCLE;
 gSP.viewport.vscale[0]=148;gSP.viewport.vscale[1]=111;gSP.viewport.vtrans[0]=160;gSP.viewport.vtrans[1]=120;
 gDP.scissor={};gDP.scissor.ulx=12;gDP.scissor.uly=9;gDP.scissor.lrx=308;gDP.scissor.lry=231;
 gSP.texture.on=1;gSP.geometryMode=2097156;std::copy(source.begin(),source.end(),&gSP.matrix.projection[0][0]);std::copy(combined.begin(),combined.end(),&gSP.matrix.combined[0][0]);
 SPVertex vertices[6]{};struct Params{SPVertex*vertices;unsigned verticesCount=6;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403,rmgxrRoute=1;bool rmgxrScreenSpace=false;Combiner*combiner=&::combiner;}p{vertices};
 const auto panel=[&](float angle,float y){const unsigned corners[6]={0,1,2,2,1,3};for(unsigned i=0;i<6;++i){auto id=corners[i];float a=angle+(id%2)*.39269908f;auto v=project(combined,{std::round(180*std::cos(a)),y+(id/2)*60,std::round(180*std::sin(a)),1});vertices[i]={};vertices[i].x=v[0];vertices[i].y=v[1];vertices[i].z=v[2];vertices[i].w=v[3];vertices[i].a=1;}};
 auto reset=[&]{gCylindricalSky.Reset();gEnvironmentMeshes.Reset();overlay::gSharedPhase.Reset();};
 reset();unsigned accepted=0;for(unsigned side=0;side<20;++side)for(unsigned row=0;row<5;++row){panel(side*.31415926f,-180.f+row*60.f);auto proof=ObserveEnvironmentMesh(p,false);if(row<4)assert(!proof.capFill);if(row==4){assert(proof.capFill);EnvironmentDrawScope scoped(proof);assert(gCylindricalCapTriangle&&gCylindricalCapSample);}assert(proof&&proof.dma&&!proof.canvas);++accepted;overlay::gSharedPhase.World();}
 // New captured camera/scissor: same compressed cylinder, top-half source crop.
 const Matrix croppedP{-1.43083191f,0,-.614303589f,-.612808228f,0,-2.41419983f,0,0,1.10958862f,0,-.792160034f,-.790222168f,0,0,-60.0733185f,0};
 const Matrix croppedC{-1.75842273f,0,-.23900345f,-.238425553f,0,1.44849777f,0,0,-.431705415f,0,.973524213f,.971145689f,0,48.2839966f,-60.0733185f,0};
 reset();std::copy(croppedP.begin(),croppedP.end(),&gSP.matrix.projection[0][0]);std::copy(croppedC.begin(),croppedC.end(),&gSP.matrix.combined[0][0]);

 // Regenerate identical synthetic object positions using the new captured C.
 for(unsigned i=0;i<6;++i){unsigned id=std::array<unsigned,6>{0,1,2,2,1,3}[i];float angle=(id%2)*.39269908f;auto q=project(croppedC,{std::round(180*std::cos(angle)),-60.f+(id/2)*60.f,std::round(180*std::sin(angle)),1});vertices[i].x=q[0];vertices[i].y=q[1];vertices[i].z=q[2];vertices[i].w=q[3];}
 gDP.scissor.lry=120;assert(ObserveCylindricalSky(p,false));overlay::gSharedPhase.World();unsigned crops=0;
 for(unsigned top=9;top<231;++top)for(unsigned bottom=top+1;bottom<=231;++bottom){gDP.scissor.uly=top;gDP.scissor.lry=bottom;assert(ObserveCylindricalSky(p,false));++crops;}
 assert(crops==24753); // All positive integer source bands in the main aperture.
 gDP.scissor.ulx=120;gDP.scissor.lrx=140;gDP.scissor.uly=10;gDP.scissor.lry=11;assert(ObserveCylindricalSky(p,false));
 const float scale[2]={148,111},centre[2]={160,120};
 assert(!rmgxr::cylindrical_sky::Aperture(320,240,scale,centre,{0,0,320,240}));
 assert(!rmgxr::cylindrical_sky::Aperture(320,240,scale,centre,{12,9,308,9}));
 assert(!rmgxr::cylindrical_sky::Aperture(320,240,scale,centre,{12,NAN,308,120}));
 std::copy(source.begin(),source.end(),&gSP.matrix.projection[0][0]);std::copy(combined.begin(),combined.end(),&gSP.matrix.combined[0][0]);
 gDP.scissor.ulx=12;gDP.scissor.uly=9;gDP.scissor.lrx=308;gDP.scissor.lry=231;
 // Same captured projection/model, both W signs and all azimuths. No frame history.
 auto reject=[&]{reset();panel(0,-60);};
 reject();gDP.otherMode.depthCompare=1;assert(!ObserveCylindricalSky(p,false));gDP.otherMode.depthCompare=0;
 reject();gDP.otherMode.depthUpdate=1;assert(!ObserveCylindricalSky(p,false));gDP.otherMode.depthUpdate=0;
 reject();gSP.geometryMode|=G_LIGHTING;assert(!ObserveCylindricalSky(p,false));gSP.geometryMode=2097156;
 reject();gSP.viewport.vscale[0]=-62;assert(!ObserveCylindricalSky(p,false));gSP.viewport.vscale[0]=148;
 reject();overlay::gSharedPhase.World();assert(!ObserveCylindricalSky(p,false));
 reject();vertices[0].x+=3;assert(!ObserveCylindricalSky(p,false));
 reject();vertices[0].a=.5f;assert(!ObserveCylindricalSky(p,false));
 reject();vertices[0].modify=MODIFY_XY;assert(!ObserveCylindricalSky(p,false));
 reject();vertices[0].x=NAN;assert(!ObserveCylindricalSky(p,false));
 reject();p.rmgxrRoute=2;assert(!ObserveCylindricalSky(p,false));p.rmgxrRoute=1;
 reject();gDP.colorImage.address=gDP.depthImageAddress;assert(!ObserveCylindricalSky(p,false));gDP.colorImage.address=3887104;
 reject();assert(ObserveCylindricalSky(p,false));gDP.otherMode.depthUpdate=1;assert(!ObserveCylindricalSky(p,false));gDP.otherMode.depthUpdate=0;assert(!ObserveCylindricalSky(p,false));
 rmgxr::cylindrical_sky::Frame f;assert(f.Read(source,combined));
 auto moved=combined;moved[12]+=100;assert(!f.Read(source,moved));auto shear=combined;shear[0]+=.2f;assert(!f.Read(source,shear));
 auto world=source;world[12]=100;assert(!f.Read(world,combined));
 std::cout<<"Cylindrical sky PASS: captured P/C/inset state with100synthetic integer-quantized radial quads +24753 source clip bands with new captured P/C across azimuths and heights; near-centred compressed cylinder angular, no Z/alpha/modified/secondary/aux/world/shear/translation/history leaks. Upper opening rim/sample scope pass; lower bands do not seed cap. Original game vertices not captured.\n";
}
