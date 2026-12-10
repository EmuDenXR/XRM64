#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRInspectorRoutes.h"
#include "RMGXRForcedProjection.h"
#include "RMGXRProjectiveSky.h"
#include "cinematic_environment_fixture.h"
#include <GL/glcorearb.h>
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace camera=rmgxr::camera;namespace overlay=rmgxr::overlay;namespace two_d=rmgxr::two_d;
bool DirectEnabled(){return true;}
#define LOG(...) ((void)0)
uint64_t gDirectSerial=1;
#include "NativeEnvironmentMesh.inl"
struct Combiner{bool usesTexture()const{return true;}} combiner;
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403,rmgxrRoute=1;bool rmgxrScreenSpace=false;Combiner*combiner=&::combiner;};
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=3000000;gDP.depthImageAddress=1000000;
 gSP.texture.on=1;gSP.geometryMode=0x200204;gDP.otherMode._u64=0x18ac000f0a4000ULL;gDP.textureImage.format=G_IM_FMT_CI;
 gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;gDP.scissor.ulx=0;gDP.scissor.uly=32;gDP.scissor.lrx=320;gDP.scissor.lry=208;
 SPVertex vertices[6]{};Params p{vertices,6};
 for(const auto&sample:cinematic_fixture::samples){
  std::copy(sample.projection.begin(),sample.projection.end(),&gSP.matrix.projection[0][0]);std::copy(sample.combined.begin(),sample.combined.end(),&gSP.matrix.combined[0][0]);
  for(unsigned k=0;k<6;++k){vertices[k].x=sample.clip[k][0];vertices[k].y=sample.clip[k][1];vertices[k].z=sample.clip[k][2];vertices[k].w=sample.clip[k][3];vertices[k].a=1;}
  auto reset=[&]{gEnvironmentMeshes.Reset();overlay::gSharedPhase.Reset();};reset();auto proof=ObserveEnvironmentMesh(p,false);assert(proof.active&&!proof.canvas&&!proof.cameraBackdrop);
  reset();gDP.otherMode.depthCompare=1;assert(!ObserveEnvironmentMesh(p,false));gDP.otherMode.depthCompare=0;
  reset();gSP.matrix.combined[3][0]+=2;assert(!ObserveEnvironmentMesh(p,false));gSP.matrix.combined[3][0]-=2;
  reset();gDP.scissor.uly=30;assert(!ObserveEnvironmentMesh(p,false));gDP.scissor.uly=32;
  reset();gDP.scissor.uly=90;gDP.scissor.lry=150;assert(!ObserveEnvironmentMesh(p,false));gDP.scissor.uly=32;gDP.scissor.lry=208;
  reset();p.rmgxrScreenSpace=true;assert(!ObserveEnvironmentMesh(p,false));p.rmgxrScreenSpace=false;
  reset();gDP.colorImage.width=64;assert(!ObserveEnvironmentMesh(p,false));gDP.colorImage.width=320;
  reset();gSP.geometryMode|=G_ZBUFFER;assert(!ObserveEnvironmentMesh(p,false));gSP.geometryMode&=~G_ZBUFFER;
  reset();assert(ObserveEnvironmentMesh(p,false));gDP.otherMode.depthUpdate=1;assert(!ObserveEnvironmentMesh(p,false));gDP.otherMode.depthUpdate=0;assert(!ObserveEnvironmentMesh(p,false));
 }
 std::cout<<"Cinematic environment PASS: three captured camera/mesh pairs, 320x240 viewport and32px symmetric source bars; camera-origin sky accepted; finite-object, depth, crop, target, screen-space and world-transition negatives\n";
}
