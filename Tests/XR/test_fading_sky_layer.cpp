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
 VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=2404352;gDP.depthImageAddress=4040704;
 gDP.scissor.lrx=320;gDP.scissor.lry=240;gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;
 gDP.otherMode._u64=0xcec1f00504b50ULL;gSP.geometryMode=517;gSP.texture.on=1;
 auto&tile=gDP.tiles[0];gSP.textureTile[0]=&tile;tile.masks=tile.maskt=6;tile.shifts=tile.shiftt=15;
 const camera::Matrix projection{-1.623703f,0,.313873291f,.304214478f,0,2.2726593f,0,0,-.518539429f,0,-.982833862f,-.952590942f,-.000366210938f,-40.4738007f,23.4361572f,54.2227325f};
 std::copy(projection.begin(),projection.end(),&gSP.matrix.projection[0][0]);std::copy(projection.begin(),projection.end(),&gSP.matrix.combined[0][0]);
 const float values[3][7]={{-.466629028f,550.417603f,-31.7103424f,.773162842f,14.59375f,39.75f,.784313798f},{1075.02417f,550.417603f,1023.25067f,1023.27203f,-57.9375f,-252.125f,0},{-1075.78601f,550.417603f,1023.11816f,1023.14288f,242.875f,-156.03125f,0}};
 SPVertex v[3]{};for(unsigned i=0;i<3;++i){v[i].x=values[i][0];v[i].y=values[i][1];v[i].z=values[i][2];v[i].w=values[i][3];v[i].s=values[i][4];v[i].t=values[i][5];v[i].a=values[i][6];v[i].r=v[i].b=.501960814f;}
 Params p{v,3};auto proof=ObserveFadingSkyLayer(p,false);assert(proof&&proof.projective&&proof.plane.depthLayer);assert(proof.plane.fadeHigh>.99&&proof.plane.fadeLow<.5);
 // UV recovery reproduces every original referenced value.
 for(unsigned i=0;i<3;++i){const rmgxr::projective_sky::V3 h{double(v[i].x)/v[i].w,double(v[i].y)/v[i].w,1};auto&f=proof.plane;double q=rmgxr::projective_sky::Dot(f.q,h);assert(std::abs(rmgxr::projective_sky::Dot(f.s,h)/q-v[i].s)<.001);assert(std::abs(rmgxr::projective_sky::Dot(f.t,h)/q-v[i].t)<.001);}
 overlay::gSharedPhase.World();assert(ObserveFadingSkyLayer(p,false));overlay::gSharedPhase.Reset();
 gDP.otherMode.depthUpdate=1;assert(!ObserveFadingSkyLayer(p,false));gDP.otherMode.depthUpdate=0;
 gDP.otherMode.depthCompare=0;assert(!ObserveFadingSkyLayer(p,false));gDP.otherMode.depthCompare=1;
 tile.clamps=1;assert(!ObserveFadingSkyLayer(p,false));tile.clamps=0;
 tile.textureMode=TEXTUREMODE_FRAMEBUFFER;assert(!ObserveFadingSkyLayer(p,false));tile.textureMode=TEXTUREMODE_NORMAL;
 p.rmgxrRoute=2;assert(!ObserveFadingSkyLayer(p,false));p.rmgxrRoute=0;assert(!ObserveFadingSkyLayer(p,true));
 // In-game capture: zenith W is slightly negative, not invalid geometry.
 const camera::Matrix gameProjection{-1.69604492f,0,.102645874f,.0994873047f,0,2.2726593f,0,0,-.169586182f,0,-1.02661133f,-.995025635f,-3674.01978f,-940.169861f,-3221.97803f,-3091.33252f};
 std::copy(gameProjection.begin(),gameProjection.end(),&gSP.matrix.projection[0][0]);std::copy(gameProjection.begin(),gameProjection.end(),&gSP.matrix.combined[0][0]);
 const float game[3][6]={{-.446777344f,2500.63623f,-32.9873047f,-.456542969f,-46.625f,-45.25f},{-1078.1311f,2500.63623f,1023.4873f,1023.51318f,135.9375f,-284.28125f},{1075.16528f,2500.63623f,1023.81445f,1023.83105f,-178.25f,-315.6875f}};
 for(unsigned i=0;i<3;++i){v[i].x=game[i][0];v[i].y=game[i][1];v[i].z=game[i][2];v[i].w=game[i][3];v[i].s=game[i][4];v[i].t=game[i][5];v[i].r=v[i].g=v[i].b=1;}
 for(float signedW:{-.456542969f,-.001f,0.f,.001f,.456542969f}){v[0].w=signedW;auto signedProof=ObserveFadingSkyLayer(p,false);assert(signedProof&&signedProof.plane.depthLayer);
  for(unsigned i=0;i<3;++i){const rmgxr::projective_sky::V3 raw{v[i].x,v[i].y,v[i].w};assert(std::abs(rmgxr::projective_sky::Dot(signedProof.plane.s,raw)-v[i].s)<.001);assert(std::abs(rmgxr::projective_sky::Dot(signedProof.plane.t,raw)-v[i].t)<.001);}
 }
 v[1].w=-v[1].w;assert(!ObserveFadingSkyLayer(p,false));v[1].w=-v[1].w;
 // Camera-motion capture splits the same layer into three fan sectors.
 const camera::Matrix tiltedProjection={-1.698699950000e+00f,2.130126950000e-02f,8.444213870000e-02f,8.184814450000e-02f,0.000000000000e+00f,2.257904050000e+00f,-1.174011230000e-01f,-1.137847900000e-01f,-1.404266360000e-01f,-2.577209470000e-01f,-1.021545410000e+00f,-9.901123050000e-01f,-4.086750490000e+03f,-3.335569340000e+03f,-6.252967290000e+03f,-6.029060550000e+03f};
 std::copy(tiltedProjection.begin(),tiltedProjection.end(),&gSP.matrix.projection[0][0]);std::copy(tiltedProjection.begin(),tiltedProjection.end(),&gSP.matrix.combined[0][0]);
 rmgxr::projective_sky::LayerPublications publications;
 {const float sector[3][10]={{-4.750976560000e-01f,2.079120120000e+03f,-1.412001950000e+02f,-1.053549800000e+02f,2.481875000000e+02f,1.752187500000e+02f,1.000000000000e+00f,1.000000000000e+00f,1.000000000000e+00f,7.843137980000e-01f},{-1.076807130000e+03f,2.366889650000e+03f,9.994560550000e+02f,1.000206050000e+03f,4.284687500000e+02f,-8.909375000000e+01f,1.000000000000e+00f,1.000000000000e+00f,1.000000000000e+00f,0.000000000000e+00f},{-1.078147950000e+03f,2.317345210000e+03f,8.030742190000e+02f,8.098666990000e+02f,4.245312500000e+02f,-4.131250000000e+01f,1.000000000000e+00f,1.000000000000e+00f,1.000000000000e+00f,0.000000000000e+00f}};
 for(unsigned i=0;i<3;++i){v[i].x=sector[i][0];v[i].y=sector[i][1];v[i].z=sector[i][2];v[i].w=sector[i][3];v[i].s=sector[i][4];v[i].t=sector[i][5];v[i].r=sector[i][6];v[i].g=sector[i][7];v[i].b=sector[i][8];v[i].a=sector[i][9];}
 const auto sectorProof=ObserveFadingSkyLayer(p,false);assert(sectorProof&&sectorProof.plane.layerKey);
 assert(!publications.Contains(10,sectorProof.plane));publications.Publish(10,sectorProof.plane);
 }
 {const float sector[3][10]={{-4.750976560000e-01f,2.079120120000e+03f,-1.412001950000e+02f,-1.053549800000e+02f,2.481875000000e+02f,1.752187500000e+02f,1.000000000000e+00f,1.000000000000e+00f,1.000000000000e+00f,7.843137980000e-01f},{1.075119630000e+03f,2.317329590000e+03f,8.030024410000e+02f,8.097915040000e+02f,1.097812500000e+02f,-6.734375000000e+01f,1.000000000000e+00f,1.000000000000e+00f,1.000000000000e+00f,0.000000000000e+00f},{1.074762210000e+03f,2.366895510000e+03f,9.994682620000e+02f,1.000212400000e+03f,1.137500000000e+02f,-1.150937500000e+02f,1.000000000000e+00f,1.000000000000e+00f,1.000000000000e+00f,0.000000000000e+00f}};
 for(unsigned i=0;i<3;++i){v[i].x=sector[i][0];v[i].y=sector[i][1];v[i].z=sector[i][2];v[i].w=sector[i][3];v[i].s=sector[i][4];v[i].t=sector[i][5];v[i].r=sector[i][6];v[i].g=sector[i][7];v[i].b=sector[i][8];v[i].a=sector[i][9];}
 const auto sectorProof=ObserveFadingSkyLayer(p,false);assert(sectorProof&&sectorProof.plane.layerKey);
 assert(publications.Contains(10,sectorProof.plane));
 }
 {const float sector[3][10]={{-4.750976560000e-01f,2.079120120000e+03f,-1.412001950000e+02f,-1.053549800000e+02f,2.481875000000e+02f,1.752187500000e+02f,1.000000000000e+00f,1.000000000000e+00f,1.000000000000e+00f,7.843137980000e-01f},{1.074762210000e+03f,2.366895510000e+03f,9.994682620000e+02f,1.000212400000e+03f,1.137500000000e+02f,-1.150937500000e+02f,1.000000000000e+00f,1.000000000000e+00f,1.000000000000e+00f,0.000000000000e+00f},{-1.076807130000e+03f,2.366889650000e+03f,9.994560550000e+02f,1.000206050000e+03f,4.284687500000e+02f,-8.909375000000e+01f,1.000000000000e+00f,1.000000000000e+00f,1.000000000000e+00f,0.000000000000e+00f}};
 for(unsigned i=0;i<3;++i){v[i].x=sector[i][0];v[i].y=sector[i][1];v[i].z=sector[i][2];v[i].w=sector[i][3];v[i].s=sector[i][4];v[i].t=sector[i][5];v[i].r=sector[i][6];v[i].g=sector[i][7];v[i].b=sector[i][8];v[i].a=sector[i][9];}
 const auto sectorProof=ObserveFadingSkyLayer(p,false);assert(sectorProof&&sectorProof.plane.layerKey);
 assert(publications.Contains(10,sectorProof.plane));
 }
 const auto originalKey=ObserveFadingSkyLayer(p,false).plane.layerKey;v[0].s+=1;assert(ObserveFadingSkyLayer(p,false).plane.layerKey!=originalKey);v[0].s-=1;
 assert(publications.count==1);
 auto independent=ObserveFadingSkyLayer(p,false).plane;independent.layerKey++;assert(!publications.Contains(10,independent));
 independent.layerKey--;independent.q[1]*=2;assert(!publications.Contains(10,independent));
 assert(!publications.Contains(11,ObserveFadingSkyLayer(p,false).plane));
 v[2]=v[1];assert(!ObserveFadingSkyLayer(p,false));
 std::cout<<"Fading sky layer PASS: captured plane/UV/fade and late depth-tested role; depth-write, depth-free, clamp, feedback, postclip, LLE and degenerate guards\n";
}
