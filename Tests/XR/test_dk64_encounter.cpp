/* Synthetic retail-shaped encounters. No ROM, saves or graphics required. */
#include <cassert>
#include <cstdio>
#include <cstring>
#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrCullProfile.h"
static uint32_t ram[0x800000/4];
#define AT(x) ram[(x)/4]
static uint32_t fixtureHash;
static unsigned invalidated;
static void flush(void*,uint32_t at,size_t n)
{
    assert(at>=0x80727a08 && at<=0x80727a50 && n==4); ++invalidated;
}
/* Populate the unchanged instructions with zeros. Validate that window
 * with the actual production patch transaction and its normal guards. */
static int synthetic(const rmgxr_cull_profile *profile,uint32_t *dram,size_t bytes,
    const char *rom,int request,void(*invalidate)(void*,uint32_t,size_t),void *user)
{
    auto copy=*profile;
    assert(copy.window_address==0x807279c4 && copy.window_words==55);
    copy.fingerprint=fixtureHash;
    return rmgxr_cull_apply(&copy,dram,bytes,rom,request,invalidate,user);
}
#define rmgxr_cull_apply synthetic
#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrDK64Visibility.h"
#undef rmgxr_cull_apply
static uint32_t f(float v) { uint32_t u; std::memcpy(&u,&v,4); return u; }
static unsigned step(int mode=DK64_ENABLED,uint32_t pc=0) {
    return dk64_enc_tick(ram,sizeof ram,mode,RMGXR_DK64_US_MD5,pc,0,0,flush,nullptr);
}
int main()
{
    const uint32_t native[]={0x00b7001c,0x02500000u,0,0xaa460508u,0x08020a0au,0x5e5e0100u};
    const auto &p=dk64_enc_code;
    for (const auto &w:dk64_enc_words) AT(w.address-0x80000000u)=w.original;
    fixtureHash=2166136261u;
    for (unsigned i=0;i<p.window_words;i++)
        fixtureHash=(fixtureHash^AT(p.window_address-0x80000000u+i*4))*16777619u;
    AT(0x76a050)=0x80520000; AT(0x76a054)=0x80540000; AT(0x76a058)=3000;
    AT(0x51fff4)=AT(0x53fff4)=3000*8; AT(0x76a088)=1520;
    AT(0x727e50)=0x0c1ca032; AT(0x727e14)=0x0c1ca001; AT(0x727ebc)=0xa20e0042;
    AT(0x76a0a8)=135; AT(0x755694)=0x80100000; AT(0x7fc924)=0x80200000;
    AT(0x100000)=7u<<16; AT(0x100004)=0x80110000;
    auto d=&AT(0x75eb80)+30, t=&AT(0x110000), a=&AT(0x300000);
    std::memcpy(d,native,sizeof native);
    for (unsigned i=0;i<7;++i) {
        auto sp=t+18*i, actor=a+128*i;
        sp[0]=sp[17]=(i ? 5u : 76u)<<24;
        sp[4]=0x201+i; sp[6]=0x80300000u+512*i; sp[9]=0x1360000;
        sp[16]=0x123405aa; actor[1]=0x80121000; actor[22]=183;
        actor[24]=0x1068377; actor[31]=f(505.f+i*20.f); actor[74]=0xb001f4;
    }
    assert(!dk64_enc_layout(191,12) && !dk64_enc_layout(34,16));
    assert(!dk64_enc_layout(135,6) && dk64_enc_layout(135,7));
    assert(!step(DK64_OFF) && !step(DK64_ENABLED,0x80727a10));
    AT(0x7279c4)^=1; assert(!step() && !invalidated); AT(0x7279c4)^=1;
    t[4]^=1; assert(!step()); t[4]^=1;
    assert(!dk64_enc_tick(ram,sizeof ram,2,"other",0,0,0,flush,nullptr));
    assert(step()==4 && invalidated==p.patch_count);
    assert(a[74]==0xb001f4 && a[128+74]==0xb003fd && a[5*128+74]==0xb001f4);
    assert(step(DK64_ADAPTIVE)==2 && a[128+74]==0xb002fd && a[3*128+74]==0xb001f4);
    assert(!step(DK64_OFF) && invalidated==p.patch_count*2);
    for (const auto &w:dk64_enc_words) assert(AT(w.address-0x80000000u)==w.original);
    auto sp=t+18, y=a+128;
    for (unsigned i=2;i<7;++i) {
        t[18*i+16]=(i==2 ? 2 : i==3 ? 3 : i==4 ? 7 : 0)<<8;
        t[18*i+6]=sp[6]; /* stale pointers must not undo another enemy */
    }
    for (unsigned state=0;state<9;++state) {
        sp[16]=(state<<8)|0x123400aa;
        assert(step()==unsigned(state==5 || state==6));
        assert(sp[16]==((state<<8)|0x123400aa) && sp[9]==0x1360000);
        assert(!step(0));
        y[74]=0xb001f4;
    }
    sp[16]=0x500;
    assert(step()==1 && y[24]==0x1068377 && (y[74]>>16)==176);
    y[24]|=0x400; assert(!step() && y[74]==0xb001f4); y[24]&=~0x400u;
    y[24]&=~0x10u; assert(!step()); y[24]|=0x10;
    y[74]=0xff07d0; assert(!step() && y[74]==0xff07d0);
    y[74]=0xff01f4; sp[17]|=4; assert(!step()); sp[17]&=~4u;
    y[22]++; assert(!step()); y[22]--;
    y[85]=0x3b000000; assert(!step()); y[85]=0;
    d[1]++; assert(!step()); d[1]--;
    assert(step()==1);
    AT(0x76a088)=2800; assert(!step() && y[74]==0xff01f4);
    AT(0x76a088)=2150; assert(!step(DK64_ADAPTIVE));
    AT(0x76a088)=1200; assert(step(DK64_ADAPTIVE)==1);
    AT(0x7fbb34)=44u<<16; assert(!step());
    AT(0x7fbb34)=0; AT(0x200210)=0x7fc00000; assert(!step());
    AT(0x200210)=0; assert(step()==1);
    AT(0x76a058)=6000; assert(!step() && y[74]==0xff01f4);
    assert(!std::memcmp(d,native,sizeof native));
    puts("DK64 live distance, stale slots, script/respawn, score, budget and restore passed.");
}
