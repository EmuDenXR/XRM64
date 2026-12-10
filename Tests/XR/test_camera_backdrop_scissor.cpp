#include "RMGXREnvironmentMesh.h"
#include "RMGXRProjectiveSky.h"
#include "RMGXRInspectorRoutes.h"
#include "RMGXRCameraProjectionFactor.h"
#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRForcedProjection.h"
#include <GL/glcorearb.h>
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace camera=rmgxr::camera;namespace overlay=rmgxr::overlay;namespace two_d=rmgxr::two_d;
bool DirectEnabled(){return true;}
#define LOG(...) ((void)0)
std::uint64_t gDirectSerial=1;
#include "NativeEnvironmentMesh.inl"
using Matrix=camera::Matrix;
std::array<float,4>point(const Matrix&m,const std::array<float,4>&v){std::array<float,4>o{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)o[r]+=m[c*4+r]*v[c];return o;}
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=0x200000;gDP.depthImageAddress=0x1000;
 Matrix p{1.81065369f,0,0,0,0,2.41419983f,0,0,0,0,-1.00250244f,-1,0,0,-20.0250244f,0},mv{};mv[0]=mv[5]=mv[10]=mv[15]=1;mv[14]=-300;
 std::copy(p.begin(),p.end(),&gSP.matrix.projection[0][0]);std::copy(mv.begin(),mv.end(),&gSP.matrix.modelView[0][0][0]);auto combined=camera::Multiply(p,mv);std::copy(combined.begin(),combined.end(),&gSP.matrix.combined[0][0]);
 gSP.texture.on=1;gSP.matrix.modelViewi=0;gSP.geometryMode=2098180;gDP.otherMode.depthSource=G_ZS_PIXEL;
 gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;
 gDP.scissor.ulx=gDP.scissor.uly=8;gDP.scissor.lrx=312;gDP.scissor.lry=232;
 SPVertex vertices[9]{};std::array<rmgxr::camera_backdrop::Point,9>evidence{};
 // Frame8485 upper cover: W300..2372, view plane
 // .999566912*y-.0294276828*z-132.774639=0.
 for(unsigned i=0;i<9;++i){const float z=(i%3==0?0.f:i%3==1?-800.f:-2072.f),x=(i<3?-1200.f:i<6?1200.f:0.f),y=(132.774639f+.0294276828f*(z-300))/.999566912f;const auto v=point(combined,{x,y,z,1});vertices[i].x=v[0];vertices[i].y=v[1];vertices[i].z=v[2];vertices[i].w=v[3];vertices[i].a=1;evidence[i]={v[0],v[1],v[2],v[3],1,0};}
 const float requiredTop=(120.f-8)/120;
 assert(!rmgxr::camera_backdrop::Cover(p.data(),mv.data(),evidence.data(),9)); // Old full-NDC-top rule fails.
 assert(rmgxr::camera_backdrop::Cover(p.data(),mv.data(),evidence.data(),9,requiredTop));
 struct Params{SPVertex*vertices;unsigned verticesCount=9;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403,rmgxrRoute=0;bool rmgxrScreenSpace=false;}draw{vertices};
 overlay::gSharedPhase.Reset();gDP.colorImage.address+=0x10000;overlay::gSharedPhase.World();overlay::gSharedPhase.depthWorld=true;overlay::gSharedPhase.ObserveWorldScope(overlay::DmaMenuScope(),true);gDP.colorImage.address-=0x10000;
 const auto proof=ObserveCameraBackdrop(draw,false);assert(proof.active&&proof.cameraBackdrop&&!proof.canvas);
 {EnvironmentDrawScope scoped(proof);assert(gCameraBackdropDraw&&gEnvironmentDraw);}
 assert(!gCameraBackdropDraw&&!gEnvironmentDraw);
 assert(!overlay::CameraBackdropRaster(69,0,196,67,true,false,false)); // Native geometry must actually observe the target.
 overlay::gSharedPhase.World();overlay::gSharedPhase.geometry=true;overlay::gSharedPhase.ObserveWorldScope(overlay::DmaMenuScope(),false);
 assert(ObserveCameraBackdrop(draw,false));assert(overlay::CameraBackdropActive());assert(overlay::CameraBackdropRaster(69,0,196,67,true,false,false));
 assert(!overlay::CameraBackdropRaster(69,0,196,67,true,false,true));
 assert(overlay::CameraBackdropRaster(66,26,193,153,true,false,false)); // Captured sun rect.
 gDP.scissor.uly=0;assert(!overlay::CameraBackdropActive());assert(!overlay::CameraBackdropRaster(66,26,193,153,true,false,false));assert(!ObserveCameraBackdrop(draw,false));gDP.scissor.uly=8;
 gSP.viewport.vtrans[0]=161;assert(!overlay::CameraBackdropActive());gSP.viewport.vtrans[0]=160;assert(overlay::CameraBackdropActive());

 gSP.matrix.modelView[0][3][0]=1;assert(!overlay::CameraBackdropActive());assert(!overlay::CameraBackdropRaster(69,0,196,67,true,false,false));gSP.matrix.modelView[0][3][0]=0;
 gDP.colorImage.width=160;assert(!overlay::CameraBackdropRaster(69,0,196,67,true,false,false));gDP.colorImage.width=320;
 const auto savedDepth=gDP.depthImageAddress;gDP.depthImageAddress=gDP.colorImage.address;assert(!overlay::CameraBackdropRaster(69,0,196,67,true,false,false));gDP.depthImageAddress=savedDepth;

 overlay::gSharedPhase.ObserveWorldScope(overlay::DmaMenuScope(),true);assert(!ObserveCameraBackdrop(draw,false));assert(!overlay::CameraBackdropActive());assert(!overlay::CameraBackdropRaster(69,0,196,67,true,false,false));
 overlay::gSharedPhase.Reset();assert(!overlay::CameraBackdropRaster(69,0,196,67,true,false,false));
 draw.rmgxrRoute=2;assert(!ObserveCameraBackdrop(draw,false));draw.rmgxrRoute=0;
 assert(!ObserveCameraBackdrop(draw,true));gDP.otherMode.depthUpdate=1;assert(!ObserveCameraBackdrop(draw,false));gDP.otherMode.depthUpdate=0;
 gSP.geometryMode|=G_LIGHTING;assert(!ObserveCameraBackdrop(draw,false));gSP.geometryMode&=~G_LIGHTING;
 gSP.matrix.combined[3][0]=1;assert(!ObserveCameraBackdrop(draw,false));gSP.matrix.combined[3][0]=combined[12];
 vertices[0].a=.5;assert(!ObserveCameraBackdrop(draw,false));vertices[0].a=1;
 vertices[0].modify=MODIFY_XY;assert(!ObserveCameraBackdrop(draw,false));vertices[0].modify=0;
 gSP.viewport.vscale[0]=80;assert(!ObserveCameraBackdrop(draw,false));gSP.viewport.vscale[0]=160;
 for(unsigned index:{0U,5U,12U}){auto bad=mv;bad[index]+=.1f;assert(!rmgxr::camera_backdrop::Cover(p.data(),bad.data(),evidence.data(),9,requiredTop));}
 auto bad=evidence;bad[0].w=NAN;assert(!rmgxr::camera_backdrop::Cover(p.data(),mv.data(),bad.data(),9,requiredTop));bad=evidence;for(auto&v:bad)v.w=300;assert(!rmgxr::camera_backdrop::Cover(p.data(),mv.data(),bad.data(),9,requiredTop));
 // Different raw depths and reciprocal W must still match the raster canvas
 // at the same source pixel, including live plane scale/offset/asymmetric eye.
 unsigned checks=0;
 for(float scale:{.3f,1.f,3.f})for(float eye:{-.03f,.03f}){
  Matrix plane{};plane[0]=scale;plane[5]=scale*.75f;plane[10]=1;plane[12]=eye+.2f;plane[13]=-.1f;plane[14]=.7f;plane[15]=1;
  const auto transform=rmgxr::camera_backdrop::Plane(plane);
  for(const auto&v:evidence){const auto actual=point(transform,{v.x,v.y,v.z,v.w});const auto reference=point(plane,{v.x/v.w,v.y/v.w,0,1});for(unsigned c=0;c<3;++c){assert(std::abs(actual[c]/actual[3]-reference[c]/reference[3])<.00001f);++checks;}}
 }
 std::cout<<"Scissored camera backdrop PASS: production proof/scope, retained XY/W canvas alignment "<<checks<<" components, both eyes/live scales; world/depth/lights/alpha/modified/local viewport/feedback/unknown-target negatives\n";
}
