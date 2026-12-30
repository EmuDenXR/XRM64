#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrBanjoBudget.h"
#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrBanjoFps.h"
#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrTooie.h"
#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrTooieCycles.h"
#include <cassert>
#include <vector>
#include <cstdio>
static unsigned writes;
static void invalidate(void*,uint32_t,size_t){ ++writes; }
static void test_adaptive()
{
    rmgxr_banjo_pressure p{};
    auto pair=[&](double a,double b){banjo_rate_sample(&p,a);banjo_rate_sample(&p,b);};
    for(int i=0;i<100;i++)pair(1.76,0.21); // Alternating heavy and empty VIs fit.
    assert(!p.limited);
    pair(3,3);assert(!p.limited);
    pair(.8,.8);pair(.7,.7);
    for(int i=0;i<3;i++)pair(1.1,1.1);
    assert(!p.limited);
    pair(1.1,1.1);assert(p.limited);
    // Occasional late uploads used to reset a 24-pair streak forever.
    for(int i=0;i<12;i++){
        assert(p.limited);
        pair(i%6==4?1.30:.70,.20);
    }
    assert(!p.limited);
    for(int i=0;i<30;i++)pair(.95,.95);
    assert(!p.limited && !p.trial && !p.backoff);
    pair(1.5,1.5);pair(1.5,1.5);
    for(int i=0;i<120;i++)pair(1.25,.25);
    assert(p.limited);
    // A borderline scene gets a slower trial, even when no individual
    // pair qualifies for the old 0.54 threshold.
    for(int i=0;i<23;i++)pair(.92,.20);
    assert(p.limited);
    pair(.92,.20);assert(!p.limited);
    unsigned retries=0;
    for(int i=0;i<1800;i++){
        if(p.limited){
            pair(.92,.20);
            if(!p.limited)++retries;
        }else pair(1.30,1.30);
    }
    assert(retries>0 && retries<16); // No rapid repeated failed attempts.
    for(int i=0;i<12;i++)pair(1.30,1.30);
    assert(p.limited && p.backoff);
    for(int i=0;i<24 && p.limited;i++)pair(.60,.20);
    assert(!p.limited && !p.backoff); // Spare time returns during backoff.
    pair(1.5,1.5);assert(!p.limited);
    pair(1.5,1.5);assert(p.limited);
    banjo_scene_budget(&p,2);
    assert(!p.limited); // A newly opened dialogue gets a fresh sample.
    for(unsigned i=0;i<6;++i)pair(i<2?1.4:0.65,i<2?1.4:0.65);
    assert(!p.limited);
    for(unsigned i=0;i<6;++i)pair(1.15,1.15);
    assert(p.limited);
    for(unsigned i=0;i<12;++i)pair(i%6==0?1.28:.75,.15);
    assert(!p.limited); // One busy pair per window, adequate average.
    banjo_scene_budget(&p,3);
    for(unsigned i=0;i<12;++i)banjo_rate_sample(&p,1.25);
    assert(p.limited);
    for(unsigned i=0;i<24;++i)banjo_rate_sample(&p,i%3==0?1.3:0.05);
    assert(p.limited);
    for(unsigned i=0;i<24;++i)banjo_rate_sample(&p,i%3==0?.8:0.05);
    assert(!p.limited);
    banjo_scene_budget(&p,0);
    assert(!p.scene_period && !p.odd);
}
int main()
{
    assert(!banjo_fixed_tooie(BANJO_RATE_OFF,60));
    assert(!banjo_fixed_tooie(BANJO_RATE_KAZOOIE,60));
    assert(!banjo_fixed_tooie(BANJO_RATE_TOOIE,-1));
    assert(!banjo_fixed_tooie(BANJO_RATE_TOOIE,0));
    assert(banjo_fixed_tooie(BANJO_RATE_TOOIE,60));
    for (int n=0;n<4096;++n) {
        const auto ticks=rmgxr_tooie_block_ticks(n);
        assert(ticks>=1 && ticks*8>=n+2 && (ticks-1)*8<n+2);
    }
    {
        rmgxr_banjo_budget b{};
        auto sample=[&](unsigned used){return rmgxr_banjo_allow_scene(&b,used,3800,1);};
        assert(!sample(2706)); // Cannot turn visibility on under load.
        b={};
        assert(sample(1500));
        for (auto n : {2508,2510,2639,2695,2700,2706,2706,2700,2698,2696,2695,2680,2577})
            assert(sample(n));
        assert(!b.burst && !b.spiralDense);
        for (unsigned n=0;n<9;++n) assert(sample(2706) && !b.spiralDense);
        assert(sample(0) && sample(2689) && b.spiralDense);
        assert(sample(2100) && !b.burst && b.spiralDense);
        for (unsigned n=0;n<12;++n) assert(sample(2660));
        assert(!sample(2660) && b.wait==90);
        for(unsigned n=0;n<89;++n) assert(!sample(1455) && b.spiralDense);
        assert(sample(1455) && b.spiralDense);
        assert(rmgxr_banjo_allow(&b,1455,3800) && !b.spiralDense);
        b={};
        assert(sample(1500) && sample(2849) && !sample(2850));
        assert(b.spiralDense && b.wait==90);
        b={};
        assert(sample(1500) && sample(2706));
        assert(!rmgxr_banjo_allow(&b,2706,3800) && !b.burst);
    }
    test_adaptive();
    {
        rmgxr_tooie_load range{};
        rmgxr_banjo_budget budget{};
        auto sample=[&](unsigned scene,unsigned used){
            return rmgxr_tooie_adaptive(&range,scene,used,rmgxr_banjo_allow(&budget,used,3800));
        };
        assert(sample(4,1000)==1);
        assert(sample(4,2300)==3);
        assert(sample(4,0)==3);
        assert(sample(4,2660)==0);
        for(int i=0;i<89;++i)assert(sample(4,690)==0);
        for(int i=0;i<100;++i)assert(sample(4,690)==3);
        assert(sample(0,0)==3);
        for(int i=0;i<80;++i)sample(5,690);
        assert(sample(5,690)==1);
        for(int i=0;i<12;++i)sample(5,0);
        assert(!budget.active && !range.tripped);
    }
    for (unsigned game : {BANJO_RATE_KAZOOIE,BANJO_RATE_TOOIE}) {
        const unsigned previous=banjo_rate_session(0,game,0);
        const unsigned fast=banjo_rate_request(previous,game,60);
        assert(previous && fast && previous!=fast);
        assert(banjo_rate_request(fast,game,0)==previous);
        assert(!banjo_rate_request(previous,game,120));
        const unsigned adaptive=banjo_rate_request(previous,game,-1);
        assert(adaptive && adaptive==banjo_rate_session(0,game,-1));
        assert(banjo_rate_request(fast,game,-1)==adaptive);
        assert(banjo_rate_request(adaptive,game,0)==previous);
        assert(banjo_rate_request(adaptive,game,60)==fast);
        assert(banjo_rate_can_restore(adaptive,game,fast));
        assert(banjo_rate_can_restore(previous,game,adaptive));
        assert(!banjo_rate_can_restore(previous,game,previous|3U));
        assert(!banjo_rate_request(previous,game,-2));
        assert(!banjo_rate_request(previous,3-game,60));
        assert(!banjo_rate_request(banjo_rate_session(previous,0,0),game,60));
        assert(banjo_rate_can_restore(fast,game,previous));
        assert(!banjo_rate_can_restore(fast,3-game,previous));
        assert(!banjo_rate_can_restore(banjo_rate_session(fast,game,60),game,previous));
        for (unsigned initial : {0U,2U,6U}) {
            unsigned cycles=2,shift=initial;
            banjo_rate_budget(game,0,&cycles,&shift);
            assert(cycles==2 && shift==initial);
            banjo_rate_budget(game,1,&cycles,&shift);
            const unsigned minimum=game==BANJO_RATE_KAZOOIE?1U:3U;
            assert(cycles==1 && shift==(initial<minimum?minimum:initial));
        }
        constexpr size_t bytes=0x400000;
        std::vector<uint32_t> ram(bytes/4);
        rmgxr_banjo_rate state{game,0,0,0,game==BANJO_RATE_TOOIE,{},0,0,0};
        const bool bk=game==BANJO_RATE_KAZOOIE;
        auto tick=[&](int enabled=1){banjo_rate_tick(&state,ram.data(),bytes,enabled,0,invalidate,nullptr);};
        auto& wait=ram[banjo_wait_offset(game)/4];
        auto& message=ram[(bk?0x382f50:0x128a10)/4];
        wait=2; message=0xffffffff;
        ram[0x37e8e4/4]=3;ram[0x3835d4/4]=1;
        ram[0x132dc0/4]=0x20050;ram[0x135490/4]=0x80001000;
        ram[0x10a0/4]=0x80002000;ram[0x2028/4]=1<<16;
        tick();assert(wait==2 && !state.owns_wait);
        const uint32_t setter[]={bk?0x3c018028u:0x3c018008u,0x03e00008,bk?0xac2408dcu:0xac24913cu,
            bk?0x3c028028u:0x3c028008u,0x03e00008,bk?0x8c4208dcu:0x8c42913cu};
        memcpy(ram.data()+(bk?0x24bf94:0x15178)/4,setter,sizeof(setter));
        banjo_rate_tick(&state,ram.data(),bytes-1,1,0,invalidate,nullptr);assert(wait==2);
        tick(0);assert(wait==2 && !state.owns_wait);
        tick();assert(wait==1 && state.owns_wait);
        tick(0);assert(wait==2 && !state.owns_wait);
        wait=1;tick(0);assert(wait==1 && !state.owns_wait);
        wait=2;tick();wait=3;tick(0);assert(wait==3 && !state.owns_wait);
        wait=2;
        // Exercise the actual scheduler handoff on both supported games.
        rmgxr_banjo_pressure pressure{};
        auto tick_adaptive=[&](double elapsed){
            banjo_rate_sample(&pressure,elapsed);
            banjo_rate_tick(&state,ram.data(),bytes,-1,pressure.limited,invalidate,nullptr);
        };
        tick_adaptive(.3);tick_adaptive(.3);
        assert(wait==1 && state.owns_wait==2);
        for(int vi=0;vi<8;vi++)tick_adaptive(1.1);
        assert(wait==2 && !state.owns_wait);
        for(int vi=0;vi<24;vi++)tick_adaptive(vi%12==0 ? 1.35 : .38);
        assert(wait==1 && state.owns_wait==2);
        tick(0);assert(wait==2 && !state.owns_wait);
        if(bk){
            state.bk_scenes=1;
            ram[0x3835d4/4]=0x1e;wait=3;
            tick(60);assert(wait==3 && !state.title);
            ram[0x381fd0/4]=ram[0x381fd8/4]=16;ram[0x381fd4/4]=5;
            ram[0x36f9f4/4]=0x8031d09c;ram[0x31d0a8/4]=0x0c0d2e5a;
            ram[0x307cdc/4]=0x240100ff;ram[0x307ce4/4]=0x12810044;
            ram[0x307d50/4]=0x1454001e;ram[0x2e46bc/4]=0xe426e8f0;
            ram[0x381fa0/4]=0x803ffffc;
            tick(60);assert(wait==3);
            ram[0x381fa0/4]=0x80004000;
            auto* cell=ram.data()+0x4000/4+505*3;
            cell[0]=1;cell[1]=0x803ffffc;
            tick(60);assert(wait==3);
            cell[1]=0x80010000;
            auto* marker=ram.data()+0x10000/4;
            marker[0]=0x04590166;marker[1]=0xfa6e1906;marker[2]=BK_TITLE_EXIT;
            for(int mode:{-1,60}){
                float seconds=58.5f;
                memcpy(ram.data()+0x37e8f0/4,&seconds,4);
                tick(mode);assert(wait==1 && state.title==0x10008 && marker[2]==BK_TITLE_HELD);
                auto copy=ram;
                bk_title_restore(state.title,copy.data(),bytes);
                assert(copy[0x10008/4]==BK_TITLE_EXIT && marker[2]==BK_TITLE_HELD);
                banjo_rate_tick(&state,ram.data(),bytes,mode,1,invalidate,nullptr);
                assert(wait==3 && marker[2]==BK_TITLE_HELD);
                tick(mode);assert(wait==1);
                seconds=67.42f;
                memcpy(ram.data()+0x37e8f0/4,&seconds,4);
                tick(mode);assert(wait==1 && !state.title && marker[2]==BK_TITLE_EXIT);
                tick(0);assert(wait==3);
            }
            ram[0x37e8f0/4]=0;
            tick(60);state.bk_scenes=0;tick(60);
            assert(wait==3 && marker[2]==BK_TITLE_EXIT);
            state.bk_scenes=1;tick(60);marker[2]=0x12345678;tick(60);
            assert(wait==3 && !state.title && marker[2]==0x12345678);
            state.bk_scenes=0;ram[0x3835d4/4]=1;wait=2;
        }
        tick();assert(wait==1 && state.owns_wait);
        message=0;tick();assert(wait==2 && !state.owns_wait);
        state.bk_scenes=1;
        if(bk){
            tick(60);assert(wait==2); // missing dialogue code
            for(auto p:bk_dialogue_code)ram[p.offset/4]=p.original;
            ram[BK_SECONDS]=123;tick(60);assert(wait==2 && ram[BK_SECONDS]==123);
            ram[BK_SECONDS]=0;
        }
        for(int target:{60,-1}){
            tick(target);assert(wait==(bk?1u:2u));
            tick(0);assert(wait==2 && !state.owns_wait);
            if(bk){
                tick(target);assert(wait==1);
                ram[0x37e8f4/4]=1u<<24;tick(target);assert(wait==2);
                ram[0x37e8f4/4]=0;ram[0x37e8ec/4]=1;tick(target);assert(wait==2);
                ram[0x37e8ec/4]=0;
                auto& map=ram[0x3835d4/4];
                for(unsigned id:{0x1eu,0x7eu,0x82u,0x8au,0x20u}){
                    map=id;tick(target);assert(wait==2);
                }
                for(unsigned id:{0x1fu,0x91u,0x81u,0x7cu,0x7du,0x89u,0x85u,0x7bu,0x86u}){
                    map=id;
                    const unsigned period=(id==0x85 || id==0x7b || id==0x86)?3:2;
                    wait=5-period;tick(target);assert(wait==5-period && !state.dialogue.period);
                    wait=period;tick(target);assert(wait==1 && state.owns_wait==period);
                    assert(state.dialogue.period==period && ram[BK_GATE] && ram[BK_STEP]==period);
                    auto count=writes;
                    for(unsigned i=1;i<=period;++i){
                        tick(target);assert(ram[BK_GATE]==(i==period));
                    }
                    ram[0x382f3c/4]=0x803ffffc; // truncated first box
                    ram[0x382f40/4]=0x80001000;
                    ram[0x1134/4]=6<<16;ram[0x11a4/4]=1<<16;
                    tick(target);assert(ram[BK_GATE] && writes==count);
                    ram[0x11a4/4]=0;
                    auto copy=ram;
                    bk_dialogue_restore(&state.dialogue,copy.data(),bytes,nullptr,nullptr);
                    for(auto p:bk_dialogue_code)assert(copy[p.offset/4]==p.original);
                    assert(!copy[BK_GATE] && !copy[BK_SECONDS] && !copy[BK_STEP] && ram[BK_STEP]);
                    message=0xffffffff;tick(target);assert(wait==1 && !state.dialogue.period);
                    for(auto p:bk_dialogue_code)assert(ram[p.offset/4]==p.original);
                    tick(0);assert(wait==period);
                    message=0;
                }
                // Opening story fades continue to draw until the map load.
                // Keep the 1-VI wait, including the last E5F dialogue frame.
                struct Fade { unsigned from,request,period; };
                const Fade opening[]={{0x85,0x017b0001,3},{0x7b,0x01810001,3},
                    {0x81,0x017d0001,2},{0x7d,0x017c0001,2},{0x7c,0x01860001,2},
                    {0x86,0x01890001,3},{0x89,0x01011201,2}};
                auto& transition=ram[0x37e8f4/4];
                for(const auto& fade:opening){
                    map=fade.from;wait=fade.period;
                    message=map==0x86?0xe5f0000u:0xffffffffu;
                    tick(target);assert(wait==1);
                    transition=fade.request;
                    for(int i=0;i<214;++i){
                        tick(target);assert(wait==1 && state.owns_wait==fade.period);
                        assert(state.dialogue.period==(map==0x86?3u:0u));
                    }
                    transition^=0x100;tick(target);assert(wait==fade.period);
                    transition=fade.request;tick(target);assert(wait==1);
                    ram[0x37e8e4/4]=2;tick(target);assert(wait==fade.period);
                    ram[0x37e8e4/4]=3;state.bk_scenes=0;tick(target);assert(wait==fade.period);
                    state.bk_scenes=1;transition=0;
                }
                message=0;
                wait=2;map=1;tick(target);assert(wait==1);
                ram[0x33507c/4]=0x42;tick(target);
                assert(wait==2 && !state.dialogue.period && ram[0x33507c/4]==0x42);
                ram[0x33507c/4]=0x0c0c434b;
            }
        }
        tick(60);state.bk_scenes=0;tick(60);assert(wait==2 && !state.owns_wait);
        wait=1;tick();assert(wait==1 && !state.owns_wait);
        message=0xffffffff;wait=3;tick();assert(wait==3);
        wait=2;tick();assert(wait==1);
        if(bk)ram[0x37e8e4/4]=2;
        else ram[0x2028/4]=2<<16;
        tick();assert(wait==2);
        if(!bk){ram[0x135490/4]=0x803ffffc;tick();assert(wait==2);}
        auto& mode=ram[(bk?0x37e8e4:0x127630)/4];
        auto& transition=ram[(bk?0x37e8f4:0x127640)/4];
        auto& room=ram[(bk?0x3835d4:0x132dc0)/4];
        room=bk?0x89:0x2018b;
        mode=3;
        const unsigned original=bk?2:3;
        wait=original;
        tick(60);assert(wait==original); // opt-in only
        state.test_intro=1;
        tick(-1);assert(wait==original); // no automatic rate
        tick(60);assert(wait==1 && state.owns_wait==original);
        message=0;tick(60);assert(wait==original && !state.owns_wait);
        message=0xffffffff;tick(60);assert(wait==1);
        transition=1<<24;tick(60);assert(wait==original);
        transition=0;mode=5;tick(60);assert(wait==original);
        mode=3;tick(60);assert(wait==1);
        tick(0);assert(wait==original && !state.owns_wait);
        tick(60);wait=4;tick(60);tick(0);assert(wait==4);
        wait=1;tick(60);tick(0);assert(wait==1 && !state.owns_wait);
        wait=original;room++;tick(60);assert(wait==original);
    }
    for (unsigned limit : {3700U,3800U}) {
        rmgxr_banjo_budget b{};
        auto allow=[&](unsigned used){return rmgxr_banjo_allow(&b,used,limit);};
        for(int i=0;i<45;++i) assert(!allow(0));
        assert(allow(limit/2));
        assert(allow(limit*7/10-1));
        assert(!allow(limit*7/10));
        for(int i=0;i<89;++i) assert(!allow(limit/3));
        assert(!allow(limit/2+1));
        for(int i=0;i<89;++i) assert(!allow(limit/3));
        assert(allow(limit/3));
        for(int i=0;i<11;++i) assert(allow(0));
        assert(!allow(0));
        assert(!allow(limit+1));
    }
    for (int tier=0;tier<=5;++tier) {
        assert(rmgxr_bk_demo_range(2,1904,7,tier)==(tier?2:0));
        assert(rmgxr_bk_demo_range(13,1260,7,tier)==(tier?2:0));
        assert(rmgxr_bk_demo_range(28,396,7,tier)==(tier?2:0));
        assert(rmgxr_bk_demo_range(28,396,3,tier)==tier);
        assert(rmgxr_bk_demo_range(2,1904,3,tier)==tier);
        assert(rmgxr_bk_demo_range(13,1260,2,tier)==tier);
        assert(rmgxr_bk_demo_range(2,1280,7,tier)==tier);
        assert(rmgxr_bk_demo_range(1,784,3,tier)==tier);
        assert(rmgxr_bk_demo_range(34,468,7,tier)==tier);
    }
    rmgxr_bk_load scene{};
    for(int i=0;i<11;++i)assert(rmgxr_bk_range(&scene,1,784,930,1)==1);
    assert(rmgxr_bk_range(&scene,1,784,930,1)==3);
    for(int i=0;i<4;++i)assert(rmgxr_bk_range(&scene,1,784,1810,1)==3);
    assert(rmgxr_bk_range(&scene,1,784,1810,1)==2);
    assert(!rmgxr_bk_range(&scene,1,784,2600,0));
    assert(rmgxr_bk_range(&scene,1,784,340,1)==2);
    assert(rmgxr_bk_range(&scene,2,1904,400,1)==2);
    assert(rmgxr_bk_range(&scene,7,2448,400,1)==2);
    scene={};
    assert(rmgxr_bk_fixed(&scene,1,784,1900,1)==3);
    assert(rmgxr_bk_fixed(&scene,2,1904,1900,1)==1);
    assert(!rmgxr_bk_fixed(&scene,2,1904,2590,0));
    assert(rmgxr_bk_fixed(&scene,2,1904,400,1)==2);
    for(unsigned map:{7U,27U,69U}){
        assert(rmgxr_bk_fixed(&scene,map,700,80,1)==2);
        assert(rmgxr_bk_range(&scene,map,700,80,1)==2);
    }
    auto p=rmgxr_tooie_horizontal;
    // No extra tier before sustained spare room. A single high-water
    // event latches off until a real map transition.
    rmgxr_banjo_margin margin{};
    for(unsigned i=0;i<60;++i)assert(rmgxr_bt_margin(&margin,323,990,2)==2);
    for(unsigned i=0;i<35;++i)assert(rmgxr_bt_margin(&margin,323,880,2)==2);
    for(unsigned i=0;i<36;++i)assert(rmgxr_bt_margin(&margin,323,699,2)==2);
    assert(rmgxr_bt_margin(&margin,323,800,1)==1);
    for(unsigned i=0;i<35;++i){
        assert(rmgxr_bt_margin(&margin,323,900,2)==2);
        assert(rmgxr_bt_margin(&margin,323,0,2)==2);
    }
    assert(rmgxr_bt_margin(&margin,323,900,2)==5);
    assert(rmgxr_bt_margin(&margin,323,1299,2)==5);
    assert(rmgxr_bt_margin(&margin,323,1300,2)==2);
    for(unsigned i=0;i<60;++i)assert(rmgxr_bt_margin(&margin,323,400,2)==2);
    for(unsigned i=0;i<36;++i)assert(rmgxr_bt_margin(&margin,324,720,2)==(i==35?5:2));
    assert(rmgxr_bt_margin(&margin,324,0,0)==0);
    assert(rmgxr_bt_margin(&margin,324,900,3)==3);
    for(unsigned map:{7U,27U,69U}){
        for(int i=0;i<60;++i)assert(rmgxr_bk_margin(&margin,map,1800,700,2,0)==2);
        assert(rmgxr_bk_margin(&margin,map,700,700,2,1)==2);
    }
    assert(rmgxr_bk_margin(&margin,1,710,800,3,1)==5);
    assert(rmgxr_bk_margin(&margin,1,710,800,0,1)==0);
    for(unsigned i=0;i<36;++i)assert(rmgxr_bk_margin(&margin,2,1904,990,2,0)==(i==35?4:2));
    assert(rmgxr_bk_margin(&margin,2,1904,1320,2,0)==2);
    std::vector<uint32_t> ram(0x400000/4);
    writes=0;
    auto tick=[&](const char* md5){return rmgxr_tooie_tick(ram.data(),ram.size()*4,md5,1,invalidate,nullptr);};
    assert(tick("B29599651A13F681C9923D69354BF4A3")==RMGXR_CULL_ROM_REFUSED);
    assert(tick(p.rom_md5)==RMGXR_CULL_IDLE);
    assert(p.patch_count==1);
    size_t target=(p.patches[0].address-0x80000000U)/4;
    ram[target]=p.patches[0].original;
    assert(tick(p.rom_md5)==RMGXR_CULL_SIGNATURE_REFUSED && writes==0);
    p.fingerprint=2166136261U;
    for(size_t i=0;i<p.window_words;++i)
        p.fingerprint=(p.fingerprint^ram[(p.window_address-0x80000000U)/4+i])*16777619U;
    auto apply=[&](int on){return rmgxr_cull_apply(&p,ram.data(),ram.size()*4,p.rom_md5,on,invalidate,nullptr);};
    assert(apply(1)==RMGXR_CULL_APPLIED && ram[target]==p.patches[0].replacement);
    assert(apply(1)==RMGXR_CULL_ACTIVE && writes==1);
    assert(apply(0)==RMGXR_CULL_RESTORED && ram[target]==p.patches[0].original && writes==2);
    auto planes=rmgxr_tooie_camera;
    assert(planes.patch_count==3 && planes.window_words==62);
    assert(planes.patches[0].address==0x800ca1fcU);
    assert(planes.patches[1].address==0x800ca248U);
    assert(planes.patches[2].address==0x800ca28cU);
    assert(planes.patches[0].replacement==0x3c0642a8U);
    assert(planes.patches[1].replacement==0x3c06429cU);
    assert(planes.patches[2].replacement==planes.patches[0].replacement);
    // Synthetic camera functions. Check independent side rebuilds, the
    // vertical plane and fail-closed behavior across the shared window.
    const auto base=(planes.window_address-0x80000000U)/4;
    for(size_t i=0;i<planes.patch_count;++i)
        ram[(planes.patches[i].address-0x80000000U)/4]=planes.patches[i].original;
    planes.fingerprint=2166136261U;
    for(size_t i=0;i<planes.window_words;++i)
        planes.fingerprint=(planes.fingerprint^ram[base+i])*16777619U;
    auto set=[&](bool on){return rmgxr_cull_apply(&planes,ram.data(),ram.size()*4,
        planes.rom_md5,on,invalidate,nullptr);};
    const auto baseline=ram;
    writes=0;
    ram[base+61]^=1;
    assert(set(true)==RMGXR_CULL_SIGNATURE_REFUSED && !writes);
    ram[base+61]^=1;
    assert(set(true)==RMGXR_CULL_APPLIED && writes==3);
    assert(set(true)==RMGXR_CULL_ACTIVE && writes==3);
    assert(ram[target]==baseline[target]);
    assert(set(false)==RMGXR_CULL_RESTORED && writes==6 && ram==baseline);
    rmgxr_tooie_load load{};
    for(int i=0;i<5;++i)assert(rmgxr_tooie_range(&load,1600)==1);
    assert(rmgxr_tooie_range(&load,0)==1);
    assert(rmgxr_tooie_range(&load,1600)==2);
    for(int i=0;i<50;++i)assert(rmgxr_tooie_range(&load,1000)==2);
    for(int i=0;i<35;++i)assert(rmgxr_tooie_range(&load,700)==2);
    assert(rmgxr_tooie_range(&load,700)==1);
    for(int i=0;i<11;++i)assert(rmgxr_tooie_range(&load,2080)!=3);
    assert(rmgxr_tooie_range(&load,2080)==3);
    for(int i=0;i<100;++i)assert(rmgxr_tooie_range(&load,1430)==3);
    for(int i=0;i<35;++i)assert(rmgxr_tooie_range(&load,930)==3);
    assert(rmgxr_tooie_range(&load,930)==2);
    auto selectPlanes=[&](int mode){return rmgxr_tooie_select(&planes,ram.data(),ram.size()*4,
        planes.rom_md5,mode,invalidate,nullptr);};
    assert(selectPlanes(1)==RMGXR_CULL_APPLIED);
    assert(selectPlanes(2)==RMGXR_CULL_APPLIED);
    const auto compact=ram;
    assert(compact[0xca1fc/4]==0x3c064280U && compact[0xca248/4]==0x3c064280U);
    assert(selectPlanes(2)==RMGXR_CULL_ACTIVE && ram==compact);
    assert(selectPlanes(5)==RMGXR_CULL_ACTIVE && ram==compact);
    assert(selectPlanes(6)==RMGXR_CULL_APPLIED);
    assert(ram[0xca1fc/4]==0x3c0642a8U && ram[0xca248/4]==0x3c06429cU);
    assert(selectPlanes(4)==RMGXR_CULL_ACTIVE && selectPlanes(6)==RMGXR_CULL_ACTIVE);
    assert(selectPlanes(2)==RMGXR_CULL_APPLIED && ram==compact);
    ram[base+61]^=1;
    assert(selectPlanes(1)==RMGXR_CULL_SIGNATURE_REFUSED);
    ram[base+61]^=1;
    assert(ram==compact);
    assert(selectPlanes(1)==RMGXR_CULL_APPLIED);
    assert(selectPlanes(0)==RMGXR_CULL_RESTORED && ram==baseline);
    ram=compact;
    assert(selectPlanes(0)==RMGXR_CULL_RESTORED && ram==baseline);
    for(int mode=0;mode<=2;++mode){
        for(const auto &old:rmgxr_tooie_old_planes)ram[(old.address-0x80000000U)/4]=old.replacement;
        assert(selectPlanes(mode)==(mode?RMGXR_CULL_APPLIED:RMGXR_CULL_RESTORED));
        if(mode)assert(selectPlanes(0)==RMGXR_CULL_RESTORED);
        assert(ram==baseline);
    }
    // Independent synthetic signatures for all four draw windows.
    auto boxes=rmgxr_tooie_boxes, traversal=rmgxr_tooie_traversal, distance=rmgxr_tooie_distance, model=rmgxr_tooie_model;
    const rmgxr_cull_profile *windows[]={&boxes,&traversal,&distance,&model};
    for(auto *p:{&boxes,&traversal,&distance,&model}){
        size_t start=(p->window_address-0x80000000U)/4;
        for(size_t i=0;i<p->patch_count;i++){
            const auto &w=p->patches[i];
            assert(i==0 || p->patches[i-1].address<w.address);
            ram[(w.address-0x80000000U)/4]=w.original;
        }
        p->fingerprint=2166136261U;
        for(size_t i=0;i<p->window_words;++i)p->fingerprint=(p->fingerprint^ram[start+i])*16777619U;
    }
    const auto stock=ram;
    const auto group=[&](bool on){return banjo_apply_group(windows,4,ram.data(),ram.size()*4,
        planes.rom_md5,on,invalidate,nullptr);};
    writes=0;
    ram[0xe42c8/4]^=1;
    assert(group(true)==RMGXR_CULL_SIGNATURE_REFUSED && !writes);
    ram[0xe42c8/4]^=1;
    assert(group(true)==RMGXR_CULL_APPLIED && writes==34);
    assert(group(true)==RMGXR_CULL_ACTIVE && writes==34);
    assert(ram[0xe42c0/4]==0x3c013fc0U && ram[0xcaa48/4]==0x3c014618U);
    assert(group(false)==RMGXR_CULL_RESTORED && writes==68 && ram==stock);
    assert(group(false)==RMGXR_CULL_IDLE);
    ram[0xde68c/4]^=1;
    assert(group(true)==RMGXR_CULL_SIGNATURE_REFUSED && writes==68);
    ram[0xde68c/4]^=1;
    assert(group(true)==RMGXR_CULL_APPLIED && ram[0xde6a8/4]==0x3c0944c8U);
    auto revert=[&](const rmgxr_cull_profile &window, uint32_t word){
        return rmgxr_tooie_revert_variant(&window,ram.data(),ram.size()*4,
            planes.rom_md5,word,invalidate,nullptr);
    };
    ram[0xe42c0/4]=0x3c013f98U;
    ram[0xcaa48/4]=0x3c01459cU;
    ram[0xe42c8/4]^=1;
    assert(revert(distance,0x3c013f98U)==RMGXR_CULL_SIGNATURE_REFUSED);
    assert(ram[0xe42c0/4]==0x3c013f98U);
    ram[0xe42c8/4]^=1;
    assert(revert(distance,0x3c013f98U)==RMGXR_CULL_RESTORED);
    assert(revert(boxes,0x3c01459cU)==RMGXR_CULL_RESTORED);
    assert(group(true)==RMGXR_CULL_APPLIED);
    ram[0xe42c0/4]=0x3c013f9cU;
    assert(revert(distance,0x3c013f9cU)==RMGXR_CULL_RESTORED);
    assert(group(true)==RMGXR_CULL_APPLIED);
    ram[0xe42c0/4]=0x3c013fa4U;
    assert(revert(distance,0x3c013fa4U)==RMGXR_CULL_RESTORED);
    assert(group(true)==RMGXR_CULL_APPLIED);
    ram[0xe42c0/4]=0x3c013f90U;
    assert(revert(distance,0x3c013f90U)==RMGXR_CULL_RESTORED);
    assert(group(false)==RMGXR_CULL_RESTORED && ram==stock);
    const rmgxr_cull_profile *ordered[]={&boxes,&traversal,&model,&distance};
    auto fixedDraw=[&](int mode){
        return rmgxr_tooie_draw(ordered,4,ram.data(),ram.size()*4,
            planes.rom_md5,mode,invalidate,nullptr);
    };
    assert(fixedDraw(4)==RMGXR_CULL_APPLIED);
    assert(fixedDraw(6)==RMGXR_CULL_ACTIVE);
    for(const auto &w:rmgxr_tooie_range_words)
        assert(ram[(w.address-0x80000000U)/4]==w.original);
    for(auto *p:{&boxes,&traversal,&model})
        assert(banjo_window_ready(p,ram.data(),ram.size()*4)==RMGXR_CULL_ACTIVE);
    writes=0;
    assert(fixedDraw(6)==RMGXR_CULL_ACTIVE && !writes);
    assert(fixedDraw(4)==RMGXR_CULL_APPLIED && writes==6);
    assert(fixedDraw(0)==RMGXR_CULL_RESTORED && ram==stock);
    assert(fixedDraw(6)==RMGXR_CULL_APPLIED);
    ram[0xe42c8/4]^=1;
    assert(fixedDraw(6)==RMGXR_CULL_SIGNATURE_REFUSED);
    ram[0xe42c8/4]^=1;
    assert(ram==stock);
    std::puts("Banjo budgets and Tooie camera planes rollback PASS");
}
