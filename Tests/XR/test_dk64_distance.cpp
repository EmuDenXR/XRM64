/* Synthetic DK Isles. No ROM, saves or capture assets required. */
#include <cassert>
#include <cstdio>
#include <cstring>
#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrDK64Visibility.h"
static uint32_t ram[0x800000/4];
#define AT(a) ram[(a)/4]
static uint32_t bits(float value) {
    uint32_t u; memcpy(&u,&value,4); return u;
}
static uint32_t* node(unsigned i) { return &AT(0x210000+i*40); }
static void scene() {
    AT(0x755318)=6u<<24; AT(0x750ab4)=1u<<24;
    AT(0x76a0a8)=34; AT(0x7fbb4c)=0x80100000;
    AT(0x7f6c28)=3; AT(0x7f6c20)=2;
    AT(0x7f6c18)=0x80300000; AT(0x7f6c1c)=0x80400000;
    AT(0x400004)=0x11388; AT(0x400008)=0x10000;
    AT(0x40000c)=0x10000; AT(0x400010)=0x13880101;
    AT(0x76a050)=0x80520000; AT(0x76a054)=0x80540000;
    AT(0x76a058)=3000; AT(0x51fff4)=AT(0x53fff4)=3000*8;
    AT(0x76a088)=1520; AT(0x7fc924)=0x80180000;
    AT(0x747d70)=10; AT(0x7f6000)=0x80200000;
    AT(0x300000)=1u<<24; AT(0x300014)=0x80210000;
    for(unsigned i=0;i<10;++i) {
        auto n=node(i),p=&AT(0x200000+i*144),m=&AT(0x220000+i*256);
        p[8]=n[0]=0x80220000+i*256;
        n[1]=bits(i<6 ? 610.f : i==6 ? 1300.f : 1010.f);
        n[5]=i==9 ? 0 : 0x80210000+(i+1)*40;
        n[6]=i==0 ? 0 : 0x80210000+(i-1)*40;
        n[9]=1u<<24;
        p[33]=(i==6 ? 0x6cu : i==7 ? 0x74u : i==8 ? 0x210u : 0x111u)<<16;
        p[34]=i<<16; m[45]=i;
        m[48]=(i==7 ? 900u : 600u)<<16; n[7]=m[48]|i;
    }
}
static unsigned meshes(int mode) { return dk64_range_tick(ram,sizeof(ram),mode).meshes; }
static void unexpected(void*,uint32_t,size_t){assert(false);}
int main(){
    scene();
    assert(meshes(DK64_ENABLED)==9);
    for(unsigned i=0;i<9;++i) assert(node(i)[7]==((1700u<<16)|i));
    assert(node(9)[7]>>16==600);
    assert(meshes(DK64_OFF)==0 && node(7)[7]>>16==900 && node(6)[7]>>16==600);
    node(9)[6]=0;
    assert(!meshes(DK64_ENABLED) && node(7)[7]>>16==900);
    scene();
    AT(0x76a088)=2150;
    assert(meshes(DK64_ADAPTIVE)==6);
    AT(0x76a088)=2149;
    assert(meshes(DK64_ADAPTIVE)==9);
    AT(0x657014)=dk64_isles_portal_words[0].replacement;
    AT(0x76a088)=2479; assert(meshes(DK64_ADAPTIVE)==9);
    AT(0x76a088)=2480; assert(meshes(DK64_ADAPTIVE)==6);
    assert(meshes(DK64_ENABLED)==9);
    AT(0x7444ec)=1u<<24; assert(meshes(DK64_ENABLED)==6);
    AT(0x7444ec)=0;
    AT(0x51fff4)=0; assert(meshes(DK64_ENABLED)==6);
    scene(); AT(0x76a0a8)=7; assert(meshes(DK64_ENABLED)==6);
    scene(); node(7)[7]=(950u<<16)|7; assert(meshes(DK64_ENABLED)==8);
    assert(node(7)[7]>>16==950);
    scene(); node(6)[1]=bits(1710.f); assert(meshes(DK64_ENABLED)==8);
    auto sp=&AT(0x260000),actor=&AT(0x270000);
    AT(0x7fc400)=0x80260000; sp[0]=120u<<16;
    sp[1]=actor[31]=bits(2774.f); sp[3]=actor[33]=bits(2361.f);
    sp[17]=0x80270000; sp[18]=1u<<24; sp[21]=bits(550.f*550.f);
    sp[23]=0x80689ea4; sp[24]=0x80689ee4;
    actor[22]=136; actor[74]=0xabcd0000|350u;
    assert(dk64_isles_hub(ram,2)==1 && actor[74]==(0xabcd0000|1200u));
    assert(sp[21]==bits(1200.f*1200.f));
    assert(!dk64_isles_hub(ram,0) && actor[74]==(0xabcd0000|350u));
    sp[26]=0x80260000; assert(!dk64_isles_hub(ram,2) && sp[21]==bits(550.f*550.f));
    sp[26]=0; sp[23]++; assert(!dk64_isles_hub(ram,2)); sp[23]--;
    actor[31]=bits(0.f);
    assert(dk64_isles_hub(ram,1) && actor[74]==(0xabcd0000|350u));
    AT(0x76a088)=2480; assert(!dk64_isles_hub(ram,1));
    assert(dk64_sleep_words[0].address==0x80727ebc && dk64_sleep.patch_count==58);
    AT(0x727ebc)=dk64_sleep_words[0].replacement;
    for (unsigned i=0;i<3;++i) {
        uint32_t regs[3]={}; regs[i]=i ? 0x8072808c : 0x80727ec0;
        assert(!dk64_sleep_tick(ram,sizeof(ram),RMGXR_DK64_US_MD5,0,regs[0],regs[1],regs[2],unexpected,nullptr));
    }
    assert(dk64_sleep_tick(ram,sizeof(ram),"wrong",1,0,0,0,unexpected,nullptr)==RMGXR_CULL_ROM_REFUSED);
    assert(dk64_sleep_tick(ram,sizeof(ram),RMGXR_DK64_US_MD5,1,0,0,0,unexpected,nullptr)==RMGXR_CULL_SIGNATURE_REFUSED);
    // Only add capacity to the existing render lists. Validate the
    // room, restore on load spikes, and leave authored distances intact.
    scene();
    AT(0x76a0a8)=33; AT(0x7f6c28)=2; AT(0x7f6c20)=2; AT(0x76a088)=1000;
    for(unsigned i=0;i<23;++i)assert(meshes(DK64_ADAPTIVE)==6);
    assert(meshes(DK64_ADAPTIVE)==8);
    AT(0x76a088)=1850; assert(meshes(DK64_ADAPTIVE)==8);
    AT(0x76a088)=2150; assert(meshes(DK64_ADAPTIVE)==6);
    AT(0x76a088)=1000;
    for(unsigned i=0;i<50;++i)assert(meshes(DK64_ADAPTIVE)==6);
    assert(!meshes(DK64_OFF));
    for(unsigned i=0;i<10;++i)assert(node(i)[7]>>16==(i==7?900u:600u));
    assert(meshes(DK64_ENABLED)==8);
    AT(0x51fff4)=0; assert(meshes(DK64_ENABLED)==6);
    AT(0x51fff4)=24000; AT(0x7444ec)=1u<<24; assert(meshes(DK64_ENABLED)==6);
    AT(0x7444ec)=0; AT(0x7f6c20)=6; assert(meshes(DK64_ENABLED)==6);
    puts("Isles mesh contention, loaded pickups, hub ownership, pressure and suspended draw guards passed.");
}
