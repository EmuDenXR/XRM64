#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRManualDraw.h"
#include "RMGXRSplitRasterBase.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace rmgxr::native_stereo_probe {namespace two_d=::rmgxr::two_d;
#include "NativeSplitRasterObserve.inl"
}
struct Params{bool texrect=false,rmgxrCopyPass=false,rmgxrCpuPresentation=false;SPVertex*vertices;unsigned verticesCount=4;};
int main(){namespace o=rmgxr::overlay;namespace n=rmgxr::native_stereo_probe;using rmgxr::split_base::Plane;
 _putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=1234;gDP.depthImageAddress=999;gDP.colorImage.size=G_IM_SIZ_16b;gDP.otherMode._u64=0xb8ac3f00000000ULL;
 gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;
 SPVertex v[4]{};Params p{false,false,false,v};auto&pair=o::gSharedPhase.splitBase;
 const std::array<float,4>top{.322580636f,.580645144f,.774193525f,1},bottom{.290322572f,.516129017f,.516129017f,1};
 auto row=[&](float y0,float y1,bool upper){v[0].x=0;v[0].y=y0;v[3].x=320;v[3].y=y1;const auto&c=upper?top:bottom;gDP.rectColor.r=c[0];gDP.rectColor.g=c[1];gDP.rectColor.b=c[2];gDP.rectColor.a=c[3];gDP.fillColor.color=upper?1420907697U:1277250593U;n::ObserveSplitBase(p);};
 row(0,73,true);assert(pair.first&&!pair.complete);row(73,240,false);assert(pair.complete&&pair.top==top&&pair.bottom==bottom);
 pair.Reset();row(0,73,true);row(74,240,false);assert(!pair.complete);
 pair.Reset();row(0,73,true);gDP.colorImage.address++;row(73,240,false);assert(!pair.complete);gDP.colorImage.address--;
 pair.Reset();row(0,73,true);gDP.otherMode.depthCompare=1;row(73,240,false);assert(!pair.complete);gDP.otherMode.depthCompare=0;
 pair.Reset();row(0,73,true);gDP.scissor.lrx=300;row(73,240,false);assert(!pair.complete);gDP.scissor.lrx=320;
 pair.Reset();gDP.fillColor.color=0x11112222;v[0].y=0;v[3].y=73;n::ObserveSplitBase(p);assert(!pair.first);
 pair.Reset();row(0,73,true);p.texrect=true;n::ObserveSplitBase(p);p.texrect=false;row(73,240,false);assert(!pair.complete);
 pair.Reset();o::gSharedPhase.world=true;row(0,73,true);row(73,240,false);assert(!pair.complete);o::gSharedPhase.Reset();
 rmgxr::camera::Matrix lens{1.6f,0,0,0,0,2.1f,0,0,0,0,-1.01f,-1,0,0,-20,0},inverse;
 assert(rmgxr::camera::InversePerspective(lens.data(),inverse));std::array<float,3>a{},b{};const float split=1-2*73.f/240;
 assert(Plane(inverse,lens,split,a));assert(a[1]>0&&std::abs(-a[2]/a[1]-split)<1e-5f);
 for(float x:{-100.f,0.f,100.f})for(float y:{-50.f,0.f,50.f}){rmgxr::camera::Matrix t{};t[0]=t[5]=t[10]=t[15]=1;t[12]=x;t[13]=y;t[14]=33;assert(Plane(inverse,rmgxr::camera::Multiply(lens,t),split,b));for(unsigned k=0;k<3;++k)assert(std::abs(a[k]-b[k])<1e-5f);}
 rmgxr::camera::Matrix bad{};assert(!Plane(inverse,bad,split,b));assert(!Plane(inverse,lens,NAN,b));
 std::cout<<"Split raster base PASS: captured two FILL colours/coverage; gap/foreign/depth/pattern/scissor/interleaving/late negatives; source boundary and translation/IPD invariance\n";
}
