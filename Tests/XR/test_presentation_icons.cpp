#include "RMGXRNativeOverlayPolicy.h"
#include "Graphics/Context.h"
#include "fixtures/presentation_icons.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){namespace o=rmgxr::overlay;_putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=320;VI.height=220;gDP.colorImage.address=8106944;gDP.depthImageAddress=1552064;gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=110;
 SPVertex v[9]{};graphics::Context::DrawTriangleParameters p{};p.vertices=v;p.verticesCount=9;unsigned yes=0,no=0;
 for(const auto&r:presentation_fixture::rows){std::copy_n(r.p,16,&gSP.matrix.projection[0][0]);std::copy_n(r.m,16,&gSP.matrix.modelView[0][0][0]);gSP.geometryMode=r.geometry;gSP.texture.on=r.texture;gDP.otherMode._u64=r.mode;for(unsigned i=0;i<9;++i){v[i].x=r.clip[i][0];v[i].y=r.clip[i][1];v[i].z=r.clip[i][2];v[i].w=r.clip[i][3];v[i].a=1;}
  bool result=o::PresentationIconUI(p);if(result!=r.expected){std::cerr<<"icon "<<r.frame<<'/'<<r.draw<<" expected "<<r.expected<<" got "<<result<<'\n';return 1;}
  if(result){++yes;assert(!o::PresentationIconUI(p,true));v[0].modify=MODIFY_XY;assert(!o::PresentationIconUI(p));v[0].modify=0;gSP.matrix.projection[0][3]=.1f;assert(!o::PresentationIconUI(p));gSP.matrix.projection[0][3]=0;gSP.matrix.modelView[0][1][1]=.1f;assert(!o::PresentationIconUI(p));std::copy_n(r.m,16,&gSP.matrix.modelView[0][0][0]);}else ++no;
 }
 assert(yes>60&&no>50);std::cout<<"Presentation icons PASS: "<<yes<<" A/B/selector batches and "<<no<<" preview/scene negatives; captured clips+conservative bounds, camera/model/modified/LLE guards\n";
}
