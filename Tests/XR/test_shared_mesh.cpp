#include <cassert>
#include <iostream>
#include <limits>
#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRBackdropMath.h"
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;namespace b=rmgxr::backdrop;namespace c=rmgxr::camera;
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements;unsigned elementsCount;unsigned elementsType=0x1403;};
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=0x34000;gDP.depthImageAddress=0x5d5600;gSP.geometryMode=0x200004;
 auto*p=&gSP.matrix.projection[0][0];std::fill(p,p+16,0);p[0]=.0062561035f;p[5]=-.0083618164f;p[10]=-.000045776367f;p[12]=-1;p[13]=1;p[15]=1;
 const float x[]={-320,320,-320,320,320,-320,320,-320},y[]={0,0,480,480,500,500,800,800};
 SPVertex v[8]{};for(int i=0;i<8;++i){v[i].x=p[0]*(x[i]+160)-1;v[i].y=p[5]*(y[i]-336)+1;v[i].z=p[10]*-10;v[i].w=1;v[i].modify=MODIFY_RGBA;}
 uint16_t indices[]={0,1,3,0,3,2,2,3,4,2,4,5,5,4,6,5,6,7};Params args{v,8,indices,18};unsigned checks=0;
 assert(!o::HudTriangles(args));assert(o::SharedBackdropTriangles(args));checks+=2;
 o::gSharedPhase.World();assert(!o::SharedBackdropTriangles(args));o::gSharedPhase.Reset();++checks;
 gDP.otherMode.depthCompare=1;assert(!o::SharedBackdropTriangles(args));gDP.otherMode.depthCompare=0;gDP.otherMode.depthUpdate=1;assert(!o::SharedBackdropTriangles(args));gDP.otherMode.depthUpdate=0;checks+=2;
 v[2].z+=.1f;assert(!o::SharedBackdropTriangles(args));v[2].z-=.1f;v[0].modify|=MODIFY_XY;assert(!o::SharedBackdropTriangles(args));v[0].modify=MODIFY_RGBA;checks+=2;
 indices[3]=99;assert(!o::SharedBackdropTriangles(args));indices[3]=0;args.elementsType=0x1405;assert(!o::SharedBackdropTriangles(args));args.elementsType=0x1403;checks+=2;
 v[2].x=std::numeric_limits<float>::infinity();assert(!o::SharedBackdropTriangles(args));v[2].x=v[0].x;++checks;
 for(auto&vertex:v){vertex.x*=.1f;vertex.y*=.1f;}assert(!o::SharedBackdropTriangles(args));++checks;
 // A single triangle continues an already proved flat source composition.
 o::gSharedPhase.Reset();SPVertex tri[3]{};
 for(unsigned i=0;i<3;++i){tri[i].x=(i==1)?.4f:-.4f;tri[i].y=(i==2)?.4f:-.4f;tri[i].z=.744613647f;tri[i].w=tri[i].a=1;}
 Params one{tri,3,nullptr,0};assert(!o::SharedBackdropTriangles(one));o::gSharedPhase.Backdrop();assert(o::SharedBackdropTriangles(one));
 tri[2].z+=.1f;assert(!o::SharedBackdropTriangles(one));tri[2].z-=.1f;
 gDP.otherMode.depthCompare=1;assert(!o::SharedBackdropTriangles(one));gDP.otherMode.depthCompare=0;
 o::gSharedPhase.World();assert(!o::SharedBackdropTriangles(one));o::gSharedPhase.Reset();
 // Captured tilted grass-panel bounds: slight coplanar Z slope, constant W.
 SPVertex slope[6]{};const float sx[]{-1.09214783f,-.280838013f,-1.09214783f,-.280838013f,-.280838013f,-1.09214783f};
 const float sy[]{-.633178711f,-.633178711f,-.354265302f,-.633178711f,-.354265302f,-.354265302f};
 for(unsigned i=0;i<6;++i){slope[i].x=sx[i];slope[i].y=sy[i];slope[i].z=sy[i]<-.5f?.873550415f:.869264483f;slope[i].w=slope[i].a=1;}
 Params tilted{slope,6,nullptr,0};o::gSharedPhase.Reset();assert(!o::SharedBackdropTriangles(tilted));o::gSharedPhase.Backdrop();assert(o::SharedBackdropTriangles(tilted));
 slope[4].z+=.003f;assert(!o::SharedBackdropTriangles(tilted));slope[4].z-=.003f;
 slope[0].w=2;assert(!o::SharedBackdropTriangles(tilted));slope[0].w=1;
 gDP.otherMode.depthUpdate=1;assert(!o::SharedBackdropTriangles(tilted));gDP.otherMode.depthUpdate=0;o::gSharedPhase.Reset();
 // Larger captured startup tilt (.03121 depth span) is the same affine panel family.
 for(unsigned i=0;i<6;++i)slope[i].z=sy[i]<-.5f?.873550415f:.904761255f;
 o::gSharedPhase.Backdrop();assert(o::SharedBackdropTriangles(tilted));
 slope[4].z+=.003f;assert(!o::SharedBackdropTriangles(tilted));slope[4].z-=.003f;o::gSharedPhase.Reset();
 b::LensCache cache;c::Matrix inverse{},out{},lens{};lens[0]=lens[5]=1;lens[10]=-1.02f;lens[11]=-1;lens[14]=-2.02f;assert(c::InversePerspective(lens.data(),inverse));assert(!cache.Get(1,out));cache.Observe(1,inverse);assert(cache.Get(1,out)&&out==inverse);assert(!cache.Get(2,out));assert(!cache.Get(1,out));cache.Observe(3,inverse);cache.Reset();assert(!cache.Get(3,out));checks+=6;
 std::cout<<checks<<" shared mesh checks PASS: observed eight-vertex oversized gradient plane admitted; ordinary HUD bounds reject it; late/depth/modified/noncoplanar/nonfinite/index/small-ui guards; lens cache empty, same ROM, ROM switch and session reset\n";
}
