#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRCameraProjectionFactor.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");
 namespace o=rmgxr::overlay;namespace c=rmgxr::camera;
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=2097152;gDP.depthImageAddress=1024;
 gDP.otherMode.cycleType=G_CYC_FILL;gDP.otherMode.depthSource=G_ZS_PIXEL;
 gDP.scissor.ulx=12;gDP.scissor.uly=8;gDP.scissor.lrx=308;gDP.scissor.lry=232;
 for(int y=8;y<232;++y)assert(o::SharedFillRow(12,y,308,y+1));
 assert(!o::SharedPixelBackdrop(12,8,308,9));
 assert(!o::SharedFillRow(12,8,308,232));assert(!o::SharedFillRow(12,8,44,9));
 gDP.colorImage.address=1024;assert(!o::SharedFillRow(12,8,308,9));gDP.colorImage.address=2097152;
 o::gSharedPhase.World();assert(!o::SharedFillRow(12,8,308,9));o::gSharedPhase.Reset();
 gDP.otherMode.depthCompare=1;assert(!o::SharedFillRow(12,8,308,9));gDP.otherMode.depthCompare=0;
 c::Matrix p{1.11442566f,-1.13842773f,-.589294434f,-.586990356f,0,1.77145386f,-.645172119f,-.642654419f,-1.32858276f,-.954925537f,-.494308472f,-.492370605f,0,0,369.50293f,400};
 c::Matrix inv{};assert(c::InverseCameraProjection(p.data(),inv,true));
 p={};p[0]=1/inv[0];p[5]=1/inv[5];p[11]=-1;p[10]=-1.01f;p[14]=-20;assert(c::InversePerspective(p.data(),inv));
 float scale[]{160,120,0};
 for(const auto centre: {std::array<float,3>{57,57,0},std::array<float,3>{257,193,0},std::array<float,3>{160,120,0}}){
  auto d=rmgxr::raster_mapping::FullViewportOffset(scale,centre.data(),320,240);
  c::Matrix shift{};shift[0]=shift[5]=shift[10]=shift[15]=1;shift[12]=d[0];shift[13]=d[1];
  auto composite=c::Multiply(p,c::Multiply(inv,shift));
  float v[]{0,0,369.50293f,400},out[4]{};for(int r=0;r<4;++r)for(int k=0;k<4;++k)out[r]+=composite[k*4+r]*v[k];
  assert(std::abs((out[0]/out[3]+1)*160-centre[0])<.02f);
  assert(std::abs((1-out[1]/out[3])*120-centre[1])<.02f);
 }
 float local[]{20,20,0},centre[]{57,57,0};auto d=rmgxr::raster_mapping::FullViewportOffset(local,centre,320,240);assert(d[0]==0&&d[1]==0);
 std::cout<<"Viewport placement and 224 captured FILL rows PASS; depth/late/local viewport guards retained\n";
}
