#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrBanjoFps.h"
#include <cassert>
#include <cstdio>
#include <vector>

namespace {
constexpr size_t bytes=0x400000;
constexpr unsigned header=0x1408e0;
constexpr uint32_t original[]={
    0x5500000c,0x8fbf001c,0x0c093077,0xafa9002c,0x8fa40030,0x0c094fb1,0x8fa5002c,
    0x8faa0038,0x51400004,0x8fbf001c,0x0c0950d2,0,
    0x8fbf001c,0x27bd0038,0x03e00008,0
};
void invalidate(void*,uint32_t,size_t){
    assert(false && "Recorded playback must not modify executable code");
}
}

int main(){
    std::vector<uint32_t> ram(bytes/4);
    ram[0x2e4004/4]=0x8fa90034;
    memcpy(&ram[0x2e4008/4],original,sizeof(original));
    ram[0x24c1e4/4]=0x0c092ff6;
    ram[0x253ecc/4]=0x0c094f85;
    ram[0x37e8e4/4]=7;
    ram[0x3860d0/4]=0x80000004+header;
    ram[0x3860d4/4]=0x80000000+header;
    auto& cursor=ram[0x3860d8/4];
    auto& count=ram[0x3860dc/4];
    auto& map=ram[0x3835d4/4];
    const uint32_t scheduler[]={0x3c018028,0x03e00008,0xac2408dc,0x3c028028,0x03e00008,0x8c4208dc};
    memcpy(ram.data()+0x24bf94/4,scheduler,sizeof(scheduler));
    auto& wait=ram[0x2808dc/4];
    ram[0x382f50/4]=0xffffffff;
    wait=2;
    rmgxr_banjo_rate state{};
    state.game=BANJO_RATE_KAZOOIE;
    state.bk_scenes=state.test_intro=state.demo_ready=1;
    struct Clip { unsigned map,count; };
    const Clip clips[]={{0x02,918},{0x22,1170},{0x0d,767},{0x1c,903}};
    for(int target:{60,-1}){
        auto tick=[&](){banjo_rate_tick(&state,ram.data(),bytes,target,0,invalidate,nullptr);};
        for(auto clip:clips){
            map=clip.map;
            count=clip.count;
            cursor=0;
            ram[header/4]=count*6;
            ram[(header+8)/4]=2U<<24; // valid first input packet
            ram[0x37e8e4/4]=3;
            tick();
            assert(wait==1 && state.owns_wait==2);
            ram[0x37e8e4/4]=7;
            tick();
            assert(wait==2 && !state.demo && !state.owns_wait);
            for(auto step:{0U,clip.count,clip.count+59}){
                cursor=step;
                ram[0x37e8f4/4]=step ? (map==0x1c ? 1U : 6U)<<24 : 0;
                const auto before=ram;
                tick();
                assert(ram==before && !state.demo && !state.owns_wait);
            }
            ram[0x37e8f4/4]=0;
            ram[0x37e8e4/4]=3;
            tick();
            assert(wait==1 && state.owns_wait==2);
            banjo_rate_tick(&state,ram.data(),bytes,0,0,invalidate,nullptr);
            assert(wait==2 && !state.owns_wait);
        }
    }
    std::puts("BK recordings keep native waits and resume gameplay timing PASS");
}
