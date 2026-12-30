#include "../../Source/RMG-Core/VRFixes.hpp"
#include "RMGXRBanjoLevelMap.h"
#include "RMGXRBanjoWaterMap.h"
#include <cassert>
#include <iostream>
static void set(const char*n,const char*v){_putenv_s(n,v);}
int main(){
 // Spiral Mountain: the camera culls the small grass surface. A visible
 // detailed alternative, another selector or an inactive fix must win.
 {
   constexpr unsigned box=0x2620,selector=box+24,detail=0x3058;
   std::array<unsigned char,0x30a0> bytes{};
   auto w=[&](unsigned a,unsigned v){std::memcpy(bytes.data()+a,&v,4);};
   w(box,13);w(box+4,detail-box);w(box+20,24u<<16);
   auto branch=[&](unsigned pc,unsigned key,unsigned leaf){
     w(pc,12);w(pc+8,0x10000u|key);w(pc+12,16);
     w(pc+16,3);w(pc+24,leaf<<16);
   };
   branch(selector,2,4845);branch(detail,1,6622);
   using Calls=std::vector<unsigned>;
   auto check=[&](bool extend,unsigned submitted,const Calls& expected,bool collect=false){
     rmgxr::banjo_map::Plan p;
     p.ram=bytes.data();p.bytes=bytes.size();p.includeExterior=extend;
     if(submitted)p.witness.set(submitted);
     Calls out;
     assert(p.Walk(box,0,out,collect)&&out==expected);
   };
   check(true,0,{4845*8});
   check(true,0,{},true);
   check(true,4845,{4845*8});
   check(true,6622,{6622*8});
   check(false,0,{});
   check(false,4845,{4845*8});
   branch(selector,3,4845);check(true,0,{});
   branch(selector,2,4846);check(true,0,{});
 }
 // Spiral Mountain fence. The camera crosses the Y=62.5 transparency
 // sort plane between two bounded leaves. Neither side is a hide gate.
 {
   std::array<unsigned char,200> bytes{};
   auto w=[&](unsigned a,unsigned v){std::memcpy(bytes.data()+a,&v,4);};
   auto h=[&](unsigned a,short v){std::memcpy(bytes.data()+(a^2),&v,2);};
   w(0,1);w(12,0x427a0000);w(24,0x427e0000);h(34,40);w(36,80);
   w(40,13);h(60,24);w(64,3);
   w(80,13);h(100,24);w(104,3);h(112,25);
   constexpr unsigned a=256,b=a+25*8;
   using Calls=std::vector<unsigned>;
   auto check=[&](double y,const Calls& submitted,const Calls& expected,bool valid=true){
     rmgxr::banjo_water::WaterPlan water;
     water.ram=bytes.data();water.bytes=bytes.size();water.base=a;
     water.camera[1]=y;water.original=submitted;
     for(unsigned call:submitted)water.witness.set((call-a)/8);
     Calls out;
     assert(water.WalkWater(0,0,out)==valid);
     if(valid)assert(out==expected);
   };
   for(double y:{60.1395264,61.2391663,62.5,62.5152893,63.94,65.0}){
     const Calls ordered=y<62.5?Calls{b,a}:Calls{a,b};
     check(y,{},ordered);
     check(y,{a},ordered);
     check(y,{b},ordered);
   }
   check(62.51,{b,a},{b,a});
   check(62.49,{a,b},{a,b});
   h(32,1);check(62.5,{},{},false);h(32,0); // Side selection remains unsupported.
   w(108,16);w(120,3);h(128,26);
   check(62.51,{b},{b}); // A multi-leaf branch retains the conservative fallback.
 }
 // One distance-gated leaf, then an unrelated piece of ground. The demo
 // reaches 3001.3 units at the 3000-unit boundary for a single frame.
 for(bool submitted:{false,true}) {
   std::array<unsigned char,256> bytes{};
   auto w=[&](unsigned a,unsigned v){std::memcpy(bytes.data()+a,&v,4);};
   auto h=[&](unsigned a,short v){std::memcpy(bytes.data()+(a^2),&v,2);};
   w(0,8);w(4,48);w(8,0x453b8000);w(28,32);w(32,3);w(48,3);h(56,1);
   rmgxr::banjo_levels::LevelPlan p;
   rmgxr::banjo_levels::Profile gate{};gate.geoBytes=64;gate.gfxCount=2;
   p.profile=&gate;p.ram=bytes.data();p.bytes=256;p.base=128;
   p.camera[0]=submitted?3001.3:2999.0;
   if(submitted){p.original={128};p.witness.set(0);}
   std::vector<unsigned> out;
   assert(p.WalkLevel(0,0,out,true));p.leaves.reset();p.visited.reset();
   out.clear();assert(p.WalkLevel(0,0,out));
   auto expected=p.original;expected.push_back(136);
   assert(out==expected);
   rmgxr::banjo_water::WaterPlan water;
   water.ram=p.ram;water.bytes=p.bytes;water.base=p.base;water.camera=p.camera;
   water.original=p.original;out.clear();
   assert(water.WalkWater(0,0,out)&&out==expected);
   gate.wrapNodes=1;p.visited.reset();p.leaves.reset();out.clear();
   assert(!p.WalkLevel(0,0,out));
   gate.wrapNodes=0;w(8,0);p.visited.reset();p.leaves.reset();out.clear();
   assert(!p.WalkLevel(0,0,out));
   for(int i=0;i<3;++i){h(66+2*i,-20);h(72+2*i,20);}
   bool inside=false,uncertain=false;
   assert(p.CameraBox(66,{20,50,0},inside,uncertain)&&!inside&&!uncertain);
   assert(p.CameraBox(66,{20,0,0},inside,uncertain)&&uncertain);
   p.original={136,128};out={160,128,136,144};
   assert(p.KeepSubmitted(out,1)&&out==std::vector<unsigned>({160,136,128}));
 }
 // An exterior-only gate can expose the hillside. An interior
 // alternative or a disabled extension must preserve the native test.
 for(bool exterior:{false,true})for(bool paired:{false,true}){
   rmgxr::banjo_levels::LevelPlan p;
   rmgxr::banjo_levels::Profile gate{};
   gate.camCount=1;gate.geoBytes=64;gate.gfxCount=2;gate.cam=64;
   std::array<unsigned char,256> bytes{};
   auto w=[&](unsigned a,unsigned v){std::memcpy(bytes.data()+a,&v,4);};
   auto h=[&](unsigned a,short v){std::memcpy(bytes.data()+(a^2),&v,2);};
   for(int i=0;i<3;++i){h(66+2*i,-20);h(72+2*i,20);}
   w(0,15);w(4,paired?32:0);w(8,0x00100101);w(16,3);
   if(paired){w(32,15);w(40,0x00100102);w(48,3);h(56,1);}
   p.profile=&gate;p.ram=bytes.data();p.bytes=256;p.base=128;
   std::vector<unsigned> out;
   assert(p.WalkLevel(0,0,out,true));p.leaves.reset();p.visited.reset();
   out.clear();p.extendExterior=exterior;
   assert(p.WalkLevel(0,0,out));
   if(paired)assert(out==std::vector<unsigned>{136});
   else if(exterior)assert(out==std::vector<unsigned>{128});
   else assert(out.empty());
 }
 using rmgxr::banjo_map::VisibilityRequested;
 using rmgxr::banjo_map::TaskEligible;
 using rmgxr::banjo_map::HasAnchors;
 assert(TaskEligible("Banjo-Kazooie",true));
 assert(!TaskEligible("Banjo-Kazooie",false) && !TaskEligible(nullptr,true));
 assert(!TaskEligible("Banjo-Kazooie 2",true) && !TaskEligible("Kirby64",true));
 struct Plan { bool valid=false,pending=false; };
 for(unsigned mask=0;mask<128;mask++){
   Plan main{bool(mask&1)},water{bool(mask&2),bool(mask&4)};
   Plan levels[2]={{bool(mask&8),bool(mask&16)},{bool(mask&32),bool(mask&64)}};
   assert(HasAnchors(main,water,levels)==(mask!=0));
 }
 const char*component="RMG_XR_BANJO_LEVELS";
 for(const char*n:{"RMG_XR_GAME_VISIBILITY_FIXES","RMG_XR_BANJO_WORLD_CULL",component})set(n,"");
 assert(!VisibilityRequested(component));
 set(component,"1");assert(VisibilityRequested(component));
 set("RMG_XR_GAME_VISIBILITY_FIXES","0");assert(!VisibilityRequested(component));
 set("RMG_XR_GAME_VISIBILITY_FIXES","1");set("RMG_XR_BANJO_WORLD_CULL","0");assert(!VisibilityRequested(component));
 // A disabled launch can be enabled during play, but never bypass
 // the common gate or an explicit diagnostic component override.
 set(component,""); set("RMG_XR_KAZOOIE_CULL","0");
 for(int mode:{1,2}){
    rmgxr::banjo_map::liveMode=mode;
    assert(VisibilityRequested(component) && rmgxr::banjo_map::ExtendedExterior());
    set(component,"0");assert(!VisibilityRequested(component));set(component,"");
    set("RMG_XR_GAME_VISIBILITY_FIXES","0");assert(!VisibilityRequested(component));
    set("RMG_XR_GAME_VISIBILITY_FIXES","1");
 }
 set("RMG_XR_BANJO_WORLD_CULL","1");set("RMG_XR_KAZOOIE_CULL","1");
 rmgxr::banjo_map::liveMode=0;
 assert(!VisibilityRequested(component)&&!rmgxr::banjo_map::ExtendedExterior());
 rmgxr::banjo_map::liveMode=-1;
 set(component,"");set("RMG_XR_BANJO_WORLD_CULL","1");assert(VisibilityRequested(component));
 set(component,"0");assert(!VisibilityRequested(component)); // component A/B override
 for(const char*invalid:{"yes","11","-1"}){set(component,invalid);assert(!VisibilityRequested(component));}
 set(component,"");set("RMG_XR_BANJO_WORLD_CULL","");set("RMG_XR_GAME_VISIBILITY_FIXES","");
 set("RMG_XR_KAZOOIE_CULL","1");
 set("RMG_XR_BANJO_WORLD_CULL","1");
 assert(rmgxr::banjo_map::ExtendedExterior());
 set("RMG_XR_BANJO_WORLD_CULL","0");
 assert(!rmgxr::banjo_map::ExtendedExterior());
 set("RMG_XR_BANJO_WORLD_CULL","1");
 set("RMG_XR_KAZOOIE_CULL","11");
 assert(!rmgxr::banjo_map::ExtendedExterior());
 set("RMG_XR_KAZOOIE_CULL","");
 set("RMG_XR_BANJO_WORLD_CULL","");
 auto read=[](SettingsID){return true;};
 {RMGVRFixes::Session game("B29599651A13F681C9923D69354BF4A3",false,read);
  for(const char*n:{"RMG_XR_BANJO_STATIC_MAP","RMG_XR_BANJO_WATER",component})assert(VisibilityRequested(n));
  assert(std::string(std::getenv("RMG_XR_CONKER_WORLD_CULL_TEST"))=="0");}
 assert(!std::getenv("RMG_XR_BANJO_WORLD_CULL"));
 for(const char*md5:{"unknown","06A43BACF31AD54EA8992D2332319E25","00E2920665F2329B95797A7EAABC2390"}){
  RMGVRFixes::Session game(md5,false,read);assert(!VisibilityRequested(component));}
 {RMGVRFixes::Session game("B29599651A13F681C9923D69354BF4A3",true,read);assert(!VisibilityRequested(component));}
 std::cout<<"Banjo profile PASS: ROM isolation, master/component priority, legacy diagnostics, malformed flags, netplay disabled and environment restored\n";
}
