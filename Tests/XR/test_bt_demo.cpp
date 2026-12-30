#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrBanjoFps.h"
#include <cassert>
#include <cstdio>
#include <vector>

namespace {
constexpr size_t bytes=0x400000;
constexpr unsigned code=0x2e010, mark=0xa78a0, call=0xa78f0;
struct Clip { uint32_t room,fade; };
constexpr Clip clips[]={
    {0x2014f,0x01160307},{0x20116,0x013a0308},{0x2013a,0x018b0101},
    {0x200eb,0x01280308},{0x20128,0x00b90307},{0x200b9,0x018b0101},
    {0x2011a,0x01080308},{0x20108,0x00e60308},{0x200e6,0x018b0101},
    {0x200f4,0x01140306},{0x20114,0x01a70308},{0x201a7,0x018b0101}
};
struct Word { unsigned at; uint32_t original; };
constexpr Word signature[]={
    {0x15204,0x0c005461},{0x15208,0},{0x15220,0x0058c823},
    {0x15244,0x0c005461},{0x15248,0},{0x15260,0x004a5823},
    {0x2dffc,0x03e00008},{0x2e000,0x27bd0048},{0x2e070,0x3c0e8004},
    {0xa7840,0x27bdffe0},{0xa7894,0x87187634},{0xa7898,0x3c198012},
    {0xa789c,0x17000014},{mark,0},{0xa78a8,0x0c005504},{0xa78ac,0xafb90018},
    {0x15418,0x0c00546f},{0x1a270,0x27bdffe8},{0x15878,0x3c038008},
    {0xa78e4,0x8fa4001c},{0xa78e8,0x0c00689c},{0xa78ec,0x8fa50018},
    {call,0x0c00561e},{call+4,0},{call+8,0x0c03918a}
};

void invalidate(void* cpu,uint32_t address,size_t size){
    assert(address>=0x80000000 && address<0x80400000 && !(address&3) && !(size&3));
    unsigned& changed=*static_cast<unsigned*>(cpu);
    auto covers=[&](unsigned offset,size_t length){
        const unsigned start=address-0x80000000;
        return start<=offset && start+size>=offset+length;
    };
    if(covers(code,sizeof(bt_demo_code))) changed|=1;
    if(covers(mark,4)) changed|=2;
    if(covers(call,4)) changed|=4;
    if(covers(call+4,4)) changed|=8;
}

void checkTargets(const uint32_t* ram){
    const auto branch=[](unsigned pc,uint32_t op){
        return int(pc)+4+4*int(int16_t(op));
    };
    const auto jump=[](unsigned op){return 4*(op&0x03ffffff);};
    // A signed halfword skip flag cannot alias the second-pass marker.
    // sp+0x10 is before the saved RA and the two list endpoints.
    assert(ram[0x15204/4]==0x24020001 && ram[0x15244/4]==0x24020001);
    assert(branch(mark-4,ram[mark/4-1])==call && ram[mark/4]==0xafb80010);
    assert(ram[call/4]>>26==3 && jump(ram[call/4])==code && ram[call/4+1]==0x8fa80010);
    const uint32_t* h=ram+code/4;
    assert(h[0]==0x3c098008 && h[1]==0x952a8f64); // lhu elapsed at 0x80078f64
    assert(h[2]>>16==0x1500 && branch(code+8,h[2])==code+40 && h[3]==0x3c0b4000);
    assert(h[4]==0x254cffff && h[5]>>16==0x1580 && branch(code+20,h[5])==code+52);
    assert(h[6]==0xafab0010); // store marker in delay slot
    // Both blocking calls must return to native instructions, even if
    // the hook disappears while waiting inside a saved state.
    assert(h[7]==0x3c1f800a && h[8]>>26==2 && jump(h[8])==0x15410 && h[9]==0x37ff78e4);
    assert(ram[0xa78e4/4]==0x8fa4001c && ram[0xa78e8/4]==0x0c00689c && ram[0xa78ec/4]==0x8fa50018);
    // Skip flags bypass the elapsed write. A second pass adds one VI.
    assert(h[10]>>16==0x150b && branch(code+40,h[10])==code+52);
    assert(h[11]==0x254a0001 && h[12]==0xa52a8f64);
    assert(h[13]>>26==2 && jump(h[13])==0x15878 && !h[14]);
}
}

int main(){
    std::vector<uint32_t> ram(bytes/4);
    for(auto w:signature) ram[w.at/4]=w.original;
    auto& phase=ram[0x127630/4];
    auto& room=ram[0x132dc0/4];
    auto& request=ram[0x127640/4];
    phase=5;
    unsigned changed=0;
    int owned=0;
    auto tick=[&](int enable=1){
        changed=0;
        return bt_demo_tick(ram.data(),bytes,enable,&owned,invalidate,&changed);
    };
    for(auto clip:clips){
        room=clip.room;
        for(auto fade:{0U,clip.fade,clip.fade&0xffff00ffU}){
            request=fade;
            const auto before=ram;
            assert(bt_recording(ram.data(),bytes));
            assert(!tick() && !owned && !changed && ram==before);
        }
    }
    // Exercise the remaining hook only on supported dialogue.
    phase=3;
    room=0x200af;
    request=0;
    ram[0x128a10/4]=0x15be;
    const auto original=ram;
    assert(!bt_paired_speech(nullptr,bytes) && !bt_paired_speech(ram.data(),bytes-1));
    assert(!bt_demo_tick(ram.data(),bytes,1,nullptr,invalidate,&changed));
    assert(!bt_demo_tick(ram.data(),bytes,1,&owned,nullptr,nullptr));
    assert(!bt_demo_tick(ram.data(),bytes-1,1,&owned,invalidate,&changed));
    assert(!owned && ram==original);
    auto reject=[&](unsigned offset,uint32_t bad){
        ram[offset/4]=bad;
        assert(!tick() && !owned && !changed && ram[offset/4]==bad);
        ram[offset/4]=original[offset/4];
    };
    reject(0x127630,5);
    reject(0x127630,0x10005);
    reject(0x132dc0,0x1014f);
    reject(0x132dc0,0x2014e);
    for(auto w:signature) reject(w.at,w.original^1);
    for(unsigned i=0;i<sizeof(bt_demo_code);i+=4) reject(code+i,0xdeadbeef);
    assert(ram==original && tick() && changed==15);
    checkTargets(ram.data());
    assert(tick() && !changed);

    // A save copy can be unaligned. The live hook must stay installed.
    const auto active=ram;
    std::vector<char> save(bytes+2,42);
    memcpy(save.data()+1,ram.data(),bytes);
    bt_demo_restore(owned,save.data()+1,bytes,nullptr,nullptr);
    assert(!memcmp(save.data()+1,original.data(),bytes) && save.front()==42 && save.back()==42);
    assert(ram==active && !tick(0) && !owned && changed==15 && ram==original);
    assert(tick());
    phase=5;
    assert(!tick() && !owned && changed==15);
    phase=3;
    assert(ram==original);

    constexpr unsigned last=code+sizeof(bt_demo_code)-4;
    for(unsigned at:{mark,call,call+4,code,last}){
        assert(tick());
        ram[at/4]=0xdeadbeef;
        assert(!tick() && !owned && ram[at/4]==0xdeadbeef);
        ram[at/4]=original[at/4];
        assert(ram==original);
    }
    ram=active;
    assert(!tick() && !owned && !changed); // Never claim an identical foreign hook.
    bt_demo_restore(0,ram.data(),bytes,invalidate,&changed);
    assert(ram==active && !changed);
    // A recording with the ordinary Banjo form must never take the
    // gameplay shortcut, even when no HLE display list was seen.
    ram=original;
    const uint32_t scheduler[]={0x3c018008,0x03e00008,0xac24913c,0x3c028008,0x03e00008,0x8c42913c};
    memcpy(ram.data()+0x15178/4,scheduler,sizeof(scheduler));
    ram[0x135490/4]=0x80160000;
    ram[0x1600a0/4]=0x80170000;
    ram[0x170028/4]=0x00010000;
    auto& msg=ram[0x128a10/4];
    auto& wait=ram[0x7913c/4];
    msg=65535;
    wait=2;
    rmgxr_banjo_rate state{};
    state.game=BANJO_RATE_TOOIE;
    state.bt_scenes=1;
    auto rate=[&](int mode,int limited=0){
        banjo_rate_tick(&state,ram.data(),bytes,mode,limited,invalidate,&changed);
    };
    for(int target:{60,-1}){
        for(auto clip:clips){
            room=clip.room;
            phase=3;
            request=0;
            rate(target);
            assert(wait==1 && state.owns_wait==2);
            phase=5;
            state.demo_ready=1; // Even a stale graphics callback cannot enable a replay hook.
            rate(target);
            assert(!state.demo && !state.owns_wait && wait==2);
            for(auto fade:{0U,clip.fade,clip.fade&0xffff00ffU}){
                request=fade;
                const auto before=ram;
                rate(target);
                assert(!state.demo && !state.owns_wait && ram==before);
            }
        }
    }
    phase=3;
    request=0;
    room=0x200af;
    msg=0x15be;
    // Live scene changes must remove the dialogue hook at the next VI
    // without disabling fixed or adaptive 60 during ordinary gameplay.
    for(int target:{60,-1}){
        state.demo_ready=1;
        rate(target);
        // Only Adaptive may replay a list. Fixed 60 refuses an
        // unresolved widget library, even with valid geometry.
        assert(bool(state.demo)==(target==-1) && wait==2 && !state.text.module);
        state.bt_scenes=0;
        rate(target);
        assert(!state.demo && wait==2 && ram[call/4]==0x0c00561e && ram[0x15204/4]==bt_wait_get);
        rate(target);
        assert(!state.demo && !state.owns_wait && wait==2);
        msg=65535;
        rate(target);
        assert(!state.demo && state.owns_wait==2 && wait==1);
        msg=0x15be;
        rate(target);
        assert(!state.demo && !state.owns_wait && wait==2);
        state.bt_scenes=1;
    }
    state.demo_ready=0;
    rate(60);
    assert(!state.demo && wait==2);
    state.demo_ready=1;
    rate(-1);
    assert(state.demo && wait==2 && !state.owns_wait);
    rate(-1,1);
    assert(!state.demo && wait==2);
    rate(60);
    ram[0x15178/4]^=1;
    rate(60);
    assert(!state.demo && wait==2 && ram[call/4]==0x0c00561e);
    ram[0x15178/4]^=1;
    for(unsigned id:{0x15be,0x15c6,0x15c7,0x15c8,0x15c9,0x1638,0xcdd,0xcdf,0x1622,0x1624}){
        room=(id==0x1622 || id==0x1624) ? 0x20141 : 0x200af;
        msg=id;
        wait=2;
        rate(-1);
        assert(state.demo && wait==2 && ram[0x15204/4]==bt_wait_one);
        wait=1; // the game changes its mind in the middle of 0x1624
        rate(-1);
        assert(!state.demo && wait==1 && ram[0x15204/4]==bt_wait_get);
        wait=2;
        request=1;
        rate(-1);
        assert(!state.demo && wait==2);
        request=0;
        room=0x20015;
        rate(-1);
        assert(!state.demo && wait==2);
    }
    msg=65535;
    rate(60);
    assert(!state.demo && state.owns_wait==2 && wait==1);
    room=0x20141;
    msg=0x1622;
    rate(60);
    assert(!state.demo && !state.text.module && !state.owns_wait && wait==2);
    rate(0);
    assert(!state.demo && wait==2);
    std::puts("BT paired draw scheduling, live transitions and rollback PASS");
}
