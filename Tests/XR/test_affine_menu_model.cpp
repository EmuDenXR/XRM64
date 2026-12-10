#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;
struct Params{SPVertex*vertices=nullptr;unsigned verticesCount=0;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403;bool rmgxrScreenSpace=false,rmgxrScreenBackdrop=false;};
const float headerP[]={.00624084473f,0,0,0,0,.00833129883f,0,0,0,0,-.000396728516f,0,0,0,-.937667847f,1};
const float logoP[]={.00624084473f,0,0,0,0,.00755062094f,-.000167660415f,0,0,-.00352086872f,-.000359553378f,0,0,-.151014328f,-.937488377f,1};
struct Batch{unsigned count;float x0,y0,x1,y1,z0,z1;};
const Batch capture[]={{12,-0.189283013f,-0.317864299f,0.198520109f,0.187502474f,-0.937807679f,-0.921553433f},{24,-0.198520109f,-0.421524495f,0.0982978791f,0.18229124f,-0.948393524f,-0.92658323f},{30,-0.0147793442f,-0.536649406f,0.282038629f,0.0671663284f,-0.958767295f,-0.933310032f},{24,-0.077976279f,-0.43298921f,0.189283013f,0.0723775625f,-0.948925734f,-0.921021223f},{30,-0.282038629f,-0.536649406f,-0.0147793442f,0.0838422775f,-0.958767295f,-0.931607068f},{24,-0.282038629f,-0.0836121514f,0.282038629f,0.23462075f,-0.958767295f,-0.926269114f}};
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");
 auto setup=[](){VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=2250752;gDP.depthImageAddress=1943552;gSP.texture.on=1;gSP.geometryMode=2098181;gSP.textureTile[0]=&gDP.tiles[0];gDP.tiles[0].textureMode=TEXTUREMODE_NORMAL;
  gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;gDP.scissor.ulx=0;gDP.scissor.uly=46;gDP.scissor.lrx=320;gDP.scissor.lry=193;o::gSharedPhase.Reset();};
 auto seed=[](){std::copy(headerP,headerP+16,&gSP.matrix.projection[0][0]);gDP.otherMode._u64=0x982c3f0c184240ULL;SPVertex v[6]{};for(unsigned i=0;i<6;++i){v[i].x=i&1?.499267578f:-.499267578f;v[i].y=i&2?.533203125f:.299926758f;v[i].z=-.937667847f;v[i].w=1;v[i].a=0;}Params p{v,6};assert(o::HudTriangles(p));assert(o::gSharedPhase.affineModelUiScope==o::DmaMenuScope());};
 auto model=[](){std::copy(logoP,logoP+16,&gSP.matrix.projection[0][0]);gDP.otherMode._u64=0x982c3f0c192478ULL;gSP.geometryMode=2229253;};
 setup();seed();model();SPVertex vertices[64]{};Params params{vertices,0};
 for(const auto&b:capture){params.verticesCount=b.count;for(unsigned i=0;i<b.count;++i){auto&v=vertices[i];v.x=i&1?b.x1:b.x0;v.y=i&2?b.y1:b.y0;v.z=i&1?b.z1:b.z0;v.w=1;v.a=1;}assert(!o::PixelUI());assert(o::AffinePixelModelUI(params)&&o::HudTriangles(params));}
 assert(!o::gSharedPhase.world&&!o::gSharedPhase.PureRaster());
 auto good=[&]{return o::AffinePixelModelUI(params);};assert(good());
 o::gSharedPhase.affineModelUiScope=0;assert(!good());seed();model();assert(good());
 o::gSharedPhase.World();assert(!good());setup();seed();model();
 ++gDP.colorImage.address;assert(!good());--gDP.colorImage.address;gDP.scissor.uly+=3;assert(!good());gDP.scissor.uly-=3;
 gSP.viewport.vtrans[0]=100;assert(!good());gSP.viewport.vtrans[0]=160;
 auto*m=&gSP.matrix.projection[0][0];m[11]=-1;assert(!good());std::copy(logoP,logoP+16,m);m[4]=.003f;assert(!good());std::copy(logoP,logoP+16,m);m[0]*=2;assert(!good());std::copy(logoP,logoP+16,m);
 gDP.otherMode.depthCompare=0;assert(!good());gDP.otherMode.depthCompare=1;gDP.otherMode.depthUpdate=0;assert(!good());gDP.otherMode.depthUpdate=1;
 gSP.geometryMode|=G_FOG;assert(!good());gSP.geometryMode&=~G_FOG;gDP.colorImage.address=gDP.depthImageAddress;assert(!good());gDP.colorImage.address=2250752;
 vertices[0].w=2;assert(!good());vertices[0].w=1;vertices[0].x=INFINITY;assert(!good());vertices[0].x=-.28f;vertices[0].modify=MODIFY_XY;assert(!good());vertices[0].modify=0;
 vertices[0].a=.4f;assert(good());vertices[0].a=1;vertices[0].x=-.99f;assert(!good());vertices[0].x=-.28f;
 u16 bad[]={64,0,1};params.elements=bad;params.elementsCount=3;assert(!good());params.elements=nullptr;params.elementsCount=0;
 o::gSharedPhase.Reset();assert(!good());
 std::cout<<"Affine menu model PASS: actual header seed/P/scissor and six captured model batch bounds; no perspective recovery; current target UI continuity; varying Z/alpha retained; world/foreign/no-seed/skew/scale/depth/viewport/index/NaN guards. Bounds fixture vertices synthetic.\n";
}
