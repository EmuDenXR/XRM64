/* USA ambient overlays. Synthetic code slots, no game files required. */
#include <cassert>
#include <cstdio>
#include <cstring>
#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrCullProfile.h"
static uint32_t ram[0x800000/4],native[0x3000/4];
#define AT(a) ram[(a)/4]
static unsigned invalidations;
static void flush(void *,uint32_t at,size_t n)
{
    assert(n==4 && at>=0x800247f4u && at<0x80026298u);
    ++invalidations;
}
/* As in the encounter fixture, zero-fill unmodified words and use the
 * normal production transaction with the hash of this synthetic fixture. */
static int synthetic(const rmgxr_cull_profile *profile,uint32_t *dram,size_t bytes,
    const char *rom,int request,void (*invalidate)(void*,uint32_t,size_t),void *user)
{
    auto copy=*profile;
    assert(copy.window_address==0x8002601cu || copy.window_address==0x800247f4u);
    const auto offset=(copy.window_address-0x80024000u)/4;
    copy.fingerprint=2166136261u;
    for(size_t i=0;i<copy.window_words;++i)
        copy.fingerprint=(copy.fingerprint^native[offset+i])*16777619u;
    return rmgxr_cull_apply(&copy,dram,bytes,rom,request,invalidate,user);
}
#define rmgxr_cull_apply synthetic
#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrDK64Visibility.h"
#undef rmgxr_cull_apply
static void configure(unsigned scene)
{
    AT(0x76a0a8)=scene;
    AT(0x76a058)=scene==176?5048:3000;
    AT(0x76a050)=0x80520000; AT(0x76a054)=0x80540000;
    AT(0x51fff4)=AT(0x53fff4)=AT(0x76a058)*8;
    AT(0x7fbb64)=0x1000; AT(0x76a088)=1200;
}
static int step(int mode=DK64_ENABLED,uint32_t pc=0,uint32_t ra=0,uint32_t epc=0)
{
    return dk64_update_swarm(ram,sizeof ram,RMGXR_DK64_US_MD5,mode,pc,ra,epc,flush,nullptr);
}
static void untouched()
{
    assert(!std::memcmp(native,&AT(0x24000),sizeof native));
}
/* Interpret the tiny shared model dispatch, including annulled delay
 * slots. Stop before the original frame lookup. */
static unsigned cutoff(unsigned model)
{
    uint32_t at=0,t6=0,t7=0;
    auto simple=[&](uint32_t w) {
        if(!w || w==0x254a44fc) return;
        if((w>>16)==0x3c01) at=w<<16;
        else if((w>>16)==0x3421) at|=w&0xffff;
        else if(w==0x908e01e5) t6=model;
        else if((w>>16)==0x25ce) t6+=static_cast<int16_t>(w);
        else if((w>>16)==0x2dcf) t7=t6<(w&0xffff);
        else if((w>>16)==0x2dce) t6=t6<(w&0xffff);
        else assert(false);
    };
    simple(AT(0x26024));
    unsigned pc=0x2602c;
    for(int guard=0;guard<15 && pc!=0x26034;++guard){
        const uint32_t w=AT(pc), op=w>>16;
        if(op==0x1000 || op==0x11c0 || op==0x51c0 || op==0x55e0){
            const bool taken=op==0x1000 || (op==0x55e0?t7!=0:t6==0);
            if(taken || op==0x11c0) simple(AT(pc+4));
            pc+=taken?4+4*static_cast<int16_t>(w):8;
        }else{
            simple(w);
            pc+=4;
        }
    }
    assert(pc==0x26034);
    return at;
}
int main()
{
    const rmgxr_cull_profile *profiles[]={&dk64_wings,&dk64_swarm_legacy,&dk64_swarm,
        &dk64_wild_swarm,&dk64_bat_range,&dk64_wild_mixed,&dk64_training_mixed};
    for(const auto p:profiles)
        for(size_t i=0;i<p->patch_count;++i){
            const auto w=p->patches[i];
            auto &slot=AT(w.address-0x80000000u);
            assert(!slot || slot==w.original);
            slot=w.original;
        }
    AT(0x26c14)=0x0c009807;
    std::memcpy(native,&AT(0x24000),sizeof native);
    assert(dk64_update_swarm(nullptr,0,nullptr,DK64_ENABLED,0,0,0,flush,nullptr)==RMGXR_CULL_MEMORY_REFUSED);
    assert(dk64_update_swarm(ram,sizeof ram,"other",DK64_ENABLED,0,0,0,flush,nullptr)==RMGXR_CULL_ROM_REFUSED);
    for(unsigned m=0;m<216;++m){
        configure(m);
        const bool allowed=m==7 || m==33 || m==34 || m==56 || m==72 || m==176;
        if(!allowed){step();untouched();continue;}
        step(DK64_ENABLED,0x80024880);untouched();
        step(DK64_ENABLED,0,0x80026048);untouched();
        step(DK64_ENABLED,0,0,0x80026260);untouched();
        AT(0x7fbb64)=0;step();untouched();
        AT(0x7fbb64)=0x1000;AT(0x51fff4)^=1;step();untouched();
        configure(m);
        assert(step()==RMGXR_CULL_APPLIED);
        const auto mark=invalidations;
        assert(step()==RMGXR_CULL_ACTIVE && mark==invalidations);
        assert(AT(0x24804)==0x00a08825);
        for(unsigned k=0;k<256;++k){
            const bool butter=(k>=119 && k<=121) && (m==7 || m==34 || m==176);
            const unsigned expected=k==128?768*768:butter?(m==176?0x890000:1024*1024):
                (m==176?512*512:350*350);
            assert(cutoff(k)==expected);
        }
        AT(0x76a088)=AT(0x76a058)-600;step(DK64_ADAPTIVE);
        assert(dk64_live_swarm(ram)==(m==176?&dk64_swarm:(m==7||m==34)?&dk64_wild_swarm:nullptr));
        AT(0x76a088)=1000;step();
        assert(cutoff(128)==768*768);
        step(DK64_OFF);untouched();
    }
    /* Resume an older patched state, change map, then enter a boss. */
    assert(synthetic(&dk64_swarm_legacy,ram,sizeof ram,RMGXR_DK64_US_MD5,1,flush,nullptr)==RMGXR_CULL_APPLIED);
    configure(7);step();assert(dk64_live_swarm(ram)==&dk64_wild_mixed);
    configure(72);step();assert(dk64_live_swarm(ram)==&dk64_bat_range);
    configure(176);step();assert(dk64_live_swarm(ram)==&dk64_training_mixed);
    configure(196);step();untouched();
    configure(7);AT(0x260f0)^=1;
    assert(step()==RMGXR_CULL_SIGNATURE_REFUSED && !dk64_live_swarm(ram));
    AT(0x260f0)^=1;
    step(DK64_OFF);untouched();
    std::puts("PASS DK64 ambient wings and range, mixed model dispatch, switching, guards and rollback");
}
