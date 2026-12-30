#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrBanjoFps.h"
#include <cassert>
#include <cstdio>
#include <vector>

int main(){
    const unsigned initial=banjo_scene_session(0,BANJO_RATE_TOOIE,nullptr);
    assert(initial==banjo_scene_session(0,BANJO_RATE_TOOIE,"1"));
    assert((initial&3U)==1U);
    const unsigned original=banjo_rate_request(initial,BANJO_RATE_TOOIE,0);
    assert(original && original==banjo_scene_session(0,BANJO_RATE_TOOIE,"0"));
    assert(banjo_rate_can_restore(original,BANJO_RATE_TOOIE,initial));
    assert(!banjo_rate_request(initial,BANJO_RATE_KAZOOIE,0));
    assert(!banjo_rate_can_restore(banjo_scene_session(original,BANJO_RATE_TOOIE,"0"),BANJO_RATE_TOOIE,initial));
    assert(!(banjo_scene_session(0,BANJO_RATE_KAZOOIE,nullptr)&3U));
    assert(!(banjo_scene_session(0,BANJO_RATE_OFF,"1")&3U));
    constexpr size_t bytes=0x400000;
    std::vector<uint32_t> ram(bytes/4);
    auto& room=ram[0x132dc0/4];
    auto& phase=ram[0x127630/4];
    auto& elapsed=ram[0x127638/4];
    auto& request=ram[0x127640/4];
    auto& message=ram[0x128a10/4];
    auto& wait=ram[banjo_wait_offset(BANJO_RATE_TOOIE)/4];
    const uint32_t scheduler[]={0x3c018008,0x03e00008,0xac24913c,0x3c028008,0x03e00008,0x8c42913c};
    memcpy(ram.data()+0x15178/4,scheduler,sizeof(scheduler));
    rmgxr_banjo_rate state{};
    state.game=BANJO_RATE_TOOIE;
    state.bt_scenes=initial&1U;
    auto scene=[&](){return bt_scene_wait(ram.data(),bytes);};
    auto tick=[&](int mode,int limited=0){
        banjo_rate_tick(&state,ram.data(),bytes,mode,limited,nullptr,nullptr);
    };
    assert(!bt_scene_wait(nullptr,bytes));
    assert(!bt_scene_wait(ram.data(),0x1000));
    phase=3;
    message=0xff00ffff;
    wait=3;
    room=0x2018b;
    for(uint32_t invalid:{0U,0x7f800000U,0x7ff00000U,0xbf800000U}){
        elapsed=invalid;
        assert(!scene());
    }
    elapsed=0x40000000;
    // The file select screen and title have no story text. Do not
    // mistake a dialogue from an unrelated map for the title.
    for(unsigned map:{0x18b,0x158}){
        room=0x20000|map;
        assert(scene()==3);
        tick(60);
        assert(wait==1 && state.owns_wait==3);
        state.bt_scenes=0;
        state.test_intro=1; // An old diagnostic flag cannot override Original.
        tick(60);
        tick(60);
        assert(wait==3 && !state.owns_wait);
        state.test_intro=0;
        state.bt_scenes=1;
        message=0xff000e06;
        assert(!scene());
        message=0xff00ffff;
    }
    // The story remains animated during the handoff to the next room.
    // The loading phase itself must restore the original scheduler.
    const unsigned maps[]={0xa1,0xa8,0xa2,0xa9,0xa3,0xaa,0xa4,0xab,0xa5,0xac,0xa6,0xa7,0xaf};
    for(int mode:{60,-1})for(unsigned i=0;i<12;++i){
        room=0x20000|maps[i];
        request=0;
        phase=3;
        message=0xff00ffff;
        tick(mode);
        assert(wait==1 && state.owns_wait==3);
        for(unsigned id=0xe06;id<=0xe37;++id){
            message=0xff000000|id;
            tick(mode);
            assert(wait==1 && state.owns_wait==3);
        }
        state.bt_scenes=0;
        tick(mode);
        assert(wait==3 && !state.owns_wait);
        state.bt_scenes=1;
        tick(mode);
        assert(wait==1 && state.owns_wait==3);
        message=0xff000e38;
        tick(mode);
        assert(wait==3 && !state.owns_wait);
        message=0xff00ffff;
        request=(maps[i+1]<<16)|(i==11?0x104:0x100);
        tick(mode);
        assert(wait==1 && state.owns_wait==3);
        phase=2;
        tick(mode);
        assert(wait==3 && !state.owns_wait);
    }
    phase=3;
    request=0;
    room=0x200a1;
    // Initial end-of-page pause only. A second VI must not extend it
    // again, even if both speakers have active widgets at once.
    room=0x200a1;
    message=0xff000e06;
    auto left=ram.data()+0x190000/4;
    auto right=ram.data()+0x1a0000/4;
    ram[0x1289d0/4]=0x80190000;
    ram[0x1289d4/4]=0x801a0000;
    for(auto box:{left,right}){
        box[0x170/4]=0x02030079;
        box[0x19c/4]=0x17001700;
        box[0x1cc/4]=0x05020000;
        box[0x1c4/4]=0x3daaaaab;
    }
    right[0x1e4/4]=0x20000;
    auto adjust=[&](){bt_scene_dialogue_tick(ram.data(),bytes);};
    auto unchanged=[&](){
        assert(left[0x1c4/4]==0x3daaaaab && right[0x1c4/4]==0x3daaaaab);
    };
    phase=5;adjust();unchanged();
    phase=3;
    message=0xff00ffff;adjust();unchanged();
    message=0xff000e06;
    left[0x19c/4]=0x17001600;right[0x170/4]=0x02020079;
    adjust();unchanged();
    left[0x19c/4]=0x17001700;right[0x170/4]=0x02030079;
    ram[0x1289d0/4]=0x803ffff8;ram[0x1289d4/4]=0x801a0001;
    adjust();unchanged();
    ram[0x1289d0/4]=0x80190000;ram[0x1289d4/4]=0x801a0000;
    state.bt_scenes=0;
    tick(60);unchanged();
    state.bt_scenes=1;
    tick(0);unchanged();
    tick(-1,1);unchanged();
    tick(-1);
    const unsigned first=left[0x1c4/4],next=right[0x1c4/4];
    assert(first>next && first<0x3f000000 && next>0x3daaaaab);
    tick(-1);assert(first==left[0x1c4/4] && next==right[0x1c4/4]);
    for(auto box:{left,right}){
        float remaining;
        memcpy(&remaining,box+0x1c4/4,sizeof(remaining));
        while(remaining>0){
            remaining-=.017f;
            memcpy(box+0x1c4/4,&remaining,4);
            adjust();assert(memcmp(box+0x1c4/4,&remaining,4)==0);
        }
    }
    tick(0);wait=3;
    tick(-1);tick(-1,1);assert(wait==3 && !state.owns_wait);
    tick(-1);tick(0);assert(wait==3 && !state.owns_wait);
    tick(60);wait=4;tick(60);assert(wait==4 && !state.owns_wait);
    wait=2;tick(60);assert(wait==2 && !state.owns_wait);
    wait=3;ram[0x15178/4]^=1;tick(60);assert(wait==3 && !state.owns_wait);
    room=0x200af;assert(!scene());
    room=0x300a1;assert(!scene());
    phase=5;
    for(unsigned map:{0x13a,0xb9,0x14f,0x116,0x18b,0xa1}){
        room=0x20000|map;
        assert(!scene());
    }
    std::puts("Tooie title, file select, twelve opening story rooms and scheduler rollback PASS");
}
