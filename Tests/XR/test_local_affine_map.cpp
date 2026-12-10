#include "RMGXRNativeOverlayPolicy.h"
#include "fixtures/local_affine_map.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403;};
int main(){namespace o=rmgxr::overlay;_putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=3887104;gDP.depthImageAddress=1310720;gDP.otherMode._u64=0x82cff00504340ULL;gSP.geometryMode=1024;gSP.texture.on=1;std::copy_n(localMapProjection,16,&gSP.matrix.projection[0][0]);gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;gDP.scissor.ulx=197;gDP.scissor.uly=143;gDP.scissor.lrx=277;gDP.scissor.lry=223;o::gSharedPhase.World();
 SPVertex vertices[4096]{};Params p{vertices,0};
 for(auto batch:localMapBatches){assert(batch.count<=4096);p.verticesCount=batch.count;for(unsigned i=0;i<batch.count;++i){auto&v=vertices[i];v.x=i&1?batch.x1:batch.x0;v.y=i&2?batch.y1:batch.y0;v.z=i&1?batch.z1:batch.z0;v.w=1;v.a=1;}assert(o::LocalAffineMapUI(p)&&o::HudTriangles(p));}
 auto admit=[&]{return o::LocalAffineMapUI(p);};gDP.otherMode.depthCompare=1;assert(!admit());gDP.otherMode.depthCompare=0;gDP.otherMode.depthUpdate=1;assert(!admit());gDP.otherMode.depthUpdate=0;
 gSP.geometryMode|=G_FOG;assert(!admit());gSP.geometryMode=1024;gDP.scissor.ulx=0;gDP.scissor.lrx=320;assert(!admit());gDP.scissor.ulx=197;gDP.scissor.lrx=277;
 gSP.matrix.projection[0][3]=.1f;assert(!admit());gSP.matrix.projection[0][3]=0;gSP.matrix.projection[0][0]*=2;assert(!admit());std::copy_n(localMapProjection,16,&gSP.matrix.projection[0][0]);
 vertices[0].w=2;assert(!admit());vertices[0].w=1;vertices[0].modify=MODIFY_XY;assert(!admit());vertices[0].modify=0;gDP.colorImage.address=gDP.depthImageAddress;assert(!admit());gDP.colorImage.address=3887104;assert(!o::LocalAffineMapUI(p,true));o::gSharedPhase.Reset();assert(!admit());
 std::cout<<"Local affine map PASS:71captured batch bounds/depth ranges under measured rotated pixel lens and80x80scissor; late/main/depth/fog/perspective/lens/W/edited/LLE guards; vertices synthetic\n";
}
