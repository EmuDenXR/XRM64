#include "actor_scan.hpp"
#include <cassert>
#include <limits>

using namespace rmgxr::paper_dialogue;
using Scan = paper::ActorScan;
using Cam = Scan::Camera;
static std::uint8_t ram[0x400000]{};
static constexpr auto npc=0x80200000u;
static void word(unsigned p,unsigned value) { std::memcpy(ram+(p-0x80000000u),&value,4); }
static void byte(unsigned p,unsigned char value) { ram[(p-0x80000000u)^3]=value; }
static void number(unsigned p,float value) { std::memcpy(ram+(p-0x80000000u),&value,4); }
static void place(unsigned p,Position pos) {
    for (unsigned i=0;i<3;++i) number(p+i*4,pos[i]);
}

int main()
{
    Scan scan;
    const Memory mem{ram,sizeof ram};
    unsigned vi=0;
    const auto& a=scan.slots[0];
    auto step=[&](unsigned n=1){while (n--) scan.sample(mem,++vi);};
    auto check=[&](const char* reason){assert(a.live && !std::strcmp(a.reason,reason));};
    byte(CurrentGameMode+1,Cam::World);
    byte(Cam::GameStatus+0x8d,11);
    // Guest perspective with y range +/-100 at z=0.
    constexpr auto m=Cam::WorldCamera+0xd4;
    number(m+5*4,1); number(m+11*4,-1); number(m+15*4,100);
    word(Scan::npcList,npc);
    word(npc,0x19);
    word(npc+0x28,0x10000);
    byte(npc+0xac,255); byte(npc+0xad,255);
    place(npc+0x38,{720,220,-150}); step(); check("mail-wait");
    assert(a.sprite && a.projected && std::abs(a.ndcY-.88f)<.001f);
    for (int i=0;i<10;++i) {
        place(npc+0x38,{720.f-i-1,220,-150}); step(); check("");
    }
    place(npc+0x38,{360,260,60}); step(); check("mail-exit");
    assert(scan.spans.size()==3 && scan.spans[1].spriteSamples==10);
    byte(Cam::GameStatus+0x8f,4); step(); check(""); // playable house visit
    assert(a.samples==1);
    place(npc+0x38,{-391,510,-212}); step(5); check("");
    scan.sample(mem,vi); check(""); // same VI cannot advance the hold
    step(); check("above");
    word(npc,Scan::grounded|0x11); step(); check("");
    word(npc,0x19);
    place(npc+0x38,{980,5,75}); step(12); check(""); // outside horizontally
    place(npc+0x38,{0,-190,80}); step(6); check("below");
    number(m+15*4,0); step(); check(""); // behind camera
    number(m+15*4,100); place(PlayerStatus+0x28,{0,-1000,0}); step(); check("");
    place(PlayerStatus+0x28,{0,0,0});
    place(npc+0x38,{0,-1000,0}); step(); check("disposed");
    for (unsigned mask:{0x80000000u,0x1000000u,4u,2u}) {
        word(npc,mask|1); step(); check("disposed"); assert(!a.sprite);
    }
    word(npc,1); byte(npc+0xad,0); step(); assert(!a.sprite);
    byte(npc+0xad,255); byte(npc+0xa4,252); step();
    assert(a.sprite && a.id==-4 && a.samples==1);
    number(npc+0x38,std::numeric_limits<float>::quiet_NaN()); step(); assert(!a.live);
    for (unsigned bad:{0u,npc+1,0x803ffffcu,0xfffffffcu}) {
        word(Scan::npcList,bad); step(); assert(!a.live);
    }
    word(Scan::npcList,npc); place(npc+0x38,{0,0,0}); step(); check("");
    byte(CurrentGameMode+1,Cam::ChangeMap); step(); assert(!a.live);
    scan.reset();
    assert(scan.spans.empty());
    scan.sample({nullptr,0},1); assert(!a.live);
    std::puts("Paper actor scan PASS");
}
