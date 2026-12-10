#define RMGXR_TEST_PROOF_SCOPE
#include "fixtures/coplanar_source_continuity.h"
#include "fixtures/coplanar_source_depth.h"
#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRManualDraw.h"
#include "RMGXRInspectorRoutes.h"
#include "RMGXRScreenDepthGeometry.h"
#include "RMGXRPrimitiveClipDepth.h"
#include "RMGXRPrimitiveSurface.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace rmgxr::native_stereo_probe {
using namespace ::rmgxr;
inline screen_depth::Scene gScreenDepthScene;
inline std::uint64_t gDirectSerial=7;
bool Enabled(){return true;}bool DirectEnabled(){return true;}std::uint64_t SharedRomKey(){return 123;}
#define LOG(...) ((void)0)
#include "NativePrimitiveSurface.inl"
}
struct Combiner {bool texture=false;bool usesTile(unsigned tile)const{return texture&&tile==0;}}combiner;
struct Params {SPVertex*vertices;unsigned verticesCount=6;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403,rmgxrRoute=0;Combiner*combiner=&::combiner;};
int main(){using namespace rmgxr;using namespace native_stereo_probe;_putenv_s("RMG_XR_SHARED_2D","1");
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=3733504;gDP.depthImageAddress=1024;
 gDP.otherMode._u64=0x82c0f0055307cULL;assert(gDP.otherMode.depthCompare&&gDP.otherMode.depthUpdate&&gDP.otherMode.depthSource==G_ZS_PRIM);
 const float projections[][16]={
 {-1.7436676f,-.0632476807f,-.268371582f,-.268203735f,0,-2.402771f,.0972747803f,.0972137451f,.487930298f,-.226028442f,-.959030151f,-.958435059f,2550.93994f,-76.546402f,2447.26196f,2465.72656f},
 {-1.05464172f,-1.51786804f,-.515518188f,-.515197754f,0,-1.53018188f,.773956299f,.773468018f,1.4717865f,-1.08766174f,-.369400024f,-.369171143f,-2820.93335f,5712.1958f,2085.06543f,2103.75635f},
 {5.41046143f,-.883117676f,-.29083252f,-.290649414f,0,-7.05247498f,.371612549f,.371383667f,1.78340149f,2.67918396f,.882354736f,.88180542f,-14443.0488f,-7341.71143f,-2195.42139f,-2174.05566f}};
 const float models[][16]={
 {.0956420898f,0,-.0291900635f,0,0,.0999908447f,0,0,.0291900635f,0,.0956420898f,0,1994.79492f,-248,1907.57715f,1},
 {-.0500640869f,0,-.0865478516f,0,0,.0999908447f,0,0,.0865478516f,0,-.0500640869f,0,1640.07812f,-60,3122.93359f,1},
 {-.094909668f,0,-.0314483643f,0,0,.0999908447f,0,0,.0314483643f,0,-.094909668f,0,1640.07812f,-60,3122.93359f,1}};
 SPVertex v[6]{};Params p{v};combiner.texture=true;gDPTile tile{};tile.textureMode=TEXTUREMODE_NORMAL;gSP.textureTile[0]=&tile;
 auto vertices=[&](unsigned scene,bool vertical){const float xy[][2]={{-10,-10},{10,-10},{10,10},{-10,-10},{10,10},{-10,10}};for(unsigned i=0;i<6;++i){double local[]={xy[i][0],vertical?xy[i][1]:0,vertical?0:xy[i][1],1},world[4]{},clip[4]{};for(unsigned r=0;r<4;++r)for(unsigned k=0;k<4;++k)world[r]+=models[scene][k*4+r]*local[k];for(unsigned r=0;r<4;++r)for(unsigned k=0;k<4;++k)clip[r]+=projections[scene][k*4+r]*world[k];v[i].x=float(clip[0]);v[i].y=float(clip[1]);v[i].w=float(clip[3]);v[i].z=.820068359f*v[i].w;v[i].modify=0;}};
 for(unsigned scene=0;scene<3;++scene){std::copy(projections[scene],projections[scene]+16,&gSP.matrix.projection[0][0]);std::copy(models[scene],models[scene]+16,&gSP.matrix.modelView[0][0][0]);vertices(scene,false);assert(PrimitiveSurfaceGeometry(p,false));vertices(scene,true);assert(!PrimitiveSurfaceGeometry(p,false));vertices(scene,false);v[0].modify=MODIFY_XY;assert(!PrimitiveSurfaceGeometry(p,false));v[0].modify=0;assert(!PrimitiveSurfaceGeometry(p,true));tile.textureMode=TEXTUREMODE_FRAMEBUFFER;assert(!PrimitiveSurfaceGeometry(p,false));tile.textureMode=TEXTUREMODE_NORMAL;}
 u8 indices8[]={0,1,2,3,4,5};p.elements=indices8;p.elementsCount=6;p.elementsType=0x1401;assert(PrimitiveSurfaceGeometry(p,false));indices8[5]=6;assert(!PrimitiveSurfaceGeometry(p,false));u16 indices16[]={0,1,2,3,4,5};p.elements=indices16;p.elementsType=0x1403;assert(PrimitiveSurfaceGeometry(p,false));p.elementsType=0x1405;assert(!PrimitiveSurfaceGeometry(p,false));p.elements=nullptr;p.elementsCount=0;
 p.rmgxrRoute=2;assert(!PrimitiveSurfaceGeometry(p,false));p.rmgxrRoute=0;combiner.texture=false;assert(!PrimitiveSurfaceGeometry(p,false));combiner.texture=true;gDP.otherMode.depthSource=G_ZS_PIXEL;assert(!PrimitiveSurfaceGeometry(p,false));gDP.otherMode.depthSource=G_ZS_PRIM;
 gDP.otherMode.depthCompare=0;assert(!PrimitiveSurfaceGeometry(p,false));gDP.otherMode.depthCompare=1;p.verticesCount=5;assert(!PrimitiveSurfaceGeometry(p,false));p.verticesCount=6;v[0].w=NAN;assert(!PrimitiveSurfaceGeometry(p,false));
 CheckCapturedCoplanarLayers();CheckCapturedCoplanarContinuity();
 std::cout<<"Primitive surface production admission PASS: three captured P/model ground poses including hidden/zoomed view; vertical/modified/LLE/feedback/route/untextured/pixel/non-depth/invalid guards\n";
}
