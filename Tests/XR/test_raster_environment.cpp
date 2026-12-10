#include "RMGXREnvironmentMesh.h"
#include "RMGXRProjectiveSky.h"
#include "RMGXRInspectorRoutes.h"
#include "RMGXRCameraProjectionFactor.h"
#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRForcedProjection.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace camera=rmgxr::camera;namespace overlay=rmgxr::overlay;namespace two_d=rmgxr::two_d;
bool DirectEnabled(){return true;}
#define LOG(...) ((void)0)
std::uint64_t gDirectSerial=1;
#include "NativeEnvironmentMesh.inl"
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403,rmgxrRoute=0;bool rmgxrScreenSpace=false;};
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=4040704;gDP.depthImageAddress=2560640;gDP.scissor.lrx=320;gDP.scissor.lry=240;
 gDP.otherMode._u64=0x882c3f00552048ULL;gSP.geometryMode=517;gSP.texture.on=1;gSP.viewport.vscale[0]=160;gSP.viewport.vscale[1]=110;gSP.viewport.vtrans[0]=160;gSP.viewport.vtrans[1]=120;
 const camera::Matrix projection{1.19078064f,0,0,0,0,1.73204041f,0,0,0,0,-1.00065613f,-1,0,0,-10.0033264f,0};std::copy(projection.begin(),projection.end(),&gSP.matrix.projection[0][0]);
 // Synthetic pentagonal horizon with the captured nine-reference envelope and
 // varying reciprocal W. This is a policy fixture, not a replay of game vertices.
 const float xy[9][2]={{0,10},{319.75f,10},{319.75f,70},{0,10},{319.75f,70},{160,89.1628265f},{0,10},{160,89.1628265f},{0,70}};
 SPVertex v[9]{};for(unsigned i=0;i<9;++i){v[i].x=xy[i][0];v[i].y=xy[i][1];v[i].w=i?73.4491501f:4.00006151f;v[i].a=1;v[i].modify=MODIFY_XY|MODIFY_Z;}Params p{v,9};
 const auto proof=ObserveEnvironmentMesh(p,false);assert(proof&&proof.canvas&&proof.raster);assert(!gEnvironmentRasterCanvasDraw);{EnvironmentDrawScope scope(proof);assert(gEnvironmentRasterCanvasDraw);{EnvironmentDrawScope nested(false);assert(!gEnvironmentRasterCanvasDraw);}assert(gEnvironmentRasterCanvasDraw);}assert(!gEnvironmentRasterCanvasDraw);
 auto reject=[&]{assert(!ObserveRasterEnvironment(p,false));};
 overlay::gSharedPhase.World();reject();overlay::gSharedPhase.Reset();
 for(unsigned*flag:{&p.rmgxrRoute}){*flag=2;reject();*flag=0;}
 assert(!ObserveRasterEnvironment(p,true));p.rmgxrScreenSpace=true;assert(ObserveRasterEnvironment(p,false));p.rmgxrScreenSpace=false;
 gDP.otherMode.depthCompare=1;reject();gDP.otherMode.depthCompare=0;gDP.otherMode.depthUpdate=1;reject();gDP.otherMode.depthUpdate=0;
 gDP.colorImage.address=gDP.depthImageAddress;reject();gDP.colorImage.address=4040704;
 for(unsigned flag:{G_LIGHTING,G_FOG}){gSP.geometryMode|=flag;reject();gSP.geometryMode&=~flag;}
 gSP.texture.on=0;reject();gSP.texture.on=1;gDPTile tile{};tile.textureMode=TEXTUREMODE_FRAMEBUFFER;gSP.textureTile[0]=&tile;reject();gSP.textureTile[0]=nullptr;
 v[0].modify=MODIFY_XY;reject();v[0].modify=MODIFY_XY|MODIFY_Z;v[0].z=.1f;reject();v[0].z=0;v[0].a=.5f;reject();v[0].a=1;
 v[0].w=73.4491501f;reject();v[0].w=4.00006151f;
 for(auto&x:v)x.x*=.5f;reject();for(unsigned i=0;i<9;++i)v[i].x=xy[i][0];
 for(auto&x:v)x.y+=20;reject();for(unsigned i=0;i<9;++i)v[i].y=xy[i][1];
 u16 idx[]{0,1,2,3,4,5,6,7,8};p.elements=idx;p.elementsCount=9;assert(ObserveRasterEnvironment(p,false));idx[8]=9;reject();idx[8]=8;p.elementsType=0x1405;reject();

 // Actual diagnostic refs: CPU screen-space marker is provenance, not a HUD
 // verdict. Preserve the sliver at the horizon and varying perspective W.
 p.elements=nullptr;p.rmgxrScreenSpace=true;
 const float captured[9][4]={{319.75f,10,0,4.00006151f},{0,10,0,4.01492548f},{319.75f,106,0,83.3416519f},{0,10,0,4.01492548f},{319.75f,106,0,83.3416519f},{0,106,0,90.3076782f},{319.75f,106,0,83.3416519f},{0,106,0,90.3076782f},{319.75f,106.357635f,0,89.9914398f}};
 for(unsigned i=0;i<9;++i){v[i].x=captured[i][0];v[i].y=captured[i][1];v[i].z=captured[i][2];v[i].w=captured[i][3];v[i].modify=~0U;v[i].a=1;}
 auto actual=ObserveEnvironmentMesh(p,false);assert(actual&&actual.raster&&actual.canvas);
 // The same flag cannot promote ordinary fixed-W screen sprites or small UI.
 for(auto&x:v)x.w=1;reject();for(unsigned i=0;i<9;++i){v[i].w=captured[i][3];v[i].x*=.25f;}reject();
 p.vertices=nullptr;reject();
 // Opt-in path: seed from a proven upper plane; later complementary full-height
 // triangles must share the current material and reproduce a fresh affine fit.
 _putenv_s("RMG_XR_EXPERIMENTAL_PROJECTIVE_SKY","1");p.vertices=v;p.verticesCount=6;p.rmgxrScreenSpace=true;
 const float corners[6][2]={{0,10},{319.75f,10},{0,107},{0,107},{319.75f,10},{319.75f,107}};
 auto populate=[&](bool up){for(unsigned i=0;i<6;++i){auto&a=v[i];a={};a.x=corners[i][0];a.y=up?(i==2||i==3||i==5?229.75f:10.f):corners[i][1];const float x=(a.x-160)/160,y=(120-a.y)/110,q=up?.25f+.001f*y:.002f*x+.27f*y-.022f;a.w=1/q;a.s=(3*x+2*y+1)/q;a.t=(-x+4*y+2)/q;a.r=.05f+2*q;a.g=.2f+q;a.b=.5f;a.a=1;a.modify=~0U;}};
 populate(false);auto projected=ObserveRasterEnvironment(p,false);assert(projected&&projected.projective);{EnvironmentDrawScope scope(projected);assert(gProjectiveSkyDraw);}assert(!gProjectiveSkyDraw);
 // Exercise the actual production observer through intermediate pitched bands.
 for(unsigned frame=1;frame<=30;++frame){gProjectiveSkyTracker.EndFrame();populate(true);for(unsigned i=0;i<6;++i){auto&a=v[i];if(a.y>120)a.y=107+122.75f*frame/30;const float x=(a.x-160)/160,y=(120-a.y)/110,q=.25f+.001f*y;a.w=1/q;a.s=(3*x+2*y+1)/q;a.t=(-x+4*y+2)/q;a.r=.05f+2*q;a.g=.2f+q;}auto band=ObserveRasterEnvironment(p,false);assert(band&&band.projective);}
 gProjectiveSkyTracker.EndFrame();populate(true);p.verticesCount=3;assert(!ObserveRasterEnvironment(p,false));p.vertices=v+3;projected=ObserveRasterEnvironment(p,false);assert(projected&&projected.projective);
 gProjectiveSkyTracker.EndFrame();gDP.combine.mux^=1;p.vertices=v;assert(!ObserveRasterEnvironment(p,false));p.vertices=v+3;assert(!ObserveRasterEnvironment(p,false));gDP.combine.mux^=1;
 gProjectiveSkyTracker.Reset();p.vertices=v;assert(!ObserveRasterEnvironment(p,false));p.vertices=v+3;assert(!ObserveRasterEnvironment(p,false));
 // Fresh full-cover evidence uses the live repeating sampler, not a ROM key.
 gDPTile repeat{};repeat.textureMode=TEXTUREMODE_NORMAL;repeat.masks=repeat.maskt=6;gSP.textureTile[0]=&repeat;p.vertices=v;p.verticesCount=6;populate(true);gProjectiveSkyTracker.Reset();auto cold=ObserveRasterEnvironment(p,false);assert(cold&&cold.projective);
 gProjectiveSkyTracker.Reset();for(unsigned i=0;i<6;++i){auto&a=v[i];if(a.y>120)a.y=219;const float x=(a.x-160)/160,y=(120-a.y)/110,q=.13f+.12f*y;a.w=1/q;a.s=(2*x+y+4)/q;a.t=(-x+3*y+8)/q;a.r=a.g=a.b=1;}auto tall=ObserveRasterEnvironment(p,false);assert(tall&&tall.projective);
 for(unsigned which=0;which<4;++which){gProjectiveSkyTracker.Reset();repeat.clamps=which==0;repeat.clampt=which==1;repeat.mirrors=which==2;repeat.mirrort=which==3;assert(!ObserveRasterEnvironment(p,false));}
 repeat.clamps=repeat.clampt=repeat.mirrors=repeat.mirrort=0;gProjectiveSkyTracker.Reset();for(unsigned i=0;i<6;++i)v[i].w=4;assert(!ObserveRasterEnvironment(p,false));gSP.textureTile[0]=nullptr;
 _putenv_s("RMG_XR_EXPERIMENTAL_PROJECTIVE_SKY","0");
 std::cout<<"Raster environment PASS: upper zero-depth varying-W sky, nested scope, late UI/world/depth/texture/shape/index negatives; no ROM key\n";
}
