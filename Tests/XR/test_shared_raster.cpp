#include <cassert>
#include <iostream>
#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRBackdropMath.h"
#include "RMGXRCameraProjectionFactor.h"
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;namespace d=rmgxr::two_d;namespace c=rmgxr::camera;
int main(){
 {
  using namespace rmgxr;
  shared_raster::Phase phase{};
  for(auto role:{d::Role::Ui,d::Role::Resolve,d::Role::Veil,d::Role::AlreadyDrawn})phase.ObserveHiddenBackdrop(1,role);
  phase.ObserveHiddenBackdrop(2,d::Role::Background);
  assert(!phase.ScreenObjectBackdrop());
  // Yoshi F8 6777: hidden tiles, three scene sprites, native character,
  // detached coin, then the fruit meter. No visible backdrop is requested.
  const float lens[]={2.06060791f,0,0,0,0,2.74746704f,0,0,0,0,-1.01612854f,-1,0,0,-253.694595f,-170.302704f};
  screen_object::RowHistory history;
  for(int pass=0;pass<2;++pass){
   phase.Reset();assert(!phase.ScreenObjectBackdrop());
   phase.ObserveHiddenBackdrop(1,d::Resolve({0,false,false,false,true,false,false}));
   assert(phase.ScreenObjectBackdrop()&&!phase.background);
   auto &plane=phase.screenObjects;
   history.Configure(plane,7,320,240,lens);
   if(phase.ScreenObjectBackdrop()){
    plane.Pending(11,lens,190.5f,195.75f);
    plane.Pending(11,lens,162,193);
    plane.Pending(11,lens,189.5f,197);
   }
   assert(plane.Native(11,lens,.771776917f,169,191,8));
   phase.World();plane.drained=true;
   plane.Record({224.75f,111.75f,240,127});
   if(pass)assert(plane.Object(11,lens,111.75f,127,8));
   for(float x:{18.75f,48.75f,77.75f,106.f})plane.Record({x,11.75f,x+23,31.75f});
   if(pass)assert(plane.closed);
   assert(history.Observe(plane));
  }
  phase.Reset();phase.World();phase.ObserveHiddenBackdrop(1,d::Role::Background);
  assert(!phase.ScreenObjectBackdrop());
 }
 _putenv_s("RMG_XR_SHARED_2D","1");VI.width=320;VI.height=228;gDP.colorImage.width=320;gDP.colorImage.address=0x279c0;gDP.depthImageAddress=0x5ce600;gSP.geometryMode=0x200004;
 // Observed Game1 early main-color rectangle tiles: original game projection
 // remains the preceding camera; source RDP rectangles ignore it.
 auto*p=&gSP.matrix.projection[0][0];p[0]=-2.4142f;p[5]=2.4142f;p[10]=1.01004f;p[11]=1;p[12]=1689.94f;p[13]=-31.3846f;p[14]=-40.3013f;p[15]=-20;
 unsigned checks=0;assert(o::SharedBackdrop(0,19,32,83,true,false,false));++checks;
 for(float x:{0.f,32.f,64.f,96.f,128.f,160.f,192.f,224.f,256.f,288.f})for(float y:{19.f,83.f,147.f}){assert(o::SharedBackdrop(x,y,x+32,y+64,true,false,false));++checks;}
 o::gSharedPhase.World();assert(!o::SharedBackdrop(0,19,32,83,true,false,false));o::gSharedPhase.Reset();assert(o::SharedBackdrop(0,19,32,83,true,false,false));checks+=2;
 assert(!o::SharedBackdrop(0,19,32,83,true,false,true));assert(!o::SharedBackdrop(0,19,32,83,true,true,false));assert(!o::SharedBackdrop(0,19,32,83,false,false,false));assert(!o::SharedBackdrop(-8,19,32,83,true,false,false));assert(!o::SharedBackdrop(0,19,0,83,true,false,false));checks+=5;
 for(unsigned cycle:{G_CYC_COPY,G_CYC_FILL}){gDP.otherMode.cycleType=cycle;assert(o::SharedBackdrop(0,19,32,83,true,false,false)==(cycle==G_CYC_COPY));++checks;}gDP.otherMode.cycleType=G_CYC_1CYCLE;
 gDP.otherMode.depthUpdate=1;assert(!o::SharedBackdrop(0,19,32,83,true,false,false));gDP.otherMode.depthUpdate=0;gDP.otherMode.depthCompare=1;assert(!o::SharedBackdrop(0,19,32,83,true,false,false));gDP.otherMode.depthCompare=0;checks+=2;
 gDP.colorImage.address=gDP.depthImageAddress;assert(!o::SharedBackdrop(0,19,32,83,true,false,false));gDP.colorImage.address=0x279c0;gDP.colorImage.width=64;assert(!o::SharedBackdrop(0,19,32,83,true,false,false));gDP.colorImage.width=320;checks+=2;
 std::fill(p,p+16,0);p[0]=2.f/320;p[5]=-2.f/240;p[12]=-1;p[13]=1;p[15]=1;assert(!o::SharedBackdrop(0,19,32,83,true,false,false));++checks;
 c::Matrix lens{};lens[0]=lens[5]=1;lens[10]=-1.02f;lens[11]=-1;lens[14]=-2.02f; c::Matrix inverse{},a{},b{};assert(c::InversePerspective(lens.data(),inverse));auto eye=lens;assert(rmgxr::backdrop::RotationOnly(inverse,eye,a));eye[12]=800;eye[13]=-1200;eye[14]=3000;assert(rmgxr::backdrop::RotationOnly(inverse,eye,b));for(int i=0;i<16;++i)assert(std::abs(a[i]-b[i])<1e-5f);checks+=3;
 for(float x:{-1.f,-.5f,0.f,.5f,1.f})for(float y:{-1.f,0.f,1.f}){float w=a[3]*x+a[7]*y+a[15];assert(w>0);assert(std::abs((a[0]*x+a[4]*y+a[12])/w-x)<1e-5f);assert(std::abs((a[1]*x+a[5]*y+a[13])/w-y)<1e-5f);++checks;}
 inverse[14]=0;assert(!rmgxr::backdrop::RotationOnly(inverse,eye,a));++checks;
 // Exact observed combined camera lens must be recoverable without ROM data.
 const float observed[16]={-2.4142f,0,0,0,0,2.4142f,0,0,0,0,1.01004f,1,1689.94f,-31.3846f,-40.3013f,-20};assert(c::InverseCameraProjection(observed,inverse));++checks;
 // Captured shifted orthographic sky canvas: no ROM/segment table used.
 VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=3887104;gDP.depthImageAddress=1024;
 gDP.otherMode._u64=0x882c3f0f0a4000ULL;gSP.geometryMode=8708;gSP.texture.on=1;o::gSharedPhase.Reset();
 const float scrolling[]={.00624084473f,0,0,0,0,.00833129883f,0,0,0,0,-.666656494f,0,-5,-3.71665955f,-1,1};
 std::copy(scrolling,scrolling+16,p);std::copy(scrolling,scrolling+16,&gSP.matrix.combined[0][0]);
 SPVertex tiles[6]{};for(unsigned i=0;i<6;++i){tiles[i].x=i%3==1?0:-1;tiles[i].y=i%3==2?1:.282363892f;tiles[i].z=-.333343506f;tiles[i].w=1;}
 struct Mesh{SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403;}mesh{tiles,6};
 assert(o::ScrollingRasterBackdrop(mesh)&&!o::PixelUI());++checks;
 o::gSharedPhase.World();assert(!o::ScrollingRasterBackdrop(mesh));o::gSharedPhase.Reset();++checks;
 gDP.otherMode.depthCompare=1;assert(!o::ScrollingRasterBackdrop(mesh));gDP.otherMode.depthCompare=0;++checks;
 gSP.geometryMode|=G_ZBUFFER;assert(!o::ScrollingRasterBackdrop(mesh));gSP.geometryMode&=~G_ZBUFFER;++checks;
 tiles[1].z+=.1;assert(!o::ScrollingRasterBackdrop(mesh));tiles[1].z=tiles[0].z;++checks;
 tiles[1].modify=MODIFY_XY;assert(!o::ScrollingRasterBackdrop(mesh));tiles[1].modify=0;++checks;
 assert(!o::ScrollingRasterBackdrop(mesh,true)&&!o::ScrollingRasterBackdrop(mesh,false,true));++checks;
 p[12]=-100;gSP.matrix.combined[3][0]=-100;assert(!o::ScrollingRasterBackdrop(mesh));++checks;
 // F8 33152: tree triangles precede all screen sprites. No pending HUD.
 {
  const float lens[]={2.06060791f,0,0,0,0,2.74746704f,0,0,0,0,-1.01612854f,-1,0,0,-253.694595f,-170.302704f};
  VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=1125568;gDP.depthImageAddress=2128064;
  gDP.otherMode._u64=0x8acb000553048ULL;gSP.geometryMode=0;gSP.texture.on=1;
  gSP.viewport.vtrans[1]=gSP.viewport.vscale[1]=120;
  std::copy(lens,lens+16,&gSP.matrix.projection[0][0]);
  SPVertex tree[3]{};
  for(auto&v:tree){v.w=330.157288f;v.z=254.837082f;v.x=-114.730545f;v.y=-104.835091f;}
  tree[1].y=-38.8958817f;tree[2].x=-65.2759552f;tree[2].y=tree[1].y;
  struct Draw:Mesh{bool rmgxrScreenSpace=false,rmgxrScreenBackdrop=false;};
  Draw draw{};draw.vertices=tree;draw.verticesCount=3;
  auto&phase=o::gSharedPhase;auto&plane=phase.screenObjects;
  auto&rows=o::gScreenObjectRows;rows={};
  phase.Reset();phase.Backdrop();o::ObserveScreenObjectNative(draw);assert(!plane.active);
  rows.known=true;rows.game=o::ScreenObjectGame();rows.width=320;rows.height=240;
  std::copy(lens,lens+16,rows.projection.begin());rows.style=12;rows.anchor={20.25f,12.75f,43.25f,32.75f};
  gSP.textureTile[0]=&gDP.tiles[0];gDP.tiles[0].textureMode=TEXTUREMODE_NORMAL;
  SPVertex quad[4]{};Draw sprite{};sprite.vertices=quad;sprite.verticesCount=4;sprite.rmgxrScreenSpace=true;
  const auto placeSprite=[&](float left){
   for(unsigned i=0;i<4;++i){auto&v=quad[i];v.x=left+(i&1?23.f:0.f);v.y=i&2?32.75f:12.75f;
    v.w=1;v.modify=MODIFY_XY|MODIFY_Z;}
  };
  rows.LearnPiece(rows.anchor,o::ScreenObjectStyle());
  for(bool hidden:{false,true})for(bool clipped:{false,true}){
   phase.Reset();o::ObserveScreenObjectNative(draw);assert(!plane.active);
   if(hidden)phase.ObserveHiddenBackdrop(1,d::Role::Background);else phase.Backdrop();
   if(clipped){
    // The fully clipped sprite still carries a stale projection. It cannot
    // reset the trained row, add a pending pixel batch or block the tree.
    placeSprite(-23.f);p[5]=1;
    assert(o::ScreenObjectUI(sprite,true)&&!o::ScreenObjectUI(sprite));
    assert(!o::ScreenObjectWorld(sprite)&&!plane.configured&&!plane.pending&&!plane.samples&&rows.known);
    p[5]=lens[5];
   }
   tree[2].z+=1;o::ObserveScreenObjectNative(draw);assert(!plane.active);tree[2].z=tree[1].z;
   o::ObserveScreenObjectNative(draw);phase.World();
   assert(plane.active&&plane.drained&&!plane.pending&&std::abs(plane.depth-.771865688f)<1e-6f);
   assert(plane.Object(o::DmaMenuScope(),lens,168,199,8));
   assert(plane.Object(o::DmaMenuScope(),lens,119.75f,137,8));
   assert(plane.Native(o::DmaMenuScope(),lens,.771776917f,112,131,8));
   if(clipped){
    // A matching stage sprite offscreen at another height must not close
    // the pass, nor should a visible item away from the learned origin.
    plane.Record({-23.f,80.f,0.f,100.f},o::ScreenObjectStyle());
    plane.Record({150.f,12.75f,173.f,32.75f},o::ScreenObjectStyle());
    assert(!plane.closed);
    // After native geometry the same clipped piece must still end the pass.
    assert(!o::ScreenObjectWorld(sprite)&&!plane.pending);
   }else plane.Record(rows.anchor,12);
   assert(plane.closed&&!plane.Object(o::DmaMenuScope(),lens,12,32,8));
   ++checks;
  }
  // A partially visible sprite before the backdrop may already own HUD
  // pixels. Zero pending objects alone must never admit a native-first pass.
  phase.Reset();placeSprite(-22.f);
  assert(o::ScreenObjectUI(sprite)&&!o::ScreenObjectWorld(sprite)&&plane.configured&&!plane.pending);
  phase.Backdrop();o::ObserveScreenObjectNative(draw);
  assert(!plane.active&&!plane.drained&&!plane.planarWitness);++checks;
 }
 std::cout<<checks<<" shared raster checks PASS: actual early tile grid; phase/world reset; feedback/S2DEX/UI/target/depth/clear guards, original COPY admitted; recovered source lens; direct rotation-only rays ignore head translation/IPD\n";
}
