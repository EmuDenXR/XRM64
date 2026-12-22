#include "RMGXRScreenObjectPlane.h"
#include <cassert>
#include <iostream>
int main(){using namespace rmgxr::screen_object;
 const float lens[]={2.06060791f,0,0,0,0,2.74746704f,0,0,0,0,-1.01612854f,-1,0,0,-253.694595f,-170.302704f};
 RowHistory history;Plane frame;history.Configure(frame,7,320,240,lens);
 frame.Pending(11,lens,133,153);frame.Pending(11,lens,157.5f,165);
 assert(frame.Native(11,lens,254.715164f/330.037292f,144,156,8));
 for(float x:{18.75f,48.75f,77.75f,106.75f,135.75f})frame.Record({x,11.75f,x+23,31.75f});
 assert(history.Observe(frame)&&history.known);
 // Captured moving scene: one detached stage fruit133..153, other sprites175..197,
 // native character175..193. Old all-bands-touch rejects it; role/depth flickers.
 for(unsigned motion=0;motion<64;++motion){frame.Reset();history.Configure(frame,7,320,240,lens);assert(frame.stablePass);
  frame.Record({215.5f,133,238.5f,153});frame.Pending(11,lens,133,153);
  frame.Record({153.25f,175.5f,170.5f,192.75f});frame.Pending(11,lens,175.5f,192.75f);
  frame.Record({154.5f,189.5f,170,197});frame.Pending(11,lens,189.5f,197);
  const float liveDepth=(254.715164f+motion*.05f)/(330.037292f+motion*.05f);
  assert(frame.Native(11,lens,liveDepth,175+motion*.1f,193+motion*.1f,8)&&frame.depth==liveDepth);frame.drained=true;
  // A detached high coin and dust sprites remain in this source scene pass.
  for(auto r:{std::array<float,4>{241,70.5f,276.5f,106},std::array<float,4>{138.5f,184.75f,144.5f,190.75f}}){frame.Record(r);assert(frame.Object(11,lens,r[1],r[3],8));}
  frame.Record({18.75f,11.75f,41.75f,31.75f});assert(frame.closed&&!frame.Object(11,lens,11.75f,31.75f,8));
  assert(!frame.Object(11,lens,189,197,8));
 }

 // Tower Climb, F8 draws 96..121. An auxiliary HUD piece learned earlier
 // can share the style and dimensions of a stage sprite before native depth.
 {
  constexpr std::uint64_t sharedStyle=128, rowStyle=12;
  auto towerHistory=history;
  towerHistory.style=rowStyle;
  towerHistory.LearnPiece({24,36,55,67},sharedStyle);
  Plane tower;
  towerHistory.Configure(tower,7,320,240,lens);
  assert(tower.stablePass);
  struct PrefixDraw { std::array<float,4> rect; std::uint64_t style; };
  const PrefixDraw prefix[] = {
   {{-61,164,-30,195},sharedStyle},
   {{82.5f,-104.25f,113.75f,-73},sharedStyle},
   {{355.75f,41,386.75f,72},sharedStyle},
   {{150.75f,-1.5f,173.75f,18.5f},63},
   {{-15.5f,103.75f,17.5f,136.75f},sharedStyle},
   {{74.25f,87.25f,137.25f,118.25f},256},
   {{290.75f,119.5f,353.75f,150.5f},256},
   {{108.5f,189.5f,124,197},64}
  };
  for(const auto& draw : prefix){
   const auto& rect=draw.rect;
   tower.Record(rect,draw.style);
   if(rect[2]>0&&rect[3]>0&&rect[0]<320&&rect[1]<240)
    tower.Pending(11,lens,rect[1],rect[3]);
  }
  assert(!tower.closed&&tower.pending==5);
  const float depth=254.715164f/330.037292f;
  assert(tower.Native(11,lens,depth,176.14f,187.33f,8)&&tower.depth==depth);
  tower.drained=true;
  tower.Record({90.5f,31.75f,105.75f,47},32);
  assert(tower.Object(11,lens,31.75f,47,8));
  tower.Record({18.75f,11.75f,41.75f,31.75f},rowStyle);
  assert(tower.closed&&!tower.Object(11,lens,11.75f,31.75f,8));
 }
 // A row of stage sprites at the edge can look exactly like the final UI.
 // Even when the first native draw fails the spatial fallback, only sprites
 // after that draw can teach the next frame its HUD boundary.
 {
  RowHistory rows;Plane mixed;rows.Configure(mixed,7,320,240,lens);
  for(float x:{18.f,48.f,78.f,108.f}){
   mixed.Record({x,10,x+23,30},40);mixed.Pending(11,lens,10,30);
  }
  assert(!mixed.Native(11,lens,.7f,160,180,8)&&mixed.planarWitness);
  assert(!rows.Observe(mixed)&&!rows.known&&!rows.pieceCount);
  mixed.Record({18,10,41,30},12);
  assert(!mixed.Native(11,lens,.7f,160,180,8));
  for(float x:{48.f,78.f,108.f})mixed.Record({x,10,x+23,30},12);
  assert(rows.Observe(mixed)&&rows.style==12&&rows.pieceCount==1&&rows.pieces[0].style==12);
  mixed.Reset();rows.Configure(mixed,7,320,240,lens);
  mixed.Pending(11,lens,10,30);assert(mixed.Native(11,lens,.7f,160,180,8));
  mixed.drained=true;mixed.Record({18,10,41,30},40);
  assert(mixed.Object(11,lens,10,30,8));
  mixed.Record({18,10,41,30},12);assert(mixed.closed);
 }
 // Post-native stage items can reuse the render state and dimensions of
 // earlier UI artwork. Only their screen locations differ. The initial
 // history is synthetic, the following bounds come from frames 25995..26000.
 {
  RowHistory rows;Plane stage;
  auto start=[&]{
   stage.Reset();rows.Configure(stage,7,320,240,lens);
   stage.Pending(11,lens,143.5f,160.75f);
   assert(stage.Native(11,lens,.771776915f,122.6f,165,8));
   stage.drained=true;
  };
  auto meter=[&]{
   for(float x:{18.75f,48.75f,77.75f,106.75f})stage.Record({x,11.75f,x+23,31.75f},12);
  };
  start();meter();
  stage.Record({10,10,33,30},63);
  stage.Record({10,10,27.25f,27.25f},128);
  stage.Record({10,10,29.5f,23.5f},128);
  assert(rows.Observe(stage)&&rows.pieceCount==4);
  auto item=[&](std::array<float,4> rect,std::uint64_t key){
   stage.Record(rect,key);
   assert(!stage.closed&&stage.Object(11,lens,rect[1],rect[3],8));
   assert(stage.depth==.771776915f);
  };
  start();
  item({83.5f,142.5f,100.75f,159.75f},128);
  item({32.5f,146,52,159.5f},128);
  item({248.5f,99.25f,271.5f,119.25f},63);
  item({250.5f,113.25f,273.5f,133.25f},63);
  stage.Record({331.5f,79.75f,346.75f,95},1032); // clipped coin
  item({50.25f,71.5f,84,105.25f},1128);
  assert(stage.Native(11,lens,.771747306f,90,140,8)); // transparent bubbles
  item({299.5f,79.75f,314.75f,95},1032);
  item({251.75f,140.75f,315,172},1256);
  item({150,100,173,120},12); // same size and style as the meter, mid-scene
  meter();assert(stage.closed);
  stage.Record({61,26.5f,82,47.5f},32);
  assert(rows.Observe(stage)&&rows.pieceCount==2);
  start();
  item({10,10,33,30},63); // obsolete location from the older row
  stage.Record({61.25f,26.5f,82.25f,47.5f},32);
  assert(stage.closed); // health icon still delimits a frame without the meter
 }
 // Empty VI updates do not forget the proven boundary. It never supplies a depth.
 Plane empty;assert(!history.Observe(empty)&&history.known);history.Configure(empty,7,320,240,lens);assert(empty.stablePass&&!empty.active&&empty.depth==0);
 // New title, lens or viewport cannot inherit a pass boundary.
 auto changedLens=history;float other[16];std::copy(lens,lens+16,other);other[5]*=1.01f;changedLens.Configure(empty,7,320,240,other);assert(!empty.stablePass&&!changedLens.known);
 auto changedSize=history;changedSize.Configure(empty,7,640,480,lens);assert(!empty.stablePass&&!changedSize.known);
 history.Configure(empty,8,320,240,lens);assert(!empty.stablePass&&!history.known);
 RowHistory negatives;Plane wrong;negatives.Configure(wrong,7,320,240,lens);wrong.pending=1;
 for(float x:{18.75f,48.75f,77.75f,106.75f})wrong.Record({x,11.75f,x+23,31.75f});
 assert(!negatives.Observe(wrong));wrong.planarWitness=true;wrong.planarInvalid=true;assert(!negatives.Observe(wrong));wrong.planarInvalid=false;wrong.ambiguous=true;assert(!negatives.Observe(wrong));
 std::cout<<"Stable object pass PASS: captured rounded HUD row learns final-pass boundary;64 moving/disconnected scene frames keep world role and live depth; exact HUD anchor closes pass; emptyVI holds roles only, new title/lens/viewport and no-native/invalid/ambiguous guards\n";
}
