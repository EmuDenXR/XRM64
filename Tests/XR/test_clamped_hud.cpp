#include "RMGXRNativeOverlayPolicy.h"
#include "Graphics/Context.h"
#include "fixtures/clamped_hud.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){
 namespace o=rmgxr::overlay;_putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=320;VI.height=220;gDP.colorImage.address=8106944;gDP.depthImageAddress=1552064;o::gSharedPhase.World();
 SPVertex v[6]{};graphics::Context::DrawTriangleParameters p{};p.vertices=v;p.verticesCount=6;unsigned yes=0,no=0;
 for(const auto&r:clamped_fixture::models){std::copy_n(r.p,16,&gSP.matrix.projection[0][0]);std::copy_n(r.m,16,&gSP.matrix.modelView[0][0][0]);gSP.geometryMode=r.geometry;gSP.texture.on=r.texture;gDP.otherMode._u64=r.mode;
  for(unsigned i=0;i<6;++i){v[i].x=r.clip[i][0];v[i].y=r.clip[i][1];v[i].z=r.clip[i][2];v[i].w=r.clip[i][3];v[i].a=1;}
  bool result=o::ClampedNearModelUI(p);if(result!=r.expected){std::cerr<<"model "<<r.frame<<'/'<<r.draw<<" expected "<<r.expected<<" got "<<result<<'\n';return 1;}
  if(result){++yes;assert(!o::ClampedNearModelUI(p,true));v[0].modify=MODIFY_XY;assert(!o::ClampedNearModelUI(p));v[0].modify=0;v[0].z=0;assert(!o::ClampedNearModelUI(p));v[0].z=r.clip[0][2];gSP.matrix.modelView[0][3][3]=1;assert(!o::ClampedNearModelUI(p));gSP.matrix.modelView[0][3][3]=r.m[15];}else ++no;
 }
 unsigned plates=0,others=0;
 for(const auto&r:clamped_fixture::panels){gDP.otherMode._u64=r.mode;gDP.textureImage.format=r.format;gDP.primDepth.z=r.z;auto admit=[&](bool feedback=false){return o::NearPrimitivePanelHud(r.rect[0],r.rect[1],r.rect[2],r.rect[3],true,false,feedback,r.uv);};bool result=admit();if(result!=r.expected){std::cerr<<"panel "<<r.frame<<'/'<<r.draw<<" expected "<<r.expected<<" got "<<result<<'\n';return 1;}if(result){++plates;assert(!admit(true));gDP.primDepth.z=.5f;assert(!admit());gDP.primDepth.z=r.z;float uv[8];std::copy_n(r.uv,8,uv);uv[2]+=.2f*(r.rect[2]-r.rect[0]);assert(!o::NearPrimitivePanelHud(r.rect[0],r.rect[1],r.rect[2],r.rect[3],true,false,false,uv));}else ++others;}
 assert(yes>=24&&no>50&&plates>=8&&others>100);std::cout<<"Clamped HUD PASS: "<<yes<<" captured rotating coin batches, "<<no<<" ordinary model negatives, "<<plates<<" backing rectangles and "<<others<<" font/scene/copy negatives; original Z/UV, near/modified/model/LLE/feedback guards\n";
}
