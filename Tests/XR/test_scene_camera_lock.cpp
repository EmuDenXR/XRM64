#include "RMGXRSceneCameraLock.h"
#include "RMGXRDisplayListCamera.h"
#include "../../Source/RMG-Core/PaperMarioTabletop.hpp"
#include "RMGXRPaperDialogue.h"
#include "../../Source/RMG/XR/DialogueHudPlacement.hpp"
#include "RMGXRForcedProjection.h"
#include "../../Source/RMG/XR/NativeCameraProjection.hpp"
#include "../../Source/RMG/XR/FixedWorldInput.hpp"
#include <cassert>
#include <iostream>
#include <limits>
#include <vector>
using namespace rmgxr;
void equal(const camera::Matrix&a,const camera::Matrix&b){for(unsigned j=0;j<16;++j)assert(std::abs(a[j]-b[j])<.001f);}
static constexpr std::uint64_t MarioUs=0x635a2bff8b022326ULL,MarioEu=0xa03cf036bcc1c5d2ULL;
// A rotation lock keeps the current world-space camera center. Its view
// translation will generally differ from both of the input translations.
static camera::Matrix ExpectedLockedView(unsigned mode,const camera::Matrix& initial,const camera::Matrix& current){
 if(mode==2)return initial;
 auto pose=camera_lock::InverseRigid(initial);
 const auto moving=camera_lock::InverseRigid(current);
 for(unsigned i=12;i<15;++i)pose[i]=moving[i];
 return camera_lock::InverseRigid(pose);
}
// Whomp's Fortress: the camera root accounts for about 40% of samples,
// but almost all of the remaining rigid draws use translated level origins.
static void TestMarioTranslatedLevel(){
 const auto start=projection::PoseMatrix(XrPosef{projection::WorldRotation(9.4f,8.f,0),{-5,2,-7}});
 const auto moved=projection::PoseMatrix(XrPosef{projection::WorldRotation(-3.95f,8.f,0),{-3,3,-8}});
 auto level=[](camera_lock::Tracker& tracker,const camera::Matrix& root,unsigned rival=15,unsigned rotated=2){
  for(unsigned i=0;i<40;++i)tracker.Observe(root.data());
  for(unsigned i=0;i<60;++i){
   auto part=camera_lock::Identity();
   if(i<rotated)part[0]=part[5]=-1;
   part[12]=i<rival?1.f:float(i+2);
   tracker.Observe(camera::Multiply(root,part).data());
  }
 };
 for(auto rom:{MarioUs,MarioEu})for(unsigned mode:{1u,2u}){
  camera_lock::Tracker lock;
  lock.Policy(mode,rom);
  level(lock,start);
  assert(!lock.Active());
  lock.EndFrame();
  lock.EndFrame(); // a blank presentation between world frames
  lock.Policy(mode,rom);
  level(lock,moved);
  assert(lock.Active());
  const auto expected=ExpectedLockedView(mode,start,moved);
  equal(camera::Multiply(lock.Correction(),moved),expected);
  auto part=camera_lock::Identity();part[12]=7;part[14]=-3;
  equal(camera::Multiply(lock.Correction(),camera::Multiply(moved,part)),camera::Multiply(expected,part));
  lock.EndFrame();
  camera::Matrix current{},ref{};
  assert(lock.InputFrame(current.data(),ref.data()));
  equal(current,moved);equal(ref,start);
  camera::Matrix fixed{};
  assert(lock.FixedPositionView(fixed)==(mode==2));
  if(mode==2)equal(fixed,start);
  lock.Policy(mode);
  assert(!lock.WantsDisplayListView());
  assert(!lock.InputFrame(current.data(),ref.data()));
  lock.Observe(start.data());assert(!lock.Active());
 }
 auto rejected=[&](unsigned mode,std::uint64_t rom,unsigned rival,unsigned rotated){
  camera_lock::Tracker lock;
  lock.Policy(mode,rom);
  level(lock,start,rival,rotated);lock.EndFrame();
  lock.Observe(moved.data());assert(!lock.Active());
 };
 rejected(0,MarioUs,15,2);
 for(unsigned mode:{1u,2u}){
  rejected(mode,0,15,2);         // no change to the general lock
  rejected(mode,MarioUs,15,15); // too many competing rotations
  rejected(mode,MarioUs,20,0);  // ambiguous translation even with identical axes
  rejected(mode,MarioUs,1,0);   // the untracked tail could hide a competing pose
 }
}
static void TestDisplayListCamera(){
 using namespace camera_lock;
 constexpr unsigned roll=0x7000, pc=0x100, load=0x01020040, child=0x06000000;
 std::vector<std::uint8_t> ram(0x8000);
 auto word=[&](unsigned off,std::uint32_t v){std::memcpy(ram.data()+off,&v,4);};
 auto lens=Identity(), screen=Identity();
 lens[11]=-1; lens[15]=0;
 DisplayListCamera list;
 auto find=[&](){
  list.Projection(0x01010040,pc,roll,lens.data(),screen.data());
  return list.TakeView(ram.data(),unsigned(ram.size()));
 };
 // Object lists precede the single world draw. Never follow their pointers.
 const unsigned world=pc+500*16;
 for(unsigned at=pc;at<world;at+=16){
  word(at,load);word(at+4,roll-128);word(at+8,child);word(at+12,0xffffffff);
 }
 word(world,load);word(world+4,roll-64);word(world+8,child);
 assert(find()==roll-64);
 assert(list.TakeView(ram.data(),unsigned(ram.size()))==0);
 for(auto barrier:{0xb8000000u,0x06010000u,0x01030040u}){
  word(pc,barrier);assert(!find());
 }
 word(pc,load);word(world+4,roll-128);assert(!find());
 word(world+4,roll-64);word(world+8,0);assert(!find());
 word(world+8,child);screen[12]=2;assert(!find());screen=Identity();
 list.Projection(0x01010040,pc,roll,lens.data(),screen.data());
 assert(!list.TakeView(ram.data(),world+8));
 list.Projection(0x01010040,pc,roll,lens.data(),screen.data());
 list.Projection(0x01030040,pc,roll,lens.data(),screen.data());
 assert(!list.TakeView(ram.data(),unsigned(ram.size())));
 auto ref=Identity();
 ref[12]=-80;
 auto current=projection::PoseMatrix(XrPosef{projection::WorldRotation(37,-9,0),{1,3,-5}});
 for(auto rom:{MarioUs,MarioEu})for(unsigned mode:{1u,2u}){
  Tracker lock;
  lock.Policy(mode,rom);
  for(const auto& view:{ref,current}){
   assert(lock.WantsDisplayListView());
   lock.ObserveDisplayListView(view.data());
   assert(!lock.WantsDisplayListView());
   auto local=Identity();
   for(unsigned i=0;i<520;++i){
    local[12]=float(i+1);
    lock.Observe(camera::Multiply(view,local).data());
   }
   lock.Observe(view.data());
   if(view==current){
    assert(lock.Active());
    const auto expected=ExpectedLockedView(mode,ref,current);
    equal(camera::Multiply(lock.Correction(),camera::Multiply(view,local)),camera::Multiply(expected,local));
   }
   lock.EndFrame();
  }
  camera::Matrix actual{},reference{};
  assert(lock.InputFrame(actual.data(),reference.data()));
  equal(actual,current);equal(reference,ref);
  camera::Matrix fixed{};
  assert(lock.FixedPositionView(fixed)==(mode==2));
  if(mode==2)equal(fixed,ref);

  // A live switch must acquire a fresh reference without changing ROM.
  const unsigned other=mode==1?2:1;
  lock.Policy(other,rom);
  assert(!lock.InputFrame(actual.data(),reference.data())&&!lock.FixedPositionView(fixed));
  assert(lock.WantsDisplayListView());
  lock.ObserveDisplayListView(current.data());
  assert(!lock.Active());
  lock.EndFrame();
  lock.ObserveDisplayListView(ref.data());
  assert(lock.Active());
  equal(camera::Multiply(lock.Correction(),ref),ExpectedLockedView(other,current,ref));
  lock.EndFrame();
  assert(lock.InputFrame(actual.data(),reference.data()));
  equal(reference,current);

  lock.Reset();lock.Policy(mode,rom);
  auto bad=ref;bad[0]=0;
  lock.ObserveDisplayListView(bad.data());
  assert(lock.WantsDisplayListView());
  lock.Observe(ref.data());lock.EndFrame();lock.Observe(current.data());assert(!lock.Active());
  lock.Policy(0,rom);assert(!lock.WantsDisplayListView());
  lock.Policy(mode);assert(!lock.WantsDisplayListView());
 }
}
static void TestMarioOpeningDialogue(){
 using namespace camera_lock;
 std::vector<std::uint8_t> ram(0x33b180);
 auto put=[&](unsigned where,std::uint32_t value){std::memcpy(ram.data()+where,&value,sizeof value);};
 put(0x32d93c,0x8033b170);
 put(0x32d5e4,0x8033af90);
 put(0x33b17c,0x20001306);
 assert(MarioDialogue(MarioUs,ram.data(),ram.size()));
 assert(!MarioDialogue(MarioEu,ram.data(),ram.size()));
 assert(!MarioDialogue(MarioUs,nullptr,ram.size()));
 assert(!MarioDialogue(MarioUs,ram.data(),ram.size()-1));
 put(0x32d93c,0);assert(!MarioDialogue(MarioUs,ram.data(),ram.size()));
 put(0x32d93c,0x8033b170);put(0x33b17c,0x0c400201);
 assert(!MarioDialogue(MarioUs,ram.data(),ram.size()));

 auto intro=projection::PoseMatrix(XrPosef{projection::WorldRotation(18,52,0),{-287,141,287}});
 auto play=projection::PoseMatrix(XrPosef{projection::WorldRotation(62,-3,0),{200,-80,300}});
 for(unsigned mode:{1u,2u}){
  Tracker lock;
  auto frame=[&](bool dialogue,const Matrix& view){
   lock.Policy(mode,MarioUs,dialogue);
   lock.ObserveDisplayListView(view.data());
   lock.EndFrame();
  };
  frame(false,intro); // the first view can precede the dialogue by a frame
  frame(true,intro);frame(true,intro);
  frame(false,play);frame(false,play);
  Matrix current{},ref{};
  assert(lock.InputFrame(current.data(),ref.data()));
  equal(ref,mode==1 ? play : intro);
  frame(true,intro);frame(false,intro); // later conversations keep our gameplay angle
  assert(lock.InputFrame(current.data(),ref.data()));
  equal(ref,mode==1 ? play : intro);
 }
}
static void TestFollowYaw(){
 using namespace camera_lock;
 auto view=[](float yaw,float pitch,float roll,XrVector3f eye){
  using namespace projection;
  const auto q=QuaternionProduct(WorldRotation(0,0,roll),
      QuaternionProduct(WorldRotation(0,pitch,0),WorldRotation(yaw,0,0)));
  return Multiply(PoseMatrix({q,{}}),PoseMatrix({{0,0,0,1},{-eye.x,-eye.y,-eye.z}}));
 };
 const auto start=view(40,12,-23,{4,1,2});
 const XrVector3f eye{-7,2,-8};
 Tracker lock;
 lock.Policy(FollowYaw,MarioUs);
 lock.ObserveDisplayListView(start.data());
 lock.EndFrame();
 for(float yaw:{179.99f,-179.99f,-91.f,50.f,0.f}){
  for(float pitch:{-90.f,-87.2f,0.f,34.f,89.8f,90.f})for(float roll:{0.f,31.f}){
   if(std::abs(pitch)>89&&roll)continue; // roll and heading coincide at the pole
   const auto live=view(yaw,pitch,roll,eye),expected=view(yaw,12,0,eye);
   lock.Policy(FollowYaw,MarioUs);
   lock.ObserveDisplayListView(live.data());
   equal(camera::Multiply(lock.Correction(),live),expected);
   lock.EndFrame();
   camera::Matrix c,r;
   assert(lock.InputFrame(c.data(),r.data())&&!lock.FixedPositionView(r));
   equal(c,live);equal(r,expected);
   if(!roll){
    std::array<XrView,2> eyes{};
    for(auto& e:eyes)e.pose.orientation.w=1;
    std::array<float,4> basis{};
    assert(XR::MarioTabletopInput(eyes,{{0,0,0,1},{}},c,r,basis));
    assert(std::abs(basis[0]-1)<.001f&&std::abs(basis[1])<.001f);
   }
  }
 }
 // Test the US camera focus path separately from the eye-pivot fallback.
 std::vector<std::uint8_t> ram(0x33c730);
 auto put=[&](unsigned at,auto value){std::memcpy(ram.data()+at,&value,sizeof value);};
 put(0x32d93c,0x8033b170U);put(0x32d5e4,0x8033af90U);put(0x33b17c,0x0c400201U);
 const auto live=view(90,70,0,eye);
 for(unsigned i=0;i<3;++i){
  const float pos=std::array<float,3>{eye.x,eye.y,eye.z}[i];
  put(0x33c724+4*i,pos);
  put(0x33c718+4*i,pos-500.f*live[4*i+2]);
 }
 auto focus=ReadMarioFocus(MarioUs,ram.data(),ram.size());
 assert(std::abs(focus.Distance(live)-500.f)<.001f);
 assert(focus.Distance(start)==0);
 assert(!ReadMarioFocus(MarioEu,ram.data(),ram.size()).available);
 assert(!ReadMarioFocus(MarioUs,ram.data(),ram.size()-1).available);
 put(0x33c718,std::numeric_limits<float>::quiet_NaN());
 assert(!ReadMarioFocus(MarioUs,ram.data(),ram.size()).available);
 lock.Policy(FollowYaw,MarioUs,false,focus);
 lock.ObserveDisplayListView(live.data());
 const auto shown=camera::Multiply(lock.Correction(),live);
 auto expected=view(90,12,0,eye);
 for(unsigned i=0;i<3;++i){
  expected[12+i]=i==2?-500.f:0.f;
  for(unsigned j=0;j<3;++j)expected[12+i]-=expected[4*j+i]*focus.target[j];
 }
 equal(shown,expected);
 lock.EndFrame();
 camera::Matrix c,r;
 assert(lock.InputFrame(c.data(),r.data()));equal(r,shown);
 lock.Policy(1,MarioUs);
 assert(!lock.InputFrame(c.data(),r.data()));
}
int main(){
 TestFollowYaw();
 TestMarioOpeningDialogue();
 TestDisplayListCamera();
 TestMarioTranslatedLevel();
 camera_lock::Tracker tracker;XrPosef ref{projection::WorldRotation(25,-15,10),{2,3,-5}};
 auto initial=projection::PoseMatrix(ref);tracker.Policy(2);for(int i=0;i<12;++i)tracker.Observe(initial.data());assert(!tracker.Active());tracker.EndFrame();
 for(int frame=0;frame<120;++frame){XrPosef pose{projection::WorldRotation(frame*1.5f,frame*.2f,-frame*.1f),{float(frame)*.1f,2,-4}};const auto current=projection::PoseMatrix(pose);
  for(int j=0;j<12;++j)tracker.Observe(current.data());assert(tracker.Active());equal(camera::Multiply(tracker.Correction(),current),initial);
  // Dynamic object animation survives the one shared camera correction.
  auto object=camera_lock::Identity();object[12]=frame*.01f;equal(camera::Multiply(tracker.Correction(),camera::Multiply(current,object)),camera::Multiply(initial,object));tracker.EndFrame();float yaw=0;assert(tracker.InputYaw(yaw)&&std::abs(yaw-std::remainder(std::atan2(current[8],current[0])-std::atan2(initial[8],initial[0]),6.28318530718f))<.0001f);}
 tracker.Policy(0);equal(tracker.Correction(),camera_lock::Identity());tracker.Policy(1);for(int i=0;i<12;++i)tracker.Observe(initial.data());tracker.EndFrame();auto turned=projection::PoseMatrix(XrPosef{projection::WorldRotation(-40,5,0),{6,2,-9}});tracker.Observe(turned.data());auto a=initial,b=turned;a[12]=a[13]=a[14]=b[12]=b[13]=b[14]=0;equal(camera::Multiply(tracker.Correction(),b),a);
 // Publishing must not expose a partially observed next source frame.
 {camera_lock::Tracker held;held.Policy(2);for(int frame=0;frame<2;++frame){for(int j=0;j<12;++j)held.Observe(initial.data());held.EndFrame();}std::array<float,16>c{},r{};assert(held.InputFrame(c.data(),r.data()));auto next=initial;next[12]+=20;held.Observe(next.data());std::array<float,16>after{},reference{};assert(held.InputFrame(after.data(),reference.data()));equal(c,after);equal(r,reference);}
 {camera_lock::Tracker recover;recover.Policy(2);for(int frame=0;frame<2;++frame){for(int j=0;j<12;++j)recover.Observe(initial.data());recover.EndFrame();}std::array<float,16>c{},r{};assert(recover.InputFrame(c.data(),r.data()));auto moved=initial;moved[12]+=10;recover.Observe(moved.data());const auto visual=recover.Correction();recover.ResetInput();assert(!recover.InputFrame(c.data(),r.data()));equal(visual,recover.Correction());
  for(int frame=0;frame<2;++frame){for(int j=0;j<12;++j)recover.Observe(moved.data());recover.EndFrame();}assert(recover.InputFrame(c.data(),r.data()));equal(r,initial);equal(c,moved);}
 camera_lock::Tracker ambiguous;ambiguous.Policy(2);auto second=initial;second[12]+=1;for(int i=0;i<8;++i){ambiguous.Observe(initial.data());ambiguous.Observe(second.data());}ambiguous.EndFrame();ambiguous.Observe(initial.data());assert(!ambiguous.Active());
 auto bad=initial;bad[0]=NAN;camera::Matrix out;assert(!camera_lock::Rigid(bad.data(),out));bad=initial;for(int c=0;c<3;++c)for(int r=0;r<3;++r)bad[c*4+r]*=2;assert(!camera_lock::Rigid(bad.data(),out));bad=initial;bad[15]=0;assert(!camera_lock::Rigid(bad.data(),out));
 // Actual Kokiri Forest projection slots from the user's two source captures.
 camera::Matrix encodedA{-1.23143494f,.0405682698f,-.318569183f,-.317474365f,0,1.72733605f,.0738622397f,.0736083984f,-.413517624f,-.120859079f,.948664248f,.945404053f,-659.862671f,-47.6817474f,-25.9559422f,-5.90106201f};
 camera::Matrix encodedB{1.29644966f,.0131615624f,.0626389757f,.0624237061f,0,1.7193017f,-.121388853f,-.12097168f,.0817045197f,-.20910497f,-.994093239f,-.99067688f,684.330139f,-79.0575638f,-14.7461081f,5.27024841f};
 camera::Matrix cameraA{},cameraB{};assert(camera_lock::ProjectionView(encodedA.data(),cameraA)&&camera_lock::ProjectionView(encodedB.data(),cameraB));
 {camera_lock::Tracker encoded;encoded.Policy(2);for(int frame=0;frame<2;++frame){for(int j=0;j<20;++j)encoded.Observe(cameraA.data());encoded.EndFrame();}for(int j=0;j<20;++j)encoded.Observe(cameraB.data());assert(encoded.Active());const auto stable=camera::Multiply(encoded.Correction(),cameraB);for(unsigned j=0;j<16;++j)assert(std::abs(stable[j]-cameraA[j])<(j>=12?.05f:.0002f));encoded.EndFrame();std::array<float,16>cur{},ref{};assert(encoded.InputFrame(cur.data(),ref.data()));equal(cur,cameraB);equal(ref,cameraA);}
 auto ortho=camera_lock::Identity();assert(!camera_lock::ProjectionView(ortho.data(),cameraB));camera::Matrix lens{};lens[0]=1.3f;lens[5]=1.7f;lens[10]=-1.01f;lens[11]=-1;lens[14]=-20;assert(!camera_lock::ProjectionView(lens.data(),cameraB));lens[0]=NAN;assert(!camera_lock::ProjectionView(lens.data(),cameraB));
 // World camera and competing screen panel from No Mercy frame 12297.
 const camera::Matrix forcedWorld{.865966797f,0,-.943359375f,-.939682007f,0,3.37593079f,0,0,-2.3792572f,0,-.343353271f,-.342010498f,1519.17444f,-675.18866f,449.81604f,480};
 const camera::Matrix forcedUi{2.5319519f,0,0,0,0,-3.37593079f,0,0,0,0,1.00390625f,1,-243.067871f,171.498199f,350.428589f,381};
 const camera::Matrix empty{};
 camera::ForcedProjection solver;
 camera::Matrix forcedLensInverse{},worldPose{};
 assert(solver.Resolve(empty.data(),forcedWorld.data(),ortho.data(),true,false,1,forcedLensInverse));
 assert(camera_lock::ForcedView(forcedWorld.data(),worldPose));
 camera::Matrix uiPose{};
 assert(camera_lock::ForcedView(forcedUi.data(),uiPose)); // Rigid alone cannot distinguish it from a camera.
 auto scaled=forcedWorld;
 for(unsigned i=0;i<12;++i)scaled[i]*=2;
 assert(!camera_lock::ForcedView(scaled.data(),out));
 auto moved=projection::PoseMatrix(XrPosef{projection::WorldRotation(14,-8,5),{3,-2,5}});
 moved=camera::Multiply(worldPose,moved);
 const auto forcedLens=camera::Multiply(forcedWorld,camera_lock::InverseRigid(worldPose));
 const auto movedCombined=camera::Multiply(forcedLens,moved);
 camera::Matrix movedPose{};
 assert(camera_lock::ForcedView(movedCombined.data(),movedPose));
 camera_lock::Tracker forcedTracker;
 forcedTracker.Policy(2);
 for(unsigned i=0;i<79;++i)forcedTracker.Observe(worldPose.data());
 for(unsigned i=0;i<14;++i)forcedTracker.Observe(uiPose.data());
 forcedTracker.EndFrame();
 forcedTracker.Observe(movedPose.data());
 assert(forcedTracker.Active());
 const auto frozen=camera::Multiply(forcedTracker.Correction(),movedPose);
 for(unsigned i=0;i<16;++i)assert(std::abs(frozen[i]-worldPose[i])<(i>=12?.3f:.001f));
 assert(projection::ClampWorld({.0001f}).scale==.01f&&projection::ClampWorld({99}).scale==32);
 std::array<XrView,2>views{};for(auto&v:views){v.pose.orientation.w=1;v.fov={-.7f,.7f,.7f,-.7f};}std::array<projection::Matrix,2>eye;XrPosef anchor{{0,0,0,1},{0,0,0}};assert(projection::BuildNative(views,anchor,100,eye,.01f)&&projection::BuildNative(views,anchor,100,eye,32));
 static_assert(paper_tabletop::Supported(0x65eee53a,0xed7d733c));
 static_assert(!paper_tabletop::Supported(0x65eee53a,0));
 static_assert(paper_tabletop::CameraLock(paper_tabletop::Mode)==2);
 static_assert(paper_tabletop::CameraLock(0)==0&&paper_tabletop::CameraLock(1)==1&&paper_tabletop::CameraLock(2)==2);
 static_assert(!paper_tabletop::Enabled(2,true)&&!paper_tabletop::Enabled(paper_tabletop::Mode,false));
 static_assert(paper_tabletop::Enabled(paper_tabletop::Mode,true));
 // Three palace speakers plus opening, page gaps, and a reused printer.
 using namespace paper_dialogue;
 std::vector<std::uint8_t> memory(4*1024*1024);
 Memory ram{memory.data(),static_cast<std::uint32_t>(memory.size())};
 auto word=[&](std::uint32_t at,std::uint32_t v){std::memcpy(memory.data()+at-0x80000000U,&v,4);};
 auto byte=[&](std::uint32_t at,std::uint8_t v){memory[(at-0x80000000U)^3]=v;};
 auto decimal=[&](std::uint32_t at,float v){std::uint32_t raw;std::memcpy(&raw,&v,4);word(at,raw);};
 assert(!StartupLogos(UsRom,ram));
 byte(CurrentGameMode+1,1);
 assert(StartupLogos(UsRom,ram)&&!StartupLogos(0,ram));
 byte(CurrentGameMode+1,2);
 assert(StartScreen(UsRom,ram)&&!StartScreen(0,ram)&&!StartupLogos(UsRom,ram));
 byte(CurrentGameMode+1,14);
 assert(StartScreen(UsRom,ram));
 byte(CurrentGameMode+1,16);
 assert(!StartupLogos(UsRom,ram)&&!StartScreen(UsRom,ram));
 constexpr std::uint32_t printer=0x80150000U,event=0x80250000U,npc=0x80251000U;
 word(CurrentPrintContext,printer);
 word(printer+0x504,SpeechClosed);
 byte(printer+0x4f8,2);
 word(printer+8,11);
 word(WorldScripts,event);
 byte(event,1);byte(event+5,1);
 byte(event+2,67);word(event+0x80,0x802d02b0U);
 word(event+0x144,17);
 word(event+0xb4,npc);
 word(npc,1);
 byte(npc+0xa9,40);
 Speaker speaker;
 Position speechAnchor{};
 for(const Position root:{Position{182,0,320},Position{100,0,150},Position{19.94f,0,320.77f}}){
  for(unsigned i=0;i<3;++i)decimal(npc+0x38+i*4,root[i]);
  assert(speaker.Read(ram,speechAnchor));
  assert((speechAnchor==Position{root[0],40,root[2]}));
 }
 byte(printer+0x4f8,6);byte(event+2,8); // blocked on Wait, with the previous call still in the event
 assert(speaker.Read(ram,speechAnchor)&&speechAnchor[0]==19.94f);
 byte(printer+0x4f8,3);word(WorldScripts,0); // script exits while the window is fading out
 assert(speaker.Read(ram,speechAnchor)&&speechAnchor[0]==19.94f);
 word(WorldScripts,event);
 byte(printer+0x4f8,2);word(printer+8,12);
 assert(!speaker.Read(ram,speechAnchor)); // new opening cannot reuse the last actor
 byte(event+2,67);word(event+0x80,0x802d02b0U);
 word(event+0xb4,0x80800000U);
 assert(!speaker.Read(ram,speechAnchor)); // invalid guest pointer
 word(event+0xb4,npc);
 word(SpeechClosed,1);
 assert(!speaker.Read(ram,speechAnchor));
 word(SpeechClosed,0);
 byte(printer+0x4f8,0);
 assert(!speaker.Read(ram,speechAnchor));

 // Bowser's battle speech uses the battle actor's rendered head.
 constexpr std::uint32_t actor=0x80252200U;
 byte(CurrentGameMode+1,8);
 word(BattlePrintContext,printer);
 word(BattleSpeakingActor,actor);
 word(printer+0x504,BattleSpeechClosed);
 byte(printer+0x4f8,2);
 decimal(actor+0x144,80);decimal(actor+0x148,10);decimal(actor+0x14c,-30);
 byte(actor+0x151,3);byte(actor+0x153,5);byte(actor+0x155,9);
 byte(actor+0x191,60);
 assert((speaker.Read(ram,speechAnchor)&&speechAnchor==Position{83,75,-21}));
 word(actor,0x8000);
 byte(printer+0x4f8,3);
 assert((speaker.Read(ram,speechAnchor)&&speechAnchor==Position{83,45,-21}));
 word(BattleSpeechClosed,1);
 assert(!speaker.Read(ram,speechAnchor));
 word(BattleSpeechClosed,0);
 byte(CurrentGameMode+1,4);
 assert(!speaker.Read(ram,speechAnchor)); // stale battle context outside the battle

 // Captures 21227 onward show the original translucent outline and glyphs
 // on their own. They should take the same placement path as the opaque page.
 Frame transition;
 for(std::uint64_t serial:{20,24}){
  transition.Scope(serial,4040704);
  assert(transition.Hud(FadeBodyMode,FadeBodyMux));
  transition.Geometry(FadeBodyMode,-.4f,.2f);transition.Geometry(FadeBodyMode,.6f,.6f);
  assert(!transition.Hud(FadeTextMode,FadeTextMux));
  Tail fade{};
  assert(transition.Anchor(serial,2,fade,.2f)&&std::abs(fade[0]-.2f)<.001f);
  assert(std::abs(fade[1]-.104f)<.001f);
 }
 transition.Scope(25,4040704);
 transition.Hud(FadeBodyMode,0);
 Tail foreignFade{};
 assert(!transition.Anchor(25,1,foreignFade));
 Frame bubble;
 bubble.Scope(21,4040704);
 bubble.Hud(BodyMode);
 bubble.Geometry(BodyMode,-.5f,.2f);bubble.Geometry(BodyMode,.5f,.6f);
 Tail opening{};
 assert(bubble.Anchor(21,1,opening));
 assert(std::abs(opening[0])<.001f&&std::abs(opening[1]-.104f)<.001f);
 bubble.Hud(TailMode);bubble.Geometry(TailMode,.35f,.18f);
 bubble.Hud(0xbcff0f0a7008ULL);
 Tail tail{};
 assert(bubble.Anchor(21,3,tail)&&(tail==Tail{.35f,.18f}));
 assert(!bubble.Anchor(22,3,tail)&&!bubble.Anchor(21,4,tail));
 bubble.Hud(0x1234);
 assert(!bubble.Anchor(21,4,tail));
 // The test profile rotates the world independently from the old HUD.
 // Verify position in both eyes at the recorded miniature scale and full size.
 const XrVector3f gameSpeaker{24,32,-160};
 for(float scale:{.01f,.09f,1.f,2.f}){
  const auto placed=projection::PlaceWorld(anchor,{scale,.66f,-.09f,-.57f,96,-3,7});
  // Changing HUD width or distance must not change the tail coordinates.
  for(float ratio:{.25f,.4f/.52f,1.f,4.f}){
   XrPosef bubblePose{};
   XrExtent2Df bubbleSize{};
   const XrVector3f head{0,0,0};
   assert(dialogue_hud::Place(placed,scale/100,{gameSpeaker.x,gameSpeaker.y,gameSpeaker.z},
      tail,ratio,head,bubblePose,bubbleSize));
   assert(std::abs(bubbleSize.width-std::hypot(gameSpeaker.x,gameSpeaker.y,gameSpeaker.z)*scale/100*ratio)<.0001f);
   const auto roomFromBubble=projection::PoseMatrix(bubblePose);
   assert(roomFromBubble[8]*(head.x-bubblePose.position.x)+
          roomFromBubble[9]*(head.y-bubblePose.position.y)+
          roomFromBubble[10]*(head.z-bubblePose.position.z)>0); // OpenXR quad front face
   const auto placedFromBubble=projection::Multiply(projection::InversePose(placed),
       projection::PoseMatrix(bubblePose));
   const float x=tail[0]*bubbleSize.width*.5f,y=tail[1]*bubbleSize.height*.5f;
   const std::array<float,3> placedTail{
     placedFromBubble[0]*x+placedFromBubble[4]*y+placedFromBubble[12],
     placedFromBubble[1]*x+placedFromBubble[5]*y+placedFromBubble[13],
     placedFromBubble[2]*x+placedFromBubble[6]*y+placedFromBubble[14]};
   assert(std::abs(roomFromBubble[1])<.0001f); // text baseline horizontal in the room
   const float clearance=12.f*scale/100;
   assert(std::abs(placedTail[0]-gameSpeaker.x*scale/100-placedFromBubble[4]*clearance)<.0001f);
   assert(std::abs(placedTail[1]-gameSpeaker.y*scale/100-placedFromBubble[5]*clearance)<.0001f);
   assert(std::abs(placedTail[2]-gameSpeaker.z*scale/100-placedFromBubble[6]*clearance)<.0001f);
   assert(roomFromBubble[5]*clearance>0); // tail remains above the head
  }
 }
 XrPosef invalidPose{};
 XrExtent2Df invalidSize{};
 assert(dialogue_hud::Place(anchor,.01f,{1,0,100},tail,.8f,{0,0,3},invalidPose,invalidSize));
 assert(!dialogue_hud::Place(anchor,.01f,{1,0,-1},{NAN,0},.8f,{0,0,0},invalidPose,invalidSize));

 camera_lock::Tracker reacquired;
 reacquired.Policy(2);
 for(unsigned i=0;i<10;++i)reacquired.Observe(worldPose.data());
 reacquired.EndFrame();
 camera::Matrix speechView{};
 assert(reacquired.FixedPositionView(speechView)&&speechView==worldPose);
 reacquired.Observe(movedPose.data());
 reacquired.Observe(uiPose.data()); // Ambiguous frame: the current draw still used the lock.
 reacquired.EndFrame();
 assert(reacquired.FixedPositionView(speechView)&&speechView==worldPose);
 for(unsigned i=0;i<10;++i)reacquired.Observe(movedPose.data()); // Trust must recover.
 reacquired.EndFrame();
 assert(reacquired.FixedPositionView(speechView)&&speechView==movedPose);
 reacquired.EndFrame(); // HUD-only presentation retains the last 3D basis.
 assert(reacquired.FixedPositionView(speechView)&&speechView==movedPose);
 reacquired.SetBattleScene(true);
 assert(!reacquired.Active()&&!reacquired.FixedPositionView(speechView));
 for(unsigned i=0;i<10;++i)reacquired.Observe(movedPose.data());
 reacquired.EndFrame();
 reacquired.Observe(uiPose.data());
 assert(reacquired.Active()&&reacquired.Correction()!=camera_lock::Identity());
 reacquired.EndFrame();
 assert(reacquired.FixedPositionView(speechView)&&speechView==movedPose);
 reacquired.SetBattleScene(false);
 reacquired.Observe(movedPose.data());
 assert(reacquired.Active()); // restore exploration on its first frame
 reacquired.EndFrame();
 assert(reacquired.FixedPositionView(speechView)&&speechView==worldPose);
 reacquired.SetBattleScene(true);
 assert(!reacquired.Active()&&!reacquired.FixedPositionView(speechView)); // a new fight learns its own angle
 reacquired.Policy(0);
 assert(!reacquired.FixedPositionView(speechView));
 std::cout<<"Paper dialogue PASS: game-owned speaker, animated tail, page retention, reset and malformed memory guards.\n";
 std::cout<<"Scene camera lock PASS: dominant root learns once;120 moving/turning camera poses cancel fully; animated object transforms retained; rotation-only/Off/ambiguous/nonrigid/NaN controls; world1% and3200% project successfully.\n";
}
