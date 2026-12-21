#include "RMGXRHunterProfile.h"
#include "RMGXRInspectorRoutes.h"
#include "RMGXRHunterDraft.h"
#include "Graphics/OpenGLContext/RMGXRPaperTabletopHide.h"
#include <deque>
#include <cassert>
#include <iostream>
using namespace rmgxr::hunter_profile;

static void testPaperTabletopHide(){
    std::istringstream csv(
        "# rmgxr-hunter-profile enabled=0\n"
        "schema,scope,key,mode,distance,scale,offset_x,offset_y,opacity,enabled,label\n"
        "1.06B,0,00b11654ed68cf48,6,1.5,1,0,0,1,1,\"hud group\"\n");
    Profile saved;
    std::string error;
    assert(Read(csv,saved,error) && saved.rules.size()==1);
    const auto& panel=saved.rules.front();
    assert(panel.scope==RMGXR_HUNTER_SCOPE_PIPELINE && !ActiveSkip(panel,saved.enabled,false));
    constexpr auto rom=rmgxr::paper_dialogue::UsRom;
    rmgxr::paper_tabletop::CameraPolicy policy;
    assert(!policy.Hide(panel.key));
    assert(policy.Select(3,rom) && policy.Hide(panel.key));
    assert(!policy.Select(3,rom) && policy.Hide(panel.key));
    assert(policy.Select(5,rom) && policy.hybrid && policy.Hide(panel.key));
    // Reuse the actual game pipeline. Every margin has to reach the shared
    // color buffer even when the headset's tabletop omits it.
    for (unsigned edge=0; edge<4; ++edge) {
        assert(rmgxr::manual_draw::Route(false,policy.Hide(panel.key)) == RMGXR_HUNTER_DRAW_DEFAULT);
        rmgxr::inspector::RouteScope border;
        assert(rmgxr::manual_draw::current.sourceOnly);
        { rmgxr::inspector::RouteScope nested; assert(!rmgxr::manual_draw::current.sourceOnly); }
        assert(rmgxr::manual_draw::current.sourceOnly);
    }
    assert(!rmgxr::manual_draw::current.sourceOnly);
    assert(rmgxr::manual_draw::Route(true,policy.Hide(panel.key)) == RMGXR_HUNTER_DRAW_SKIP);
    { rmgxr::inspector::RouteScope skip; assert(!rmgxr::manual_draw::current.sourceOnly); }
    assert(rmgxr::manual_draw::Route(false,policy.Hide(panel.key,true)) == RMGXR_HUNTER_DRAW_DEFAULT);
    { rmgxr::inspector::RouteScope manual; assert(!rmgxr::manual_draw::current.sourceOnly); }
    assert(!policy.Select(5,rom) && !policy.Hide(panel.key,true));
    assert(policy.Select(5,rom+1) && !policy.hybrid && !policy.Hide(panel.key));
    assert(policy.Select(5,rom) && policy.hybrid);
    assert(policy.Select(3,rom) && !policy.hybrid && policy.Hide(panel.key));
    assert(!policy.Hide(panel.key+1) && !policy.Hide(panel.key,true));
    for(unsigned mode : {0u,1u,2u,4u}){
        assert(policy.Select(mode,rom) && !policy.Hide(panel.key));
        assert(policy.Select(3,rom) && policy.Hide(panel.key));
    }
    assert(policy.Select(3,rom+1) && !policy.Hide(panel.key));
    assert(!saved.enabled && ActiveSkip(panel,true,false));
}

int main(){
 testPaperTabletopHide();
 Profile p;p.enabled=true;Rule rule;rule.scope=1;rule.key=0x123456789abcdef0ULL;rule.mode=6;rule.label="Sky, with \"notes\" / "+std::string(u8"سما");p.rules.push_back(rule);
 std::ostringstream out;assert(Write(out,p));std::istringstream in(out.str());Profile loaded;std::string error;assert(Read(in,loaded,error));assert(loaded.enabled&&loaded.rules.size()==1&&loaded.rules[0].label==rule.label&&loaded.rules[0].key==rule.key);
 assert(ActiveSkip(loaded.rules[0],true,false));assert(ActiveSkip(loaded.rules[0],false,true));assert(!ActiveSkip(loaded.rules[0],false,false));loaded.rules[0].enabled=false;assert(!ActiveSkip(loaded.rules[0],true,true));
 assert(out.str().find("blink")==std::string::npos&&out.str().find("isolate")==std::string::npos);
 const std::string header="schema,scope,key,mode,distance,scale,offset_x,offset_y,opacity\n";
 const std::string legacy=header+"0.7A.7,0,0000000000000001,6,1.5,1,0,0,1\n";
 std::istringstream old(legacy);assert(Read(old,loaded,error)&&!loaded.enabled&&loaded.rules[0].enabled);
 std::istringstream ancient(header+"0.7A.4,1,0000000000000001,1,1.5,1,0,0,1\n");assert(Read(ancient,loaded,error)&&!loaded.rules[0].enabled);
 const std::string bads[]={header+"0.7A.7,0,0,6,1.5,1,0,0,1\n",header+"0.7A.7,9,1,6,1.5,1,0,0,1\n",header+"0.7A.7,0,1,6,nan,1,0,0,1\n",header+"0.7A.7,0,1,6,1.5,1,0,0,5\n",header+"0.7A.7,0,1,6,1.5,1,0,0,1junk\n",legacy+"0.7A.7,0,1,6,1.5,1,0,0,1\n","# rmgxr-hunter-profile enabled=9\n"+legacy,header+"1.06A,0,1,6,1.5,1,0,0,1,1,\"unterminated\n","garbage\n",std::string(5000,'x')};
 for(const auto&bad:bads){loaded=p;std::istringstream source(bad);assert(!Read(source,loaded,error));assert(loaded.enabled&&loaded.rules[0].label==rule.label);}
 loaded=p;loaded.rules.push_back(rule);std::ostringstream duplicate;assert(!Write(duplicate,loaded)&&duplicate.str().empty());
 loaded=p;loaded.rules[0].label="line\nbreak";std::ostringstream newline;assert(!Write(newline,loaded));
 loaded=p;loaded.rules[0].label=std::string(257,'a');std::ostringstream longName;assert(!Write(longName,loaded));
 Rule shader=rule,material=rule,element=rule;element.mode=0;
 auto find=[&](unsigned scope,std::uint64_t)->const Rule*{return scope==0?&shader:scope==1?&material:&element;};unsigned matched=99;
 auto resolved=Resolve(3,1,2,find,&matched);assert(resolved==&element&&matched==2&&!ActiveSkip(*resolved,true,false));
 element.enabled=false;resolved=Resolve(3,1,2,find,&matched);assert(resolved==&material&&matched==1&&ActiveSkip(*resolved,true,false));
 material.enabled=false;resolved=Resolve(3,1,2,find,&matched);assert(resolved==&shader&&matched==0);shader.enabled=false;assert(!Resolve(3,1,2,find));
 const auto neutral=rmgxr::manual_draw::WorldTransform({9,1.5f,1},100);assert(neutral[0]==1&&neutral[5]==1&&neutral[10]==1&&neutral[14]==0&&neutral[15]==1);const auto enlarged=rmgxr::manual_draw::WorldTransform({9,3.5f,2},100);assert(enlarged[0]==2&&enlarged[10]==2&&enlarged[14]==-200);
 // Scoped manual rules never leak into nested/unrelated draws.
 Rule manual=rule;manual.mode=8;manual.scale=2;manual.distance=4;manual.offsetX=.25f;manual.offsetY=-.5f;rmgxr::manual_draw::Arm(manual);
 {rmgxr::inspector::RouteScope outer;assert(rmgxr::manual_draw::current.active&&rmgxr::manual_draw::current.rule.scale==2);
  const auto& placement=rmgxr::manual_draw::current.rule;
  const auto moved=rmgxr::manual_draw::WorldTransform(placement,100);
  assert(moved[12]==25&&moved[13]==-50&&moved[14]==-250);
  // An anchored 4:3 plane with a rotated basis. Offsets move along its axes
  // in metres and do not change when the rule's Size changes.
  std::array<float,16> base{};
  base[1]=2;base[4]=-1.5f;base[10]=1;base[14]=-2.5f;base[15]=1;
  const auto plane=rmgxr::manual_draw::RoomPlane(base,placement,4,2.5f);
  assert(plane[12]==.5f&&plane[13]==.25f&&plane[14]==-4.f&&plane[15]==1);
  {rmgxr::inspector::RouteScope nested;assert(!rmgxr::manual_draw::current.active);}assert(rmgxr::manual_draw::current.active);}
 assert(!rmgxr::manual_draw::current.active);p.rules[0]=manual;std::ostringstream tuned;assert(Write(tuned,p));std::istringstream tunedIn(tuned.str());assert(Read(tunedIn,loaded,error)&&loaded.rules[0].mode==8&&loaded.rules[0].distance==4&&loaded.rules[0].scale==2);
 assert(loaded.rules[0].offsetX==.25f&&loaded.rules[0].offsetY==-.5f);
 // Real renderer queue helpers: latest complete draft, not partial field writes.
 struct Command {unsigned command=0;std::string expectedGame,profileText;};std::deque<Command>queue;queue.push_back({0,"","preview-on"});
 for(unsigned i=0;i<100;++i)QueueLatest(queue,Command{DraftCommand,"GAME_A",std::to_string(i)});
 assert(queue.size()==2&&queue.front().command==0&&queue.back().profileText=="99");QueueLatest(queue,Command{DraftCommand,"GAME_B","other"});assert(queue.size()==3);
 QueueLatest(queue,Command{DraftCommand,"GAME_A",tuned.str()});assert(queue.size()==3&&queue.back().expectedGame=="GAME_A"&&queue[1].expectedGame=="GAME_B");
 Profile guarded=p;const auto unchanged=guarded.rules[0].label;assert(!ParseDraft("GAME_A","GAME_B",tuned.str(),guarded,error)&&guarded.rules[0].label==unchanged);assert(!ParseDraft("GAME_A","GAME_A","bad",guarded,error)&&guarded.rules[0].label==unchanged);assert(ParseDraft("GAME_A","GAME_A",tuned.str(),guarded,error)&&guarded.rules[0].scale==2&&guarded.rules[0].distance==4);
 // Separate profile documents never inherit the previous game's switch/rules.
 Profile gameA=p,gameB;std::istringstream blank(header);assert(Read(blank,gameB,error));assert(gameA.enabled&&gameA.rules.size()==1&&!gameB.enabled&&gameB.rules.empty());
 std::cout<<"Hunter profiles PASS: UTF-8/quoted labels and explicit enable round-trip, legacy inert by default, old mirror disarmed, per-rule disable, preview-independent saved Skip, no persisted flash/isolate, transactional malformed/duplicate/nonfinite/bounds rejection and game isolation\n";
}
