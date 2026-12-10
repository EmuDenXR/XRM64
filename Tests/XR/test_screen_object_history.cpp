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
