#include "fixtures/fzero_far_cover.h"
#include "RMGXREnvironmentMesh.h"
#include "offset_sky_fixture.h"
#include "fixtures/remote_sky.h"
#include "RMGXRProjectiveSky.h"
#include "RMGXRInspectorRoutes.h"
#include "RMGXRCameraProjectionFactor.h"
#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRForcedProjection.h"
#include <GL/glcorearb.h>
#include "RMGXRBillboardMath.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace camera=rmgxr::camera;namespace overlay=rmgxr::overlay;namespace two_d=rmgxr::two_d;
bool DirectEnabled(){return true;}
#define LOG(...) ((void)0)
uint64_t gDirectSerial=0;
#include "NativeEnvironmentMesh.inl"
namespace billboard=rmgxr::billboard;
std::array<float,3> gHeadPositionGame{};
int ensures=0;bool EnsureTargets(){++ensures;return true;}
struct Combiner{bool usesTexture()const{return true;}} combiner;
#include "BillboardDetect.inl"
using Matrix=rmgxr::camera::Matrix;
std::array<float,4>project(const Matrix&m,const std::array<float,4>&v){std::array<float,4>o{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)o[r]+=m[c*4+r]*v[c];return o;}

int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");
 const Matrix captured{.888607681f,.211313352f,.230180398f,.230032966f,0,1.30282068f,-.158648059f,-.158546448f,.492961109f,-.380911708f,-.414921314f,-.414655566f,0,0,-5.00166321f,0};
 VI.width=292;VI.height=214;gDP.colorImage.width=292;gDP.colorImage.address=3824896;gDP.depthImageAddress=1024;gDP.otherMode.cycleType=G_CYC_2CYCLE;gDP.scissor={};gDP.scissor.lrx=292;gDP.scissor.lry=216;
 gSP.geometryMode=8708;gSP.viewport.vscale[0]=146;gSP.viewport.vscale[1]=108;gSP.viewport.vtrans[0]=146;gSP.viewport.vtrans[1]=108;
 std::copy(captured.begin(),captured.end(),&gSP.matrix.projection[0][0]);std::copy(captured.begin(),captured.end(),&gSP.matrix.combined[0][0]);
 SPVertex vertices[12]{};for(unsigned i=0;i<12;++i){vertices[i].w=i%2?-72.4802f:65.5703f;vertices[i].z=vertices[i].w-5;vertices[i].a=1;}
 struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403,rmgxrRoute=0;bool rmgxrScreenSpace=false;Combiner*combiner=&::combiner;}p{vertices,12};
 assert(ObserveEnvironmentMesh(p,false));
 for(unsigned mode:{8U,9U,10U}){rmgxr::hunter_profile::Rule rule;rule.mode=mode;rule.scale=.0625f;rule.distance=2;rmgxr::manual_draw::Arm(rule);{rmgxr::manual_draw::Scope chosen;assert(!ObserveEnvironmentMesh(p,false));}}
 assert(ObserveEnvironmentMesh(p,false));overlay::gSharedPhase.World();for(auto&v:vertices){v.w=50;v.a=.498039f;}assert(ObserveEnvironmentMesh(p,false));
 gDP.otherMode.depthCompare=1;assert(!ObserveEnvironmentMesh(p,false));gDP.otherMode.depthCompare=0;assert(!ObserveEnvironmentMesh(p,false));gEnvironmentMeshes.Reset();overlay::gSharedPhase.Reset();assert(!ObserveEnvironmentMesh(p,false)); // positive W alpha quad cannot seed
 for(unsigned i=0;i<12;++i){vertices[i].w=i%2?-72.4802f:65.5703f;vertices[i].a=1;}
 // Captured 0.93D sky followed by independently rotated cloud detail. The
 // same source projection and zero origin survive, so depth must stay angular.
 {
 const Matrix sky{-.560845613f,.389062107f,.392410994f,.392159671f,0,1.29206753f,-.169923887f,-.169815063f,.847393215f,.257500023f,.259716481f,.259550154f,0,0,-5.00166321f,0};
 Matrix model{};model[0]=model[10]=.907409668f;model[2]=-.42024231f;model[8]=.42024231f;model[5]=model[15]=1;
 const auto detail=camera::Multiply(sky,model);
 const auto seed=[&]{gEnvironmentMeshes.Reset();overlay::gSharedPhase.Reset();gSP.texture.on=0;gSP.geometryMode=8708;
  std::copy(sky.begin(),sky.end(),&gSP.matrix.projection[0][0]);std::copy(sky.begin(),sky.end(),&gSP.matrix.combined[0][0]);
  for(unsigned i=0;i<12;++i){vertices[i].w=i%2?-53.7636261f:60.3131485f;vertices[i].z=vertices[i].w-5;vertices[i].a=1;}
  assert(ObserveEnvironmentMesh(p,false));gSP.texture.on=1;gSP.geometryMode=532996;std::copy(detail.begin(),detail.end(),&gSP.matrix.combined[0][0]);};
 seed();assert(ObserveEnvironmentMesh(p,false)); // rotation-only cloud continuation
 gEnvironmentMeshes.Reset();assert(!ObserveEnvironmentMesh(p,false)); // no independent rotated seed
 seed();gDP.otherMode.depthCompare=1;assert(!ObserveEnvironmentMesh(p,false));gDP.otherMode.depthCompare=0;
 seed();auto moved=detail;moved[12]+=1;std::copy(moved.begin(),moved.end(),&gSP.matrix.combined[0][0]);assert(!ObserveEnvironmentMesh(p,false));
 seed();auto scaled=detail;for(unsigned i=0;i<4;++i)scaled[i]*=1.1f;std::copy(scaled.begin(),scaled.end(),&gSP.matrix.combined[0][0]);assert(!ObserveEnvironmentMesh(p,false));
 seed();auto reflected=detail;for(unsigned i=0;i<4;++i)reflected[i]*=-1;std::copy(reflected.begin(),reflected.end(),&gSP.matrix.combined[0][0]);assert(!ObserveEnvironmentMesh(p,false));
 gSP.texture.on=0;gSP.geometryMode=8708;gEnvironmentMeshes.Reset();overlay::gSharedPhase.Reset();
 std::copy(captured.begin(),captured.end(),&gSP.matrix.projection[0][0]);std::copy(captured.begin(),captured.end(),&gSP.matrix.combined[0][0]);
 }
 auto reject=[&]{gEnvironmentMeshes.Reset();assert(!ObserveEnvironmentMesh(p,false));};
 p.rmgxrScreenSpace=true;reject();p.rmgxrScreenSpace=false;gEnvironmentMeshes.Reset();assert(!ObserveEnvironmentMesh(p,true));
 gSP.matrix.rmgxrDmaMatrix[0]=true;reject();gSP.matrix.rmgxrDmaMatrix[0]=false;gSP.matrix.rmgxrForcedCombined=true;reject();gSP.matrix.rmgxrForcedCombined=false;
 gSP.geometryMode|=G_LIGHTING;reject();gSP.geometryMode=8708;gSP.matrix.combined[3][0]=1;reject();gSP.matrix.combined[3][0]=0;
 gSP.viewport.vscale[0]=20;reject();gSP.viewport.vscale[0]=146;vertices[0].modify=MODIFY_XY;reject();vertices[0].modify=0;
 gDP.otherMode.depthUpdate=1;reject();gDP.otherMode.depthUpdate=0;gDP.colorImage.address=1024;reject();gDP.colorImage.address=3824896;
 gEnvironmentMeshes.Reset();assert(ObserveEnvironmentMesh(p,false));{EnvironmentDrawScope scope(true);assert(gEnvironmentDraw);{EnvironmentDrawScope nested(false);assert(!gEnvironmentDraw);}assert(gEnvironmentDraw);}assert(!gEnvironmentDraw);
 Matrix inverse;assert(camera::InverseCameraProjection(captured.data(),inverse,true));Matrix eye{};eye[0]=eye[5]=1;eye[10]=-1.0002f;eye[11]=-1;eye[14]=-.2f;Matrix reference;assert(rmgxr::environment_mesh::RotationOnly(inverse,eye,reference));
 const std::array<float,4>v{10,5,30,35};const auto ref=project(reference,v);
 for(int i=-100;i<=100;++i){auto moved=eye;moved[12]=i*.031f;moved[13]=i*.019f;moved[14]+=i*.047f;moved[15]=i*.01f;Matrix result;assert(rmgxr::environment_mesh::RotationOnly(inverse,moved,result));const auto point=project(result,v);for(unsigned j=0;j<4;++j)assert(std::abs(point[j]-ref[j])<.0001f);if(std::abs(point[3])>.000001f)assert(std::abs(point[2]/point[3]-.9999f)<.0001f);}
 auto bad=inverse;bad[0]=NAN;assert(!rmgxr::environment_mesh::RotationOnly(bad,eye,reference));
 // Captured translated-camera skybox: small tiled batches, vertex alpha zero.
 // Actual 1.01E decision failures: positional, homogeneous and combined rounding.
 {const Matrix projection{1.38310242f,0.000411987305f,-0.000289916992f,-0.000289916992f,0.0f,1.46063232f,0.612197876f,0.610458374f,-0.000503540039f,1.12579346f,-0.794281006f,-0.792022705f,-3.44288635f,-7993.49072f,-11844.123f,-11802.5342f},combined{1.38310242f,0.000411987305f,-0.000289916992f,-0.000289916992f,0.0f,1.46063232f,0.612197876f,0.610458374f,-0.000503540039f,1.12579346f,-0.794281006f,-0.792022705f,-0.0681855679f,0.0234375f,-8.1953125f,-0.24609375f};Matrix inverse;
  assert(camera::InverseCameraProjection(projection.data(),inverse,true));assert(rmgxr::environment_mesh::CameraCancelled(projection,combined,inverse));
  auto shifted=combined;shifted[12]+=2;assert(!rmgxr::environment_mesh::CameraCancelled(projection,shifted,inverse));
  auto malformed=combined;malformed[14]+=2;assert(!rmgxr::environment_mesh::CameraCancelled(projection,malformed,inverse));
 }
 {const Matrix projection{-1.2202301f,0.146575928f,0.29876709f,0.297927856f,0.0f,1.64465332f,-0.277099609f,-0.276306152f,0.397872925f,0.449554443f,0.916305542f,0.913711548f,2666.43872f,-14484.2461f,9080.84766f,9063.0752f},combined{-1.2202301f,0.146575928f,0.29876709f,0.297927856f,0.0f,1.64465332f,-0.277099609f,-0.276306152f,0.397872925f,0.449554443f,0.916305542f,0.913711548f,0.0417480469f,-0.064453125f,-7.86499023f,0.188232422f};Matrix inverse;
  assert(camera::InverseCameraProjection(projection.data(),inverse,true));assert(rmgxr::environment_mesh::CameraCancelled(projection,combined,inverse));
  auto shifted=combined;shifted[12]+=2;assert(!rmgxr::environment_mesh::CameraCancelled(projection,shifted,inverse));
  auto malformed=combined;malformed[14]+=2;assert(!rmgxr::environment_mesh::CameraCancelled(projection,malformed,inverse));
 }
 {const Matrix projection{0.878295898f,0.333435059f,-0.865951538f,-0.863494873f,0.0f,2.38391113f,0.15838623f,0.157928467f,-1.58335876f,0.184951782f,-0.48034668f,-0.478973389f,-7626.63965f,-21305.4785f,-3931.8772f,-3912.73438f},combined{0.878295898f,0.333435059f,-0.865951538f,-0.863494873f,0.0f,2.38391113f,0.15838623f,0.157928467f,-1.58335876f,0.184951782f,-0.48034668f,-0.478973389f,-0.0588226318f,0.0568504333f,-8.08317566f,-0.202072144f};Matrix inverse;
  assert(camera::InverseCameraProjection(projection.data(),inverse,true));assert(rmgxr::environment_mesh::CameraCancelled(projection,combined,inverse));
  auto shifted=combined;shifted[12]+=2;assert(!rmgxr::environment_mesh::CameraCancelled(projection,shifted,inverse));
  auto malformed=combined;malformed[14]+=2;assert(!rmgxr::environment_mesh::CameraCancelled(projection,malformed,inverse));
 }
 // Three race captures: sky translation cancels the distant game camera.
 // Fixed-point residue exceeds the old 2%-near cap; menu origin is not this proof.
 {
 {const Matrix p{-0.818466187f,0.00102233887f,0.00135803223f,0.00135803223f,0.f,0.897125244f,-0.570999146f,-0.569381714f,0.00134277344f,0.621368408f,0.824401855f,0.822067261f,-15.5864868f,-5385.43506f,10960.6719f,10937.5674f},c{-0.818466187f,0.00102233887f,0.00135803223f,0.00135803223f,0.f,0.897125244f,-0.570999146f,-0.569381714f,0.00134277344f,0.621368408f,0.824401855f,0.822067261f,0.0671901703f,-0.0182021335f,-7.89960909f,0.0618168488f};Matrix inverse;
 assert(camera::InverseCameraProjection(p.data(),inverse,true));assert(rmgxr::environment_mesh::CameraCancelled(p,c,inverse));
 auto moved=c;moved[12]+=2;assert(!rmgxr::environment_mesh::CameraCancelled(p,moved,inverse));
 Matrix origin=p;origin[12]=origin[13]=origin[15]=0;assert(!rmgxr::environment_mesh::CameraCancelled(origin,origin,inverse));
 // Feed the captured matrices through the production observer, with three
 // representative finite clip vertices (raw captured vertices are unavailable).
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=123456;gDP.depthImageAddress=1024;
 gDP.scissor={};gDP.scissor.lrx=320;gDP.scissor.lry=240;gDP.otherMode.depthCompare=gDP.otherMode.depthUpdate=0;
 gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;gSP.geometryMode=0;gSP.texture.on=1;
 std::copy(p.begin(),p.end(),&gSP.matrix.projection[0][0]);std::copy(c.begin(),c.end(),&gSP.matrix.combined[0][0]);
 for(auto&v:vertices){v={};v.w=50;v.z=42;v.a=1;}
 struct ThreeParams{SPVertex*vertices;unsigned verticesCount=3;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403,rmgxrRoute=1;bool rmgxrScreenSpace=false;}three{vertices};gEnvironmentMeshes.Reset();overlay::gSharedPhase.Reset();
 assert(ObserveEnvironmentMesh(three,false));overlay::gSharedPhase.World();assert(ObserveEnvironmentMesh(three,false));
 gDP.otherMode.depthCompare=1;assert(!ObserveEnvironmentMesh(three,false));gDP.otherMode.depthCompare=0;

 }
 {const Matrix p{-0.602096558f,-0.408859253f,-0.565917969f,-0.564315796f,0.f,0.909164429f,-0.5546875f,-0.553115845f,-0.554412842f,0.444046021f,0.614608765f,0.612854004f,-2865.98267f,-6236.80615f,7726.09375f,7712.16455f},c{-0.602096558f,-0.408859253f,-0.565917969f,-0.564315796f,0.f,0.909164429f,-0.5546875f,-0.553115845f,-0.554412842f,0.444046021f,0.614608765f,0.612854004f,-0.0076751709f,-0.0736694336f,-7.98126221f,0.0672454834f};Matrix inverse;
 assert(camera::InverseCameraProjection(p.data(),inverse,true));assert(rmgxr::environment_mesh::CameraCancelled(p,c,inverse));
 auto moved=c;moved[12]+=2;assert(!rmgxr::environment_mesh::CameraCancelled(p,moved,inverse));
 Matrix origin=p;origin[12]=origin[13]=origin[15]=0;assert(!rmgxr::environment_mesh::CameraCancelled(origin,origin,inverse));
 // Feed the captured matrices through the production observer, with three
 // representative finite clip vertices (raw captured vertices are unavailable).
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=123456;gDP.depthImageAddress=1024;
 gDP.scissor={};gDP.scissor.lrx=320;gDP.scissor.lry=240;gDP.otherMode.depthCompare=gDP.otherMode.depthUpdate=0;
 gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;gSP.geometryMode=0;gSP.texture.on=1;
 std::copy(p.begin(),p.end(),&gSP.matrix.projection[0][0]);std::copy(c.begin(),c.end(),&gSP.matrix.combined[0][0]);
 for(auto&v:vertices){v={};v.w=50;v.z=42;v.a=1;}
 struct ThreeParams{SPVertex*vertices;unsigned verticesCount=3;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403,rmgxrRoute=1;bool rmgxrScreenSpace=false;}three{vertices};gEnvironmentMeshes.Reset();overlay::gSharedPhase.Reset();
 assert(ObserveEnvironmentMesh(three,false));overlay::gSharedPhase.World();assert(ObserveEnvironmentMesh(three,false));
 gDP.otherMode.depthCompare=1;assert(!ObserveEnvironmentMesh(three,false));gDP.otherMode.depthCompare=0;

 }
 {const Matrix p{-0.631256104f,-0.365219116f,-0.54296875f,-0.541442871f,0.f,0.928283691f,-0.527267456f,-0.525772095f,-0.520980835f,0.442520142f,0.657913208f,0.656036377f,-2720.0564f,-6470.91406f,7012.81396f,7000.9082f},c{-0.631256104f,-0.365219116f,-0.54296875f,-0.541442871f,0.f,0.928283691f,-0.527267456f,-0.525772095f,-0.520980835f,0.442520142f,0.657913208f,0.656036377f,-0.0117797852f,-0.044708252f,-7.99520874f,0.0680847168f};Matrix inverse;
 assert(camera::InverseCameraProjection(p.data(),inverse,true));assert(rmgxr::environment_mesh::CameraCancelled(p,c,inverse));
 auto moved=c;moved[12]+=2;assert(!rmgxr::environment_mesh::CameraCancelled(p,moved,inverse));
 Matrix origin=p;origin[12]=origin[13]=origin[15]=0;assert(!rmgxr::environment_mesh::CameraCancelled(origin,origin,inverse));
 // Feed the captured matrices through the production observer, with three
 // representative finite clip vertices (raw captured vertices are unavailable).
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=123456;gDP.depthImageAddress=1024;
 gDP.scissor={};gDP.scissor.lrx=320;gDP.scissor.lry=240;gDP.otherMode.depthCompare=gDP.otherMode.depthUpdate=0;
 gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;gSP.geometryMode=0;gSP.texture.on=1;
 std::copy(p.begin(),p.end(),&gSP.matrix.projection[0][0]);std::copy(c.begin(),c.end(),&gSP.matrix.combined[0][0]);
 for(auto&v:vertices){v={};v.w=50;v.z=42;v.a=1;}
 struct ThreeParams{SPVertex*vertices;unsigned verticesCount=3;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403,rmgxrRoute=1;bool rmgxrScreenSpace=false;}three{vertices};gEnvironmentMeshes.Reset();overlay::gSharedPhase.Reset();
 assert(ObserveEnvironmentMesh(three,false));overlay::gSharedPhase.World();assert(ObserveEnvironmentMesh(three,false));
 gDP.otherMode.depthCompare=1;assert(!ObserveEnvironmentMesh(three,false));gDP.otherMode.depthCompare=0;

 }
 }
 const Matrix translatedP{1.31677759f,-.0680657178f,.290094852f,.289641708f,-.000151289161f,1.8794148f,.0776186064f,.0774973556f,.521817923f,.172325552f,-.732022285f,-.73087877f,-3238.0835f,-1461.02527f,5814.16553f,5820.87109f};
 const Matrix cancelledC{1.36442506f,.0499246716f,-.211311758f,-.210981652f,-.000151289161f,1.8794148f,.0776186064f,.0774973556f,-.380120963f,.17842567f,-.758514166f,-.757329226f,-.0501708984f,-.0321617126f,-15.7959595f,.0170288086f};
 Matrix translatedInverse;assert(camera::InverseCameraProjection(translatedP.data(),translatedInverse,true));assert(rmgxr::environment_mesh::CameraCancelled(translatedP,cancelledC,translatedInverse));
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=123456;gDP.depthImageAddress=1024;gDP.scissor.lrx=320;gDP.scissor.lry=240;gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;gSP.geometryMode=2097668;gSP.texture.on=1;p.verticesCount=6;
 for(auto&v:vertices){v.w=60;v.z=44;v.a=0;}std::copy(translatedP.begin(),translatedP.end(),&gSP.matrix.projection[0][0]);std::copy(cancelledC.begin(),cancelledC.end(),&gSP.matrix.combined[0][0]);overlay::gSharedPhase.Reset();gEnvironmentMeshes.Reset();assert(ObserveEnvironmentMesh(p,false));overlay::gSharedPhase.World();assert(ObserveEnvironmentMesh(p,false));
 gSP.matrix.combined[3][0]+=25;gEnvironmentMeshes.Reset();overlay::gSharedPhase.Reset();assert(!ObserveEnvironmentMesh(p,false));std::copy(cancelledC.begin(),cancelledC.end(),&gSP.matrix.combined[0][0]);gSP.matrix.combined[0][0]*=1.3f;gEnvironmentMeshes.Reset();assert(!ObserveEnvironmentMesh(p,false));std::copy(cancelledC.begin(),cancelledC.end(),&gSP.matrix.combined[0][0]);gDP.otherMode.depthCompare=1;gEnvironmentMeshes.Reset();assert(!ObserveEnvironmentMesh(p,false));gDP.otherMode.depthCompare=0;
 Matrix localView{};localView[0]=localView[5]=localView[10]=localView[15]=1;localView[14]=-2; // near HUD/viewmodel cannot masquerade as sky
 Matrix recoveredLens{};double aug[4][8]{};for(unsigned r=0;r<4;++r){for(unsigned c=0;c<4;++c)aug[r][c]=translatedInverse[c*4+r];aug[r][r+4]=1;}
 for(unsigned c=0;c<4;++c){unsigned pivot=c;for(unsigned r=c+1;r<4;++r)if(std::abs(aug[r][c])>std::abs(aug[pivot][c]))pivot=r;assert(std::abs(aug[pivot][c])>1e-12);for(unsigned j=0;j<8;++j)std::swap(aug[c][j],aug[pivot][j]);const auto divisor=aug[c][c];for(double&v:aug[c])v/=divisor;for(unsigned r=0;r<4;++r)if(r!=c){const auto factor=aug[r][c];for(unsigned j=0;j<8;++j)aug[r][j]-=factor*aug[c][j];}}
 for(unsigned c=0;c<4;++c)for(unsigned r=0;r<4;++r)recoveredLens[c*4+r]=float(aug[r][c+4]);const auto localC=camera::Multiply(recoveredLens,localView);assert(!rmgxr::environment_mesh::CameraCancelled(translatedP,localC,translatedInverse));
 std::cout<<"Cancelled camera skybox PASS: captured P/C,6-reference alpha-zero seed/continuation, translated-object/nonuniform/depth/local-viewmodel guards\n";
 // Nine camera angles include exact failed sky frames10646/10670.
 const Matrix dmaFrames[]={
{-0.333984375f,-0.0875091553f,-0.426376343f,-0.425796509f,-0.0214996338f,0.861343384f,-0.0490722656f,-0.0490112305f,-0.556610107f,0.019241333f,0.257736206f,0.257400513f,0.000259399414f,-6.10351562e-05f,-20.013382f,7.62939453e-05f},
{-0.594192505f,-0.0375976562f,-0.20098877f,-0.20072937f,-0.00273132324f,0.861831665f,-0.0490722656f,-0.0490112305f,-0.262252808f,0.0762023926f,0.455886841f,0.455276489f,0.00126647949f,0.000122070312f,-20.0137024f,-0.000152587891f},
{-0.623962402f,-0.014465332f,-0.138717651f,-0.138534546f,0.00712585449f,0.861785889f,-0.0490722656f,-0.0490112305f,-0.180160522f,0.0841827393f,0.478530884f,0.477890015f,-0.000259399414f,6.10351562e-05f,-20.0135193f,0.f},
{-0.618041992f,-0.0200805664f,-0.1534729f,-0.153274536f,0.00476074219f,0.861816406f,-0.0490722656f,-0.0490112305f,-0.199615479f,0.0827178955f,0.474014282f,0.473373413f,0.000961303711f,0.f,-20.0133057f,7.62939453e-05f},
{-0.366836548f,-0.0771484375f,-0.410705566f,-0.41015625f,-0.00947570801f,0.861724854f,-0.0490722656f,-0.0490112305f,-0.535873413f,0.0375823975f,0.282028198f,0.281646729f,0.000640869141f,-0.000122070312f,-20.0132904f,0.000137329102f},
{-0.461135864f,-0.0451202393f,-0.3515625f,-0.351104736f,0.0155487061f,0.861572266f,-0.0490722656f,-0.0490112305f,-0.457077026f,0.0748291016f,0.353012085f,0.352539062f,0.000152587891f,0.000122070312f,-20.0132294f,0.00032043457f},
{-0.627822876f,-0.00802612305f,-0.128143311f,-0.127975464f,0.0106658936f,0.861709595f,-0.0490722656f,-0.0490112305f,-0.166000366f,0.0856933594f,0.481460571f,0.480819702f,-0.00048828125f,0.f,-20.0134888f,9.15527344e-05f},
{-0.64932251f,0.0171356201f,0.00611877441f,0.00610351562f,0.012008667f,0.861663818f,-0.0490722656f,-0.0490112305f,0.00915527344f,0.0846710205f,0.498214722f,0.497543335f,-0.000366210938f,0.f,-20.0133362f,3.05175781e-05f},
{-0.272109985f,0.0671081543f,0.452926636f,0.452331543f,-0.0179748535f,0.86151123f,-0.0490722656f,-0.0490112305f,0.589492798f,0.0572357178f,0.207580566f,0.207290649f,6.10351562e-05f,0.000122070312f,-20.0134888f,-0.000335693359f}};
 Matrix identity{};identity[0]=identity[5]=identity[10]=identity[15]=1;VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=1277632;gDP.depthImageAddress=1431296;gDP.otherMode.depthCompare=gDP.otherMode.depthUpdate=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;gSP.geometryMode=74244;gSP.matrix.modelViewi=1;gSP.matrix.rmgxrDmaMatrix[1]=true;p.verticesCount=12;p.rmgxrRoute=1;for(auto&v:vertices){v.w=1000;v.z=980;v.a=1;}std::copy(identity.begin(),identity.end(),&gSP.matrix.projection[0][0]);
 const auto dmaScope=(uint64_t(gDP.colorImage.address)<<32)|gDP.colorImage.width;
 for(const auto&m:dmaFrames){
  camera::gForcedProjection.EndFrame();gEnvironmentMeshes.Reset();overlay::gSharedPhase.Reset();std::copy(m.begin(),m.end(),&gSP.matrix.combined[0][0]);std::copy(m.begin(),m.end(),&gSP.matrix.modelView[1][0][0]);
  assert(!camera::gForcedProjection.CaptureDma(identity.data(),m.data(),m.data(),true,dmaScope));assert(!camera::gForcedProjection.Ready()); // No unit-rigid WORLD seed from half-scale sky.
  Matrix skyInverse;assert(camera::gForcedProjection.EnvironmentDmaDraw(identity.data(),m.data(),true,dmaScope,skyInverse));assert(!camera::gForcedProjection.EnvironmentDmaDraw(identity.data(),m.data(),true,dmaScope+1,skyInverse));
  const auto proof=ObserveEnvironmentMesh(p,false);assert(proof&&proof.dma);{EnvironmentDrawScope scope(proof);assert(gEnvironmentDraw&&gEnvironmentDmaDraw&&gEnvironmentDmaInverse==proof.inverse);}assert(!gEnvironmentDraw&&!gEnvironmentDmaDraw);
  overlay::gSharedPhase.World();p.rmgxrRoute=2;assert(!ObserveEnvironmentMesh(p,false));p.rmgxrRoute=1;assert(ObserveEnvironmentMesh(p,false)); // Source-only postclip duplicates cannot close the group.
  auto changed=m;changed[0]+=.001f;assert(!camera::gForcedProjection.EnvironmentDmaDraw(identity.data(),changed.data(),true,dmaScope,skyInverse));camera::gForcedProjection.Reset(1);assert(camera::gForcedProjection.EnvironmentDmaDraw(identity.data(),m.data(),true,dmaScope,skyInverse));camera::gForcedProjection.EndFrame();assert(!camera::gForcedProjection.EnvironmentDmaDraw(identity.data(),m.data(),true,dmaScope,skyInverse));
 }
 auto translatedBank=dmaFrames[0];translatedBank[12]+=50;camera::gForcedProjection.CaptureDma(identity.data(),translatedBank.data(),translatedBank.data(),true,dmaScope);Matrix rejected;assert(!camera::gForcedProjection.EnvironmentDmaDraw(identity.data(),translatedBank.data(),true,dmaScope,rejected));
 // Captured fixed-NDC far canvas, overscanning the visible raster with G_ZBUFFER
 // still set while actual RDP depth testing/writing is disabled. Mixed alpha.
 const Matrix fixedP{1.41873169f,-.410079956f,.527587891f,.525482178f,0,2.01521301f,.343338013f,.341964722f,.956939697f,.607971191f,-.782180786f,-.779052734f,0,0,-80.1603241f,0};
 camera::gForcedProjection.EndFrame();gSP.matrix.modelViewi=0;gSP.matrix.rmgxrDmaMatrix[0]=false;gSP.geometryMode=0x200005;gSP.texture.on=1;
 VI.width=292;VI.height=214;gDP.colorImage.width=292;gDP.colorImage.address=3824896;gDP.scissor.ulx=2;gDP.scissor.uly=0;gDP.scissor.lrx=290;gDP.scissor.lry=216;gSP.viewport.vscale[0]=151;gSP.viewport.vscale[1]=113;gSP.viewport.vtrans[0]=146;gSP.viewport.vtrans[1]=108;
 std::copy(fixedP.begin(),fixedP.end(),&gSP.matrix.projection[0][0]);std::copy(fixedP.begin(),fixedP.end(),&gSP.matrix.combined[0][0]);p.verticesCount=6;p.rmgxrRoute=0;
 const auto fixedSeed=[&](float depth){gEnvironmentMeshes.Reset();overlay::gSharedPhase.Reset();for(unsigned i=0;i<6;++i){vertices[i].w=1280+i*67;vertices[i].z=depth*vertices[i].w;vertices[i].x=(i%2?.7f:-.8f)*vertices[i].w;vertices[i].y=(i%3?.6f:-.5f)*vertices[i].w;vertices[i].a=i%2?1:0;}};
 for(float z:{.6f,.7890625f,.95f}){fixedSeed(z);assert(ObserveEnvironmentMesh(p,false));overlay::gSharedPhase.World();assert(ObserveEnvironmentMesh(p,false));vertices[0].z+=1;assert(!ObserveEnvironmentMesh(p,false));vertices[0].z-=1;assert(!ObserveEnvironmentMesh(p,false));}
 fixedSeed(.7890625f);gDP.otherMode.depthCompare=1;reject();gDP.otherMode.depthCompare=0;gDP.otherMode.depthUpdate=1;reject();gDP.otherMode.depthUpdate=0;
 fixedSeed(.4f);reject();fixedSeed(.7890625f);vertices[0].z+=1;reject();fixedSeed(.7890625f);vertices[0].modify=MODIFY_Z;reject();vertices[0].modify=0;vertices[0].w=NAN;reject();
 fixedSeed(.7890625f);gSP.matrix.combined[3][0]=10;reject();gSP.matrix.combined[3][0]=0;gSP.viewport.vscale[0]=32;gSP.viewport.vscale[1]=32;gSP.viewport.vtrans[0]=32;gSP.viewport.vtrans[1]=32;reject();
 gSP.viewport.vscale[0]=151;gSP.viewport.vscale[1]=113;gSP.viewport.vtrans[0]=146;gSP.viewport.vtrans[1]=108;fixedSeed(.7890625f);gSP.texture.on=0;reject();gSP.texture.on=1;p.verticesCount=3;reject();p.verticesCount=6;const u16 invalid[]{0,1,2,3,4,99};p.elements=invalid;p.elementsCount=6;reject();p.elements=nullptr;
 // Captured axis-aligned sky canvas: full six-reference rectangle, then a
 // fifteen-reference detail layer sharing the seed's domain and W.
 const Matrix canvasP{1.71128845f,0,0,0,0,2.14450073f,0,0,0,0,-1.01005554f,-1,0,0,-100.502502f,0};
 std::copy(canvasP.begin(),canvasP.end(),&gSP.matrix.projection[0][0]);std::copy(canvasP.begin(),canvasP.end(),&gSP.matrix.combined[0][0]);
 const auto canvasSeed=[&]{fixedSeed(.931365967f);const float corners[6][2]={{-1,-1},{1,-1},{-1,1},{-1,1},{1,-1},{1,1}};for(unsigned i=0;i<6;++i){vertices[i].w=1000;vertices[i].z=931.365967f;vertices[i].x=corners[i][0]*2994.75488f;vertices[i].y=corners[i][1]*3752.87622f;}};
 canvasSeed();auto canvasProof=ObserveEnvironmentMesh(p,false);assert(canvasProof&&canvasProof.canvas);const auto canvasBounds=canvasProof.bounds;
 {EnvironmentDrawScope scope(canvasProof);assert(gEnvironmentCanvasDraw&&gEnvironmentCanvasBounds==canvasBounds);{EnvironmentDrawScope child(false);assert(!gEnvironmentCanvasDraw);}assert(gEnvironmentCanvasDraw);}assert(!gEnvironmentCanvasDraw);
 overlay::gSharedPhase.World();const u16 detail[]{0,1,2,3,4,5,0,1,2,3,4,5,0,1,2};p.elements=detail;p.elementsCount=15;assert(ObserveEnvironmentMesh(p,false).canvas);p.elements=nullptr;vertices[0].w+=1;assert(!ObserveEnvironmentMesh(p,false));
 canvasSeed();vertices[0].x=0;canvasProof=ObserveEnvironmentMesh(p,false);assert(canvasProof&&!canvasProof.canvas); // Sparse area cannot seed wrap.
 canvasSeed();vertices[0]=vertices[1];canvasProof=ObserveEnvironmentMesh(p,false);assert(canvasProof&&!canvasProof.canvas); // Missing corner.
 canvasSeed();for(unsigned i=3;i<6;++i)vertices[i]=vertices[i-3];canvasProof=ObserveEnvironmentMesh(p,false);assert(canvasProof&&!canvasProof.canvas); // Duplicated half-quad, not full coverage.
 canvasSeed();for(auto&v:vertices)v.x*=.2f;canvasProof=ObserveEnvironmentMesh(p,false);assert(canvasProof&&!canvasProof.canvas); // Narrow canvas.
 // New captured frame2763 has the SAME sky domain but explicitly zero Z.
 const Matrix zeroP{1.71128845f,0,0,0,0,2.14450073f,0,0,0,0,-1.00320435f,-1,0,0,-32.0512848f,0};
 std::copy(zeroP.begin(),zeroP.end(),&gSP.matrix.projection[0][0]);std::copy(zeroP.begin(),zeroP.end(),&gSP.matrix.combined[0][0]);
 for(float depth:{-1.f,-.5f,0.f,.4f,.931365967f,1.f}){canvasSeed();for(auto&v:vertices)v.z=depth*v.w;canvasProof=ObserveEnvironmentMesh(p,false);assert(canvasProof&&canvasProof.canvas);overlay::gSharedPhase.World();p.elements=detail;p.elementsCount=15;assert(ObserveEnvironmentMesh(p,false).canvas);p.elements=nullptr;}
 canvasSeed();for(auto&v:vertices){v.z=0;v.x*=.2f;}reject(); // Small zero-Z geometry cannot seed.
 canvasSeed();for(auto&v:vertices)v.z=0;vertices[0].x=0;reject(); // Sparse zero-Z geometry cannot seed.
 canvasSeed();for(auto&v:vertices)v.z=0;vertices[0].z=1;reject(); // Nonconstant depth.
 canvasSeed();for(auto&v:vertices)v.z=1.01f*v.w;reject(); // Out of clip domain.
 canvasSeed();for(auto&v:vertices)v.z=0;gDP.otherMode.depthCompare=1;reject();gDP.otherMode.depthCompare=0;gDP.otherMode.depthUpdate=1;reject();gDP.otherMode.depthUpdate=0;
 // Captured far translated sky panel and its identical horizontal copy.
 const Matrix panelP{1.81065369f,0,0,0,0,2.41419983f,0,0,0,0,-1.0015564f,-1,0,0,-20.015625f,0};const float period=(6590.77832f+6590.78027f)/6000;
 auto panel=[&](float periods,bool reset=true){
  if(reset){gEnvironmentMeshes.Reset();overlay::gSharedPhase.Reset();}gSP.geometryMode=0;gSP.texture.on=1;gSP.textureTile[0]=gSP.textureTile[1]=nullptr;gSP.matrix.rmgxrDmaMatrix[0]=false;gSP.matrix.rmgxrForcedCombined=false;gSP.matrix.modelViewi=0;
  VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=3887104;gDP.depthImageAddress=2629632;gDP.otherMode._u64=0x82c0000552048ULL;gDP.textureImage.address=2144880;gDP.scissor.ulx=gDP.scissor.uly=8;gDP.scissor.lrx=312;gDP.scissor.lry=232;gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;
  std::copy(panelP.begin(),panelP.end(),&gSP.matrix.projection[0][0]);auto c=panelP;c[12]=-.00107750692f+periods*period*6000;c[13]=-4077.05005f;c[14]=5989.32275f;c[15]=6000;std::copy(c.begin(),c.end(),&gSP.matrix.combined[0][0]);
  p.verticesCount=6;p.elements=nullptr;p.rmgxrRoute=1;const float xy[6][2]={{0,0},{1,0},{0,1},{0,1},{1,0},{1,1}};
  for(unsigned i=0;i<6;++i){vertices[i]={};vertices[i].w=6000;vertices[i].z=5989.32275f;vertices[i].x=(xy[i][0]?6590.77832f:-6590.78027f)+periods*period*6000;vertices[i].y=xy[i][1]?16878.2031f:-4077.05005f;vertices[i].a=1;}
 };
 panel(0);auto panelProof=ObserveEnvironmentMesh(p,false);assert(panelProof&&panelProof.canvas&&std::abs(panelProof.phase)<.00001f);overlay::gSharedPhase.World();
 // Reproduce actual drawer order: environment proof precedes sprite detection.
 _putenv_s("RMG_XR_NATIVE_BILLBOARDS","1");
 auto&m=gSP.matrix.modelView[0];std::fill(&m[0][0],&m[0][0]+16,0.f);m[0][0]=m[1][1]=m[2][2]=m[3][3]=1;m[3][2]=-6000;
 assert(DetectBillboard(p).active);const int before=ensures;
 {EnvironmentDrawScope scope(panelProof);assert(gEnvironmentCanvasDraw);assert(!DetectBillboard(p).active&&ensures==before);}
 assert(!gEnvironmentDraw&&DetectBillboard(p).active);
 panel(1,false);const auto sibling=ObserveEnvironmentMesh(p,false);assert(sibling.canvas);
 {EnvironmentDrawScope scope(sibling);assert(!DetectBillboard(p).active);{EnvironmentDrawScope nested(false);assert(DetectBillboard(p).active);}assert(!DetectBillboard(p).active);}
 panel(0);panelProof=ObserveEnvironmentMesh(p,false);overlay::gSharedPhase.World();
 // Captured frames7462/7534: the first complete periodic tile is wholly left
 // of x=0. Requiring it to straddle the camera loses the entire sky group.
 for(const auto&raw:std::array<std::array<float,4>,2>{{{-13258.543f,-76.9848633f,-6912.30127f,14042.9531f},{-13186.6367f,-5.07861328f,-6742.96289f,14212.291f}}}){
  panel(0);const float span=raw[1]-raw[0];
  const auto captured=[&](unsigned copy){
   const float xy[6][2]={{0,0},{1,0},{0,1},{0,1},{1,0},{1,1}};
   for(unsigned i=0;i<6;++i){vertices[i].x=raw[unsigned(xy[i][0])]+copy*span;vertices[i].y=raw[2+unsigned(xy[i][1])];}
   gSP.matrix.combined[3][0]=(raw[0]+raw[1])*.5f+copy*span;gSP.matrix.combined[3][1]=raw[2];
  };
  captured(0);assert(vertices[1].x<0);const auto first=ObserveEnvironmentMesh(p,false);assert(first&&first.canvas);
  {EnvironmentDrawScope scope(first);assert(!DetectBillboard(p).active);}
  overlay::gSharedPhase.World();p.rmgxrRoute=2;assert(!ObserveEnvironmentMesh(p,false));p.rmgxrRoute=1;
  captured(1);const auto second=ObserveEnvironmentMesh(p,false);assert(second&&second.canvas&&std::abs(first.phase-second.phase-1)<.00001f);
 }
 // Sweep a full horizontal repeat in each direction with per-frame reset.
 // Copies remain accepted after the world phase flips and do not retain old
 // frame state. A much more distant unrelated seed remains excluded below.
 for(unsigned i=0;i<=200;++i){const float shift=-1.f+i*.01f;panel(shift);auto seed=ObserveEnvironmentMesh(p,false);assert(seed&&seed.canvas);overlay::gSharedPhase.World();panel(shift+1,false);assert(ObserveEnvironmentMesh(p,false).canvas);}
 panel(0);panelProof=ObserveEnvironmentMesh(p,false);overlay::gSharedPhase.World();
 p.rmgxrRoute=2;assert(!ObserveEnvironmentMesh(p,false));panel(1,false);auto copyProof=ObserveEnvironmentMesh(p,false);assert(copyProof&&copyProof.canvas&&std::abs(copyProof.phase+1)<.00001f&&copyProof.bounds[0]>1);
 gEnvironmentCanvasPhase=.25f;{EnvironmentDrawScope scope(copyProof);assert(gEnvironmentCanvasDraw&&std::abs(gEnvironmentCanvasPhase+1)<.00001f);}assert(gEnvironmentCanvasPhase==.25f);gEnvironmentCanvasPhase=0;
 panel(.2f);panelProof=ObserveEnvironmentMesh(p,false);assert(panelProof.canvas&&std::abs(panelProof.phase+.2f)<.00001f);overlay::gSharedPhase.World();panel(1.2f,false);assert(ObserveEnvironmentMesh(p,false).canvas);
 panel(0);assert(ObserveEnvironmentMesh(p,false));overlay::gSharedPhase.World();panel(.5f,false);assert(!ObserveEnvironmentMesh(p,false));panel(1,false);assert(!ObserveEnvironmentMesh(p,false)); // failure closes group
 panel(0);assert(ObserveEnvironmentMesh(p,false));panel(1,false);gDP.textureImage.address++;assert(!ObserveEnvironmentMesh(p,false));
 panel(2);assert(!ObserveEnvironmentMesh(p,false));panel(0);vertices[0].a=.5f;assert(!ObserveEnvironmentMesh(p,false));panel(0);vertices[0].z+=1;assert(!ObserveEnvironmentMesh(p,false));panel(0);vertices[0]=vertices[1];assert(!ObserveEnvironmentMesh(p,false));
 panel(0);gDP.otherMode.depthCompare=1;assert(!ObserveEnvironmentMesh(p,false));panel(0);gDP.scissor.ulx=10;assert(!ObserveEnvironmentMesh(p,false));panel(0);gSP.matrix.combined[0][0]*=.9f;assert(!ObserveEnvironmentMesh(p,false));
 panel(0);for(auto&v:vertices){v.w=600;v.z=580;v.x*=.1f;v.y*=.1f;}gSP.matrix.combined[3][2]=580;gSP.matrix.combined[3][3]=600;assert(!ObserveEnvironmentMesh(p,false));
 // Captured frame10315 banks the same pair of rectangles by 10.44 degrees.
 const Matrix banked[]{
 {1.78067684f,.437448472f,0,0,-.328087032f,2.37423086f,0,0,0,0,-1.0015564f,-1,-1507.38f,-6645.14111f,5989.32275f,6000},
 {1.78067684f,.437448472f,0,0,-.328087032f,2.37423086f,0,0,0,0,-1.0015564f,-1,11455.9707f,-3460.44922f,5989.32275f,6000}};
 panel(0);float firstBankPhase=0;
 for(unsigned copy=0;copy<2;++copy){
  std::copy(banked[copy].begin(),banked[copy].end(),&gSP.matrix.combined[0][0]);
  const float xy[6][2]={{-3640,0},{3640,0},{-3640,8680},{-3640,8680},{3640,0},{3640,8680}};
  for(unsigned i=0;i<6;++i){const auto point=project(banked[copy],{xy[i][0],xy[i][1],0,1});vertices[i].x=point[0];vertices[i].y=point[1];vertices[i].z=point[2];vertices[i].w=point[3];}
  const auto proof=ObserveEnvironmentMesh(p,false);assert(proof&&proof.canvas&&std::abs(proof.roll[1]-.18119812f)<.00001f);
  {EnvironmentDrawScope scope(proof);assert(gEnvironmentCanvasRoll==proof.roll&&!DetectBillboard(p).active);{EnvironmentProof plain(true);plain.canvas=true;EnvironmentDrawScope child(plain);assert(gEnvironmentCanvasRoll[0]==1&&gEnvironmentCanvasRoll[1]==0);}assert(gEnvironmentCanvasRoll==proof.roll);}
  assert(gEnvironmentCanvasRoll[0]==1&&gEnvironmentCanvasRoll[1]==0);
  if(!copy)firstBankPhase=proof.phase;else assert(std::abs(firstBankPhase-proof.phase-1)<.00001f);
  overlay::gSharedPhase.World();
 }
 // Arbitrary rigid roll keeps the period/domain; changed roll, shear, scale,
 // out-of-plane tilt and mirrored geometry must not share that evidence.
 for(unsigned angle=0;angle<=137;++angle)for(float shift:{-.6f,0.f,.4f}){
  const float a=angle<=72?(int(angle)-36)*3.14159265359f/36:(int(angle)-105)/65536.f,c=std::cos(a),s=std::sin(a);
  Matrix clipRoll{};clipRoll[0]=clipRoll[5]=c;clipRoll[4]=-s*panelP[0]/panelP[5];clipRoll[1]=s*panelP[5]/panelP[0];clipRoll[10]=clipRoll[15]=1;
  const auto rotate=[&]{Matrix combined;std::copy(&gSP.matrix.combined[0][0],&gSP.matrix.combined[0][0]+16,combined.begin());combined=camera::Multiply(clipRoll,combined);std::copy(combined.begin(),combined.end(),&gSP.matrix.combined[0][0]);for(unsigned i=0;i<6;++i){const auto v=project(clipRoll,{vertices[i].x,vertices[i].y,vertices[i].z,vertices[i].w});vertices[i].x=v[0];vertices[i].y=v[1];}};
  panel(shift);rotate();const auto seed=ObserveEnvironmentMesh(p,false);assert(seed&&seed.canvas&&std::abs(seed.phase+shift)<.00001f);overlay::gSharedPhase.World();panel(shift+1,false);rotate();assert(ObserveEnvironmentMesh(p,false).canvas);
 }
 std::array<float,2>roll{};auto changed=banked[0];changed[0]*=.9f;assert(!rmgxr::environment_mesh::PlanarRoll(panelP.data(),changed.data(),roll));changed=banked[0];changed[4]+=.1f;assert(!rmgxr::environment_mesh::PlanarRoll(panelP.data(),changed.data(),roll));changed=banked[0];changed[2]=.1f;assert(!rmgxr::environment_mesh::PlanarRoll(panelP.data(),changed.data(),roll));changed=banked[0];for(unsigned i=0;i<4;++i)changed[i]=-changed[i];assert(!rmgxr::environment_mesh::PlanarRoll(panelP.data(),changed.data(),roll));
 panel(0);assert(ObserveEnvironmentMesh(p,false));panel(1,false);const float c=std::cos(.1f),s=std::sin(.1f);Matrix differentRoll{};differentRoll[0]=differentRoll[5]=c;differentRoll[4]=-s*panelP[0]/panelP[5];differentRoll[1]=s*panelP[5]/panelP[0];differentRoll[10]=differentRoll[15]=1;Matrix changedCombined;std::copy(&gSP.matrix.combined[0][0],&gSP.matrix.combined[0][0]+16,changedCombined.begin());changedCombined=camera::Multiply(differentRoll,changedCombined);std::copy(changedCombined.begin(),changedCombined.end(),&gSP.matrix.combined[0][0]);for(unsigned i=0;i<6;++i){const auto v=project(differentRoll,{vertices[i].x,vertices[i].y,vertices[i].z,vertices[i].w});vertices[i].x=v[0];vertices[i].y=v[1];}assert(rmgxr::environment_mesh::PlanarRoll(panelP.data(),changedCombined.data(),roll));assert(!ObserveEnvironmentMesh(p,false));
 // Frame15746: camera pitch leaves the full sky tile above the centre axis,
 // still intersecting the source raster. Dimensions/lens/depth are unchanged.
 panel(0);const float pitched[4]={-18802.3984f,-5620.83887f,4035.69873f,24990.9531f};
 const auto pitchCopy=[&](unsigned copy){const float xy[6][2]={{0,0},{1,0},{0,1},{0,1},{1,0},{1,1}};const float span=pitched[1]-pitched[0];for(unsigned i=0;i<6;++i){vertices[i].x=pitched[unsigned(xy[i][0])]+copy*span;vertices[i].y=pitched[2+unsigned(xy[i][1])];}gSP.matrix.combined[3][0]=-12211.6182f+copy*span;gSP.matrix.combined[3][1]=4035.69873f;};
 pitchCopy(0);const auto upper=ObserveEnvironmentMesh(p,false);assert(upper&&upper.canvas&&upper.bounds[2]>0);overlay::gSharedPhase.World();pitchCopy(1);const auto upperCopy=ObserveEnvironmentMesh(p,false);assert(upperCopy.canvas&&std::abs(upper.phase-upperCopy.phase-1)<.00001f);
 // Entirely below centre is symmetric; leaving the source raster altogether
 // cannot seed this class. Test both boundaries without retaining old frames.
 for(float bottom:{-4.4f,-3.5f,-2.f,-.5f,.5f,.9f}){panel(0);const float dy=bottom*6000-vertices[0].y;for(unsigned i=0;i<6;++i)vertices[i].y+=dy;gSP.matrix.combined[3][1]+=dy;assert(ObserveEnvironmentMesh(p,false).canvas);}
 for(float bottom:{-5.f,1.01f}){panel(0);const float dy=bottom*6000-vertices[0].y;for(unsigned i=0;i<6;++i)vertices[i].y+=dy;gSP.matrix.combined[3][1]+=dy;assert(!ObserveEnvironmentMesh(p,false));}
 std::cout<<"Pitched sky PASS: captured frame15746 pair above centre, above/below-centre source overlap, both off-raster rejection boundaries\n";
 std::cout<<"Banked sky PASS: captured frame10315 paired rolls, scope restoration,414 roll/scroll frames including tiny bank transitions, rigid-only scale/shear/tilt/mirror/changed-roll guards\n";
 std::cout<<"Translated far panel PASS: captured inset raster, complete opaque quad, same-material exact periodic copy, scroll phase/scoped restoration; wrong phase/material/near/depth/scissor/scale/corners/alpha guards\n";
 std::cout<<"Zero-depth canvas PASS: captured frame2763 lens, six clip-depth values incl zero, strict detail continuation; small/sparse/varying/out-of-range/depth-tested guards\n";
 std::cout<<"Environment canvas PASS: captured full quad/detail continuation, scoped domain, sparse/duplicate/size/W guards\n";
 std::cout<<"Fixed-depth environment PASS: captured overscan/G_ZBUFFER/mixed-alpha far tiles, three depth values, strict group continuity, world/depth/local/invalid/modified guards\n";
 std::cout<<"DMA environment PASS:9 captured camera banks incl failed angles, no unit-rigid WORLD seed pollution, frame/target/exact-matrix/provenance guards, positive-W seed and source-only group stability\n";
 std::cout<<"Environment mesh PASS: captured enclosing sphere + translucent continuation, depth/world/local/DMA/screen/lighting/modified/target guards, scoped state,201 head/IPD translations and far clip depth\n";

 // 0.95F exact camera-slot far canvas through the production observer.
 {
 const float cp[16]={-0.858413696f,-0.324783325f,-0.62727356f,-0.624832153f,0.000259399414f,1.7993927f,-0.558441162f,-0.556259155f,-0.978729248f,0.285339355f,0.550018311f,0.547866821f,-550.440063f,-577.194763f,-1067.71851f,-1031.61829f};
 const float clip[6][5]={
 {-7319.68164f,7319.26025f,6995.30273f,6999.91748f,1},
 {7318.37842f,-7319.62646f,6994.96973f,6999.65088f,1},
 {7320.6123f,7318.5835f,6995.01465f,6999.72119f,1},
 {-7319.68164f,7319.26025f,6995.30273f,6999.91748f,1},
 {-7319.95752f,-7319.52002f,6994.1582f,6998.75098f,1},
 {7318.37842f,-7319.62646f,6994.96973f,6999.65088f,1}};
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=2097152;gDP.depthImageAddress=1024;
 gDP.otherMode.cycleType=G_CYC_1CYCLE;gDP.otherMode.depthCompare=gDP.otherMode.depthUpdate=0;
 gSP.geometryMode=10485764;gSP.texture.on=1;gSP.matrix.rmgxrForcedCombined=false;gSP.matrix.modelViewi=0;gSP.matrix.rmgxrDmaMatrix[0]=false;
 gSP.textureTile[0]=gSP.textureTile[1]=nullptr;
 gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;
 gDP.scissor.ulx=12;gDP.scissor.uly=16;gDP.scissor.lrx=308;gDP.scissor.lry=224;
 std::copy(cp,cp+16,&gSP.matrix.projection[0][0]);std::copy(cp,cp+16,&gSP.matrix.combined[0][0]);
 for(unsigned i=0;i<6;++i){vertices[i]={};vertices[i].x=clip[i][0];vertices[i].y=clip[i][1];vertices[i].z=clip[i][2];vertices[i].w=clip[i][3];vertices[i].a=clip[i][4];}
 p.verticesCount=6;p.elements=nullptr;p.rmgxrRoute=0;p.rmgxrScreenSpace=false;
 gEnvironmentMeshes.Reset();overlay::gSharedPhase.Reset();
 auto proof=ObserveEnvironmentMesh(p,false);assert(proof.active&&proof.canvas&&proof.lens[0]>1&&proof.lens[1]>1);
 auto oldLens=gEnvironmentCanvasLens;{EnvironmentDrawScope scope(proof);assert(gEnvironmentCanvasLens==proof.lens);}assert(gEnvironmentCanvasLens==oldLens);
 overlay::gSharedPhase.World();assert(!ObserveEnvironmentMesh(p,false));overlay::gSharedPhase.Reset();gEnvironmentMeshes.Reset();
 gDP.otherMode.depthCompare=1;assert(!ObserveEnvironmentMesh(p,false));gDP.otherMode.depthCompare=0;gEnvironmentMeshes.Reset();
 gDP.colorImage.address=1024;assert(!ObserveEnvironmentMesh(p,false));gDP.colorImage.address=2097152;gEnvironmentMeshes.Reset();
 vertices[0].modify=MODIFY_XY;assert(!ObserveEnvironmentMesh(p,false));vertices[0].modify=0;
 std::cout<<"Camera-slot far canvas production observer PASS: captured inset raster, recovered lens, scoped lens restore, late/depth/target/modified guards\n";
 overlay::gSharedPhase.Reset();
 gDP.otherMode._u64=0x82c3f0f0a4000ULL;
 gDP.colorImage.address=1939456;
 p.rmgxrRoute=1;
 for(const auto& sample:kFZeroFarCover){
  std::copy_n(sample.projection,16,&gSP.matrix.projection[0][0]);
  std::copy_n(sample.projection,16,&gSP.matrix.combined[0][0]);
  for(unsigned i=0;i<16;++i)(&gSP.matrix.modelView[0][0][0])[i]=(i%5==0)?1.f:0.f;
  for(unsigned i=0;i<6;++i){
   const auto& v=sample.vertices[i];vertices[i]={};
   vertices[i].x=v[0];vertices[i].y=v[1];vertices[i].z=v[2];vertices[i].w=v[3];vertices[i].a=1;
  }
  gEnvironmentMeshes.Reset();
  const auto current=ObserveEnvironmentMesh(p,false);
  assert(ObserveFarFogEnvironment(p,false)); // These draws also qualify for the broad rule.
  assert(current.active&&current.canvas&&current.lens[0]>0&&current.lens[1]>0);
  p.rmgxrRoute=2;
  assert(!ObserveCameraSlotFarCanvas(p,false)); // The matching source-only callback stays original.
  p.rmgxrRoute=1;
 }
 std::cout<<"F-Zero X: 12 current captures keep angular coverage despite overlapping remote-sky proof; source-only callbacks excluded\n";

 }
 {
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=1024;gDP.depthImageAddress=2223360;gDP.otherMode._u64=0x182cff0f0a4000ULL;gDP.combine.mux=0x3a24a3ff1ffc9238ULL;
 gSP.geometryMode=516;gSP.texture.on=1;gDPTile tiles[2]{};tiles[1].imageAddress=1;gSP.textureTile[0]=&tiles[0];gSP.textureTile[1]=&tiles[1];
 gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;
 const float raster[16]={.00155639648f,0,0,0,0,-.00207519531f,0,0,0,0,-.0000457763672f,0,-1,1,0,1};std::copy(raster,raster+16,&gSP.matrix.projection[0][0]);
 const float q[6][2]={{-1,-.59375f},{.990631104f,-.59375f},{-1,1},{-1,1},{.990631104f,-.59375f},{.990631104f,1}};
 for(unsigned j=0;j<6;++j){vertices[j]={};vertices[j].x=q[j][0];vertices[j].y=q[j][1];vertices[j].z=.045776f;vertices[j].w=vertices[j].a=1;}
 p.verticesCount=6;p.elements=nullptr;p.rmgxrRoute=0;p.rmgxrScreenSpace=false;
 rmgxr::mixed_raster::sourceLens=+[](Matrix&out){const Matrix lens{1.81065369f,0,0,0,0,2.41419983f,0,0,0,0,-1.00099182f,-1,0,0,-20.0099945f,0};return camera::InversePerspective(lens.data(),out);};
 for(bool world:{false,true}){overlay::gSharedPhase.Reset();if(world){overlay::gSharedPhase.WorldScissor(154624,{0,0,320,240});overlay::gSharedPhase.World();}
  const auto proof=ObserveEnvironmentMesh(p,false);assert(proof.active&&proof.canvas&&proof.raster&&proof.opaque&&std::abs(proof.lens[0]-1.81065369f)<.0001f);
  assert(!rmgxr::mixed_raster::opaqueCapture);{EnvironmentDrawScope scope(proof);assert(rmgxr::mixed_raster::opaqueCapture);}assert(!rmgxr::mixed_raster::opaqueCapture);
 }
 // Exercise material-domain alignment through the actual observer, not only
 // the pure helper. A clamped sampler must retain the accepted sky domain.
 tiles[1].masks=6;gSP.texture.scales=gSP.texture.scalet=1;gDP.otherMode.texturePersp=1;
 for(unsigned j=0;j<6;++j){vertices[j].s=(vertices[j].x+1)*80;vertices[j].t=vertices[j].y*32;}
 {const auto periodic=ObserveMixedRaster(p,false);assert(periodic.expanded&&periodic&&std::abs(periodic.bounds[1]-1.4f)<.00001f&&std::abs(periodic.phase+1.f/12)<.00001f);}
 tiles[1].clamps=1;{const auto clamped=ObserveMixedRaster(p,false);assert(clamped&&std::abs(clamped.bounds[1]-.990631104f)<.00001f);}tiles[1].clamps=0;
 // Captured flying-up sky extends below the N64 viewport. It remains the
 // same opaque material, even when the original screen crop has <1 period.
 for(unsigned j=0;j<6;++j){if(vertices[j].y<0)vertices[j].y=-2.34936523f;vertices[j].s=(vertices[j].x+1)*40.062671f-116;vertices[j].t=vertices[j].y*32;}
 gSP.texture.scales=gSP.texture.scalet=.5f;gDP.otherMode.texturePersp=0;tiles[1].masks=5;
 {const auto flight=ObserveMixedRaster(p,false);assert(flight.active&&flight.opaque&&flight.expanded&&flight.bounds[2]<-2&&flight.bounds[1]>.990631104f);assert(!rmgxr::mixed_raster::liveVertices);{EnvironmentDrawScope scope(flight);assert(rmgxr::mixed_raster::liveVertices&&rmgxr::mixed_raster::liveVertices!=&flight.live);}assert(!rmgxr::mixed_raster::liveVertices);}
 tiles[1].maskt=5;{const auto full=ObserveMixedRaster(p,false);assert(full.expanded);float lo=1e9f,hi=-1e9f;for(const auto&v:full.live){lo=std::min(lo,v.uv[1]*.25f);hi=std::max(hi,v.uv[1]*.25f);}assert(std::abs(lo)<.001f&&std::abs(hi-32)<.001f);}tiles[1].maskt=0;
 gDP.scissor.lrx=64;assert(!ObserveMixedRaster(p,false));gDP.scissor.lrx=320;gSP.viewport.vscale[0]=32;assert(!ObserveMixedRaster(p,false));gSP.viewport.vscale[0]=160;
 gDP.otherMode.depthCompare=1;assert(!ObserveMixedRaster(p,false));gDP.otherMode.depthCompare=0;
 tiles[0].imageAddress=1;assert(!ObserveMixedRaster(p,false));tiles[0].imageAddress=0;tiles[1].textureMode=TEXTUREMODE_FRAMEBUFFER;assert(!ObserveMixedRaster(p,false));tiles[1].textureMode=TEXTUREMODE_NORMAL;
 p.rmgxrRoute=2;assert(!ObserveMixedRaster(p,false));p.rmgxrRoute=0;assert(!ObserveMixedRaster(p,true));
 rmgxr::mixed_raster::sourceLens=nullptr;gSP.textureTile[0]=gSP.textureTile[1]=nullptr;
 std::cout<<"Mixed raster production observer PASS: actual captured source camera/combiner, both prior world phases, scoped opaque flag, depth/ordinary-image/feedback/route/LLE guards\n";
 }

 // Motion-confirmed camera-relative shell, exact paired source P/C matrices.
 {
  using namespace offset_fixture;gSP={};gDP={};VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=3887104;gDP.depthImageAddress=4040704;
  gDP.otherMode._u64=0x8ac0f0f0a4000ULL;gSP.geometryMode=8196;gSP.texture.on=1;gSP.textureTile[0]=&gDP.tiles[0];gDP.tiles[0].textureMode=TEXTUREMODE_NORMAL;
  gDP.scissor.ulx=gDP.scissor.uly=8;gDP.scissor.lrx=312;gDP.scissor.lry=232;gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;
  p.verticesCount=6;p.elements=nullptr;p.elementsCount=0;p.rmgxrRoute=0;
  for(unsigned i=0;i<6;++i){vertices[i]={};vertices[i].x=i%2?646:712;vertices[i].y=i%2?-128:12;vertices[i].z=-150;vertices[i].w=-126;vertices[i].a=1;}
  const auto set=[&](const Matrix&projection,const Matrix&combined){std::copy(projection.begin(),projection.end(),&gSP.matrix.projection[0][0]);std::copy(combined.begin(),combined.end(),&gSP.matrix.combined[0][0]);overlay::gSharedPhase.Reset();};
  gOffsetSky.Reset();gDirectSerial=100;set(projection0,combined0);assert(!ObserveOffsetSky(p,false));gDirectSerial=102;set(projection1,combined1);
  for(unsigned tile=0;tile<102;++tile){const auto proof=ObserveOffsetSky(p,false);assert(proof);if(two_d::StartsWorldPass({1,false,true,false,false,false,false},false,bool(proof)))overlay::gSharedPhase.World();assert(!overlay::gSharedPhase.world);}

  gDP.otherMode.depthCompare=1;assert(!ObserveOffsetSky(p,false));gDP.otherMode.depthCompare=0;vertices[0].a=.5f;assert(!ObserveOffsetSky(p,false));vertices[0].a=1;vertices[0].modify=MODIFY_XY;assert(!ObserveOffsetSky(p,false));vertices[0].modify=0;
  overlay::gSharedPhase.World();assert(!ObserveOffsetSky(p,false));overlay::gSharedPhase.Reset();gDP.tiles[0].textureMode=TEXTUREMODE_FRAMEBUFFER;assert(!ObserveOffsetSky(p,false));gDP.tiles[0].textureMode=TEXTUREMODE_NORMAL;assert(!ObserveOffsetSky(p,true));
  std::cout<<"Offset sky production observer PASS: paired camera movement, no depth/alpha/edited/lateworld/feedback/LLE admission\n";
 }

 { // Captured scaled sky camera behind an almost90%-width cinematic crop.
  Matrix projection={2.04682922f,0.0f,0.0f,0.0f,0.0f,2.72911072f,0.0f,0.0f,0.0f,0.0f,-2.30575562f,-2.28999329f,1458.37122f,-36.2150116f,6624.48584f,6592.90869f},combined={12.6640997f,0.0f,0.0f,0.0f,0.0f,16.885498f,0.0f,0.0f,0.0f,0.0f,-14.2661238f,-14.1686001f,0.00537109375f,-0.000324249268f,-13.7836914f,0.0190429688f},model={6.18717957f,0.0f,0.0f,0.0f,0.0f,6.18717957f,0.0f,0.0f,0.0f,0.0f,6.18717957f,0.0f,-712.5f,13.2697754f,2878.99951f,1.0f};
  VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=100;gDP.depthImageAddress=200;gDP.otherMode._u64=0x8ac6f0f0a4000ULL;gSP.geometryMode=8192;gSP.texture.on=1;
  gSP.matrix.modelViewi=0;gSP.matrix.rmgxrForcedCombined=false;gSP.matrix.rmgxrDmaMatrix[0]=false;
  std::copy(projection.begin(),projection.end(),&gSP.matrix.projection[0][0]);std::copy(combined.begin(),combined.end(),&gSP.matrix.combined[0][0]);std::copy(model.begin(),model.end(),&gSP.matrix.modelView[0][0][0]);
  gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;
  gDP.scissor.ulx=16;gDP.scissor.uly=8;gDP.scissor.lrx=303;gDP.scissor.lry=231;gDP.tiles[0].textureMode=TEXTUREMODE_NORMAL;gSP.textureTile[0]=&gDP.tiles[0];gSP.textureTile[1]=nullptr;
  SPVertex captured[3]{};float clips[3][4]={{88.654068f,118.198166f,-113.646561f,-99.1611557f},{88.654068f,168.85466f,-113.646561f,-99.1611557f},{126.64637f,118.198166f,-13.7836914f,0.0190429688f}};

  for(unsigned i=0;i<3;++i){captured[i].x=clips[i][0];captured[i].y=clips[i][1];captured[i].z=clips[i][2];captured[i].w=clips[i][3];captured[i].a=1;}
  Params cap{captured,3};gEnvironmentMeshes.Reset();overlay::gSharedPhase.Reset();
  assert(rmgxr::environment_mesh::CinematicCrop(320,240,gSP.viewport.vscale,gSP.viewport.vtrans,{16,8,303,231}));
  const auto sky=ObserveEnvironmentMesh(cap,false);assert(sky);assert(!sky.canvas&&!sky.raster&&!sky.cameraBackdrop);
  auto displaced=model;displaced[12]+=1;const auto altered=camera::Multiply(projection,displaced);Matrix inverse;assert(camera::InverseCameraProjection(projection.data(),inverse,true));assert(!rmgxr::environment_mesh::CameraCancelled(projection,altered,inverse));
  assert(!rmgxr::environment_mesh::CinematicCrop(320,240,gSP.viewport.vscale,gSP.viewport.vtrans,{18,8,301,231}));
  std::cout<<"Rounded cinematic sky observer PASS: exact source crop/3 clipped refs/scaled model, camera cancellation; asymmetric/narrow/displaced mesh guards\n";
 }

 { // Captured translated remote fog sky, including signed-W panels.
  Matrix projection={-1.38711548f,-1.86447144f,0.612884521f,0.612442017f,-2.07354736f,1.15240479f,-0.435333252f,-0.435012817f,-0.0790557861f,2.50328064f,0.657455444f,0.656967163f,-914.224365f,-185.656158f,-1789.13037f,-1767.81299f},model={1.0f,0.0f,0.0f,0.0f,0.0f,1.0f,0.0f,0.0f,0.0f,0.0f,1.0f,0.0f,852.809753f,-1056.99316f,0.0f,1.0f};
  VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=10;gDP.depthImageAddress=20;gDP.otherMode._u64=0x180c3fc8102048ULL;gSP.geometryMode=74244;gSP.matrix.modelViewi=0;gSP.matrix.rmgxrForcedCombined=false;gSP.matrix.rmgxrDmaMatrix[0]=false;
  std::copy(projection.begin(),projection.end(),&gSP.matrix.projection[0][0]);std::copy(model.begin(),model.end(),&gSP.matrix.modelView[0][0][0]);
  gSP.viewport.vscale[0]=145;gSP.viewport.vscale[1]=105;gSP.viewport.vtrans[0]=160;gSP.viewport.vtrans[1]=120;gDP.scissor.ulx=gDP.scissor.uly=16;gDP.scissor.lrx=304;gDP.scissor.lry=224;gDP.tiles[0].textureMode=TEXTUREMODE_NORMAL;gSP.textureTile[0]=&gDP.tiles[0];gSP.textureTile[1]=nullptr;
  const std::array<float,4> samples[]={{7934.33105f,2417.66382f,-2663.38232f,-2641.44653f},{7706.34473f,20623.0879f,-8913.40137f,-8886.92383f},{22071.8809f,12639.2285f,-5897.41211f,-5873.15527f},{7706.34473f,20623.0879f,-8913.40137f,-8886.92383f},{13203.585f,20049.166f,-5304.81152f,-5280.99072f},{22071.8809f,12639.2285f,-5897.41211f,-5873.15527f},{8386.28223f,-7847.96484f,867.098694f,886.468506f},{10061.1133f,-2590.90112f,-904.113525f,-883.460144f},{23342.7793f,-16160.2598f,4007.15698f,4024.21582f},{10061.1133f,-2590.90112f,-904.113525f,-883.460144f},{28043.7051f,-1410.97681f,-962.138794f,-941.479431f},{23342.7793f,-16160.2598f,4007.15698f,4024.21582f},{3547.21875f,-11346.458f,1973.99194f,1992.56763f},{8386.28223f,-7847.96484f,867.098694f,886.468506f},{9767.07227f,-25977.252f,7113.22754f,7128.05664f},{8386.28223f,-7847.96484f,867.098694f,886.468506f},{23342.7793f,-16160.2598f,4007.15698f,4024.21582f},{9767.07227f,-25977.252f,7113.22754f,7128.05664f},{9767.07227f,-25977.252f,7113.22754f,7128.05664f},{14699.9316f,-13793.2402f,6334.14795f,6349.50977f},{854.933716f,-18708.9785f,7753.58252f,7767.93945f},{14699.9316f,-13793.2402f,6334.14795f,6349.50977f},{9459.5166f,3923.23022f,7712.16748f,7726.48438f},{854.933716f,-18708.9785f,7753.58252f,7767.93945f},{7471.48145f,-7471.48047f,7456.9458f,7471.48145f},{7734.79395f,-613.2229f,7720.46875f,7734.79395f},{5022.26172f,-7747.86133f,7733.52441f,7747.8623f},{4253.75439f,-7750.31348f,7735.97559f,7750.3125f},{7732.27246f,3465.31592f,7717.95557f,7732.27246f},{-7784.26758f,-648.315918f,7769.9502f,7784.26758f},{3547.21875f,-11346.458f,1973.99194f,1992.56763f},{-7501.42188f,-27111.3027f,7169.28613f,7184.1084f},{-2607.74707f,-11752.3184f,1994.53979f,2013.11279f},{-7501.42188f,-27111.3027f,7169.28613f,7184.1084f},{-21866.959f,-19127.4434f,4153.29688f,4170.33984f},{-2607.74707f,-11752.3184f,1994.53979f,2013.11279f},{-8181.36035f,1359.74927f,-2611.21411f,-2589.28394f},{-9562.15039f,19489.0371f,-8857.34277f,-8830.87207f},{-3342.29688f,4858.24316f,-3718.10767f,-3695.38306f},{-9562.15039f,19489.0371f,-8857.34277f,-8830.87207f},{2812.66895f,5264.10352f,-3738.65552f,-3715.92822f},{-3342.29688f,4858.24316f,-3718.10767f,-3695.38306f},{7934.33105f,2417.66382f,-2663.38232f,-2641.44653f},{2812.66895f,5264.10352f,-3738.65552f,-3715.92822f},{7706.34473f,20623.0879f,-8913.40137f,-8886.92383f},{2812.66895f,5264.10352f,-3738.65552f,-3715.92822f},{-9562.15039f,19489.0371f,-8857.34277f,-8830.87207f},{7706.34473f,20623.0879f,-8913.40137f,-8886.92383f},{7706.34473f,20623.0879f,-8913.40137f,-8886.92383f},{-994.378784f,23125.0527f,-6633.82129f,-6609.00586f},{13203.585f,20049.166f,-5304.81152f,-5280.99072f},{-27232.9844f,-5718.67676f,3781.46021f,3798.75342f},{-25847.0098f,3792.48608f,3128.48682f,3146.23315f},{-27923.627f,9918.74609f,-1596.49146f,-1575.28979f},{-25847.0098f,3792.48608f,3128.48682f,3146.23315f},{-26288.3633f,13796.5918f,-312.07074f,-291.823975f},{-27923.627f,9918.74609f,-1596.49146f,-1575.28979f},{-22369.1074f,-4393.99219f,6002.51904f,6018.17041f},{-12192.2754f,369.468506f,9344.03223f,9357.20215f},{-20709.1504f,20416.875f,2303.7771f,2322.07861f},{-12192.2754f,369.468506f,9344.03223f,9357.20215f},{-697.112427f,22367.6172f,5849.76807f,5865.42578f},{-20709.1504f,20416.875f,2303.7771f,2322.07861f},{15923.0166f,25484.2578f,-6090.94629f,-6066.56738f},{18045.5566f,24822.1523f,-3241.15479f,-3218.86841f},{26964.5195f,13520.9492f,-1773.85181f,-1752.63062f},{18045.5566f,24822.1523f,-3241.15479f,-3218.86841f},{25108.9395f,17167.5078f,-478.917419f,-458.6521f},{26964.5195f,13520.9492f,-1773.85181f,-1752.63062f},{9499.20898f,-4978.03711f,9486.1709f,9499.20898f},{7507.31055f,-9645.11621f,9632.16992f,9645.11621f},{9440.12793f,-9440.12891f,9427.03613f,9440.12793f},{-22369.1074f,-4393.99219f,6002.51904f,6018.17041f},{-15306.4111f,-12045.6211f,8763.70801f,8777.33984f},{-12192.2754f,369.468506f,9344.03223f,9357.20215f},{-15306.4111f,-12045.6211f,8763.70801f,8777.33984f},{-4318.87793f,-14425.6758f,9792.09473f,9804.95703f},{-12192.2754f,369.468506f,9344.03223f,9357.20215f},{-9414.53418f,-9414.5332f,9401.3877f,9414.53418f},{-6854.58398f,-9660.75293f,9647.79199f,9660.75293f},{-9509.75586f,-4671.33789f,9496.69043f,9509.75488f},{-9509.75586f,-4671.33789f,9496.69043f,9509.75488f},{-6854.58398f,-9660.75293f,9647.79199f,9660.75293f},{-1148.05811f,-9654.51074f,9641.55566f,9654.51074f},{-697.112427f,22367.6172f,5849.76807f,5865.42578f},{12468.9951f,1980.26245f,9268.49609f,9281.67188f},{19180.207f,23033.709f,2173.71655f,2192.03247f},{12468.9951f,1980.26245f,9268.49609f,9281.67188f},{25551.6797f,7165.26562f,2961.02734f,2978.79272f},{19180.207f,23033.709f,2173.71655f,2192.03247f},{18045.5566f,24822.1523f,-3241.15479f,-3218.86841f},{19180.207f,23033.709f,2173.71655f,2192.03247f},{25108.9395f,17167.5078f,-478.917419f,-458.6521f},{19180.207f,23033.709f,2173.71655f,2192.03247f},{25551.6797f,7165.26562f,2961.02734f,2978.79272f},{25108.9395f,17167.5078f,-478.917419f,-458.6521f},{-20709.1504f,20416.875f,2303.7771f,2322.07861f},{-1330.02905f,34429.7656f,-2129.84595f,-2108.36182f},{-19940.9219f,22328.4141f,-3116.63062f,-3094.35889f},{-1330.02905f,34429.7656f,-2129.84595f,-2108.36182f},{-12028.6836f,28050.9355f,-4927.24609f,-4903.67529f},{-19940.9219f,22328.4141f,-3116.63062f,-3094.35889f},{9671.10645f,29476.2012f,-4997.75977f,-4974.18066f},{-1314.35291f,31855.1035f,-6025.71143f,-6001.36377f},{-1330.02905f,34429.7656f,-2129.84595f,-2108.36182f},{-1314.35291f,31855.1035f,-6025.71143f,-6001.36377f},{-12028.6836f,28050.9355f,-4927.24609f,-4903.67529f},{-1330.02905f,34429.7656f,-2129.84595f,-2108.36182f}};
  SPVertex fogVertices[3]{};Params cap{fogVertices,3};unsigned accepted=0;
  for(unsigned start=0;start<std::size(samples);start+=3){for(unsigned i=0;i<3;++i){const auto&v=samples[start+i];fogVertices[i].x=v[0];fogVertices[i].y=v[1];fogVertices[i].z=v[2];fogVertices[i].w=v[3];fogVertices[i].a=1;}overlay::gSharedPhase.Reset();assert(ObserveFarFogEnvironment(cap,false));++accepted;}
  gDP.otherMode.depthCompare=1;assert(!ObserveFarFogEnvironment(cap,false));gDP.otherMode.depthCompare=0;gSP.geometryMode&=~G_FOG;assert(!ObserveFarFogEnvironment(cap,false));gSP.geometryMode=74244;
  overlay::gSharedPhase.ObserveWorldScope(overlay::DmaMenuScope(),true);overlay::gSharedPhase.World();assert(!ObserveFarFogEnvironment(cap,false));overlay::gSharedPhase.Reset();
  fogVertices[0].a=.5;assert(!ObserveFarFogEnvironment(cap,false));fogVertices[0].a=1;fogVertices[0].modify=MODIFY_XY;assert(!ObserveFarFogEnvironment(cap,false));fogVertices[0].modify=0;
  for(auto&v:fogVertices){v.x=0;v.y=0;v.z=-1;v.w=1;}assert(!ObserveFarFogEnvironment(cap,false));assert(!ObserveFarFogEnvironment(cap,true));
  std::cout<<"Far fog sky observer PASS: "<<accepted<<" actual sampled triangles across19 source batches; depth/near/nonfog/alpha/modified/lateworld/LLE guards\n";
 }

 { // Current missing sky: no-fog identity bank and moving fog bank.
  unsigned batches=0;
  for(const auto&r:remote_sky_fixture::rows){
   VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=1048576;gDP.depthImageAddress=4040704;gDP.otherMode._u64=r.mode;gSP.geometryMode=r.geometry;
   gSP.matrix.modelViewi=0;gSP.matrix.rmgxrForcedCombined=false;gSP.matrix.rmgxrDmaMatrix[0]=false;std::copy_n(r.p,16,&gSP.matrix.projection[0][0]);std::copy_n(r.m,16,&gSP.matrix.modelView[0][0][0]);
   gSP.viewport.vscale[0]=145;gSP.viewport.vscale[1]=105;gSP.viewport.vtrans[0]=160;gSP.viewport.vtrans[1]=120;gDP.scissor.ulx=gDP.scissor.uly=16;gDP.scissor.lrx=304;gDP.scissor.lry=224;gSP.textureTile[0]=gSP.textureTile[1]=nullptr;
   SPVertex v[6]{};for(unsigned i=0;i<r.count;++i){v[i].x=r.clip[i][0];v[i].y=r.clip[i][1];v[i].z=r.clip[i][2];v[i].w=r.clip[i][3];v[i].a=1;}Params cap{v,r.count};overlay::gSharedPhase.Reset();
   assert(ObserveFarFogEnvironment(cap,false));assert(ObserveEnvironmentMesh(cap,false));overlay::gSharedPhase.World();assert(ObserveFarFogEnvironment(cap,false));
   overlay::gSharedPhase.ObserveWorldScope(overlay::DmaMenuScope(),true);assert(!ObserveFarFogEnvironment(cap,false));++batches;
  }
  std::cout<<"Remote sky current capture PASS: "<<batches<<" sampled source batches including no-fog/identity and translated-fog cameras; nondepth continuation accepted, target-depth guard retained\n";
 }

 { // Tooie US, Spiral Mountain. Same geometry family in the title and gameplay.
  u32 header[]{0,0,0,0,0xc2e9aa9aU,0x475d70aaU};
  HEADER=reinterpret_cast<u8*>(header);
  gSP={};gDP={};
  VI.width=gDP.colorImage.width=304;VI.height=228;
  assert(two_d::LogicalHeight(VI.height)==240);
  gDP.colorImage.address=4055616;gDP.depthImageAddress=1275968;
  gSP.geometryMode=0x200404;gDP.otherMode._u64=0x98ac3f0f0a4000ULL;
  gSP.texture.on=1;gDP.tiles[0].textureMode=TEXTUREMODE_NORMAL;gSP.textureTile[0]=&gDP.tiles[0];
  gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=152;gSP.viewport.vtrans[1]=114;
  gDP.scissor.lrx=304;
  SPVertex v[6]{};
  for(unsigned i=0;i<6;++i){
   v[i].w=100+10*i;v[i].z=v[i].w-5;v[i].x=(int(i)-2)*20;v[i].y=i%2?20:-20;v[i].a=1;
  }
  Params cap{v,6};
  const auto observe=[&]{
   gEnvironmentMeshes.Reset();overlay::gSharedPhase.Reset();
   return ObserveEnvironmentMesh(cap,false);
  };
  const auto load=[&](const Matrix&proj,std::array<float,4> last,unsigned bars){
   std::copy_n(proj.data(),16,&gSP.matrix.projection[0][0]);
   std::copy_n(proj.data(),12,&gSP.matrix.combined[0][0]);
   std::copy_n(last.data(),4,&gSP.matrix.combined[3][0]);
   gSP.viewport.vscale[1]=114-bars;gDP.scissor.uly=bars;gDP.scissor.lry=228-bars;
   const auto proof=observe();
   assert(proof&&proof.finiteSky&&!proof.canvas&&!proof.raster&&!proof.cameraBackdrop);
   {
    EnvironmentDrawScope dome(proof);assert(gFiniteSkyDraw);
    { EnvironmentDrawScope other(false);assert(!gFiniteSkyDraw); }
    assert(gFiniteSkyDraw);
   }
   assert(!gFiniteSkyDraw);
   assert(ObserveEnvironmentMesh(cap,false)); // further tiles on this camera
  };
  load({.398391724f,.133834839f,.460128784f,.459640503f,0,1.81520081f,-.0398864746f,-.0398406982f,
        .950149536f,-.0561065674f,-.192932129f,-.192718506f,1910.40332f,-2771.07104f,560.34259f,564.730896f},
       {.0239257812f,-.0249176025f,-4.9743042f,.00775146484f},28);
  gDP.scissor.uly+=2;assert(!observe());gDP.scissor.uly-=2;
  gSP.viewport.vscale[1]=100;assert(!observe());
  // At this angle the residual in W becomes 0.093 game units in view space.
  load({-.449249268f,-.550735474f,-.403060913f,-.402832031f,0,1.22987366f,-.222854614f,-.222732544f,
        -.927185059f,.266845703f,.195281982f,.195175171f,-221.36853f,-540.687988f,937.003418f,941.490479f},
       {-.0101928711f,.00476074219f,-4.96643066f,.0467224121f},0);
  header[5]^=1;assert(!observe());header[5]^=1;
  gDP.otherMode.depthCompare=1;assert(!observe());gDP.otherMode.depthCompare=0;
  gSP.matrix.combined[0][0]+=.0001f;assert(!observe());gSP.matrix.combined[0][0]=gSP.matrix.projection[0][0];
  gSP.matrix.combined[3][0]+=.1f;assert(!observe());
  HEADER=nullptr;
  std::cout<<"Tooie sky PASS: matched raw raster and letterbox, moving camera, displaced object guards\n";
 }

 { // The world and sky share this exact translated and scaled eye frame.
  namespace mesh=rmgxr::environment_mesh;
  Matrix lens{},model{};
  lens[0]=lens[5]=1;lens[14]=-2;lens[11]=-.2f;lens[15]=.2f;
  model[0]=model[5]=1;model[10]=model[11]=-.5f;
  model[12]=.014f;model[13]=-.02f;model[14]=-5;model[15]=.045f;
  for(float scale:{.01f,.04f,1.f})for(float ipd:{-.032f,.032f}){
   Matrix placement{};
   placement[0]=placement[5]=scale/100;placement[11]=-scale/100;
   placement[12]=.21f+ipd;placement[13]=.18f;placement[15]=1-scale;
   Matrix transform{};
   assert(mesh::FiniteSky(lens,model.data(),placement,transform));
   auto pos=project(model,{1000,400,-5500,1});
   const auto expected=project(placement,{1000,400,-5500,1});
   // Native triangle shader substitutes 1 in the unused source depth slot.
   const auto actual=project(transform,{pos[0],pos[1],1,pos[3]});
   for(int r:{0,1,3})assert(std::abs(actual[r]-expected[r])<.0001f);
   assert(std::abs(actual[2]-.9999f*actual[3])<.0001f);
  }
 }

}
