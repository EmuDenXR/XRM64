#include <assert.h>
#include <stdio.h>
#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrDK64Visibility.h"
static uint32_t ram[0x800000/4], original[0x800000/4];
#define AT(a) ram[(a)/4]
static void model(unsigned i,unsigned kind) {
    unsigned p=0x100000+i*144,n=0x300000+i*0x40,m=0x400000+i*256;
    AT(p+0x84)=0x6c0001;AT(p+0x88)=i<<16;
    AT(n)=AT(p+0x20)=0x80000000+m;
    AT(n+4)=0x44480000; /* x=800 */
    AT(n+28)=(600u<<16)|i;
    AT(n+36)=kind<<24;
    if(i!=19) AT(n+20)=0x80000000+n+64;
    if(i) AT(n+24)=0x80000000+n-64;
    if(kind==1){AT(m+0xb4)=i; AT(m+0xc0)=600u<<16;}
    else {AT(m+0x4c)=i<<16; AT(m+0x58)=600u<<16;}
}
int main(void){
    AT(0x755318)=3u<<24; AT(0x76a0a8)=7;
    assert(!rmgxr_dk64_title_water_ready(NULL,sizeof(ram)));
    assert(!rmgxr_dk64_title_water_ready(ram,sizeof(ram)-4));
    assert(rmgxr_dk64_title_water_ready(ram,sizeof(ram)));
    assert(!rmgxr_dk64_adventure_ready(ram,sizeof(ram)));
    AT(0x7444ec)=1u<<24; assert(!rmgxr_dk64_title_water_ready(ram,sizeof(ram)));
    AT(0x7444ec)=0; AT(0x76a0a8)=6;
    assert(!rmgxr_dk64_title_water_ready(ram,sizeof(ram)));
    AT(0x76a0a8)=7; AT(0x755318)=6u<<24;
    assert(!rmgxr_dk64_title_water_ready(ram,sizeof(ram)));
    memset(ram,0,sizeof(ram));
    AT(0x76a0a8)=7;AT(0x747e70+94*4)=0x8064826c;AT(0x747d70)=21;
    AT(0x7f6000)=0x80100000;AT(0x7f6c18)=0x80200000;AT(0x7f6c28)=1;
    AT(0x7fc924)=0x80470000;
    AT(0x200000)=1u<<24; AT(0x200014)=0x80300000;
    for(unsigned i=0;i<20;i++)model(i,i<10?1:2);
    AT(0x100000+20*144+124)=0x80500000;AT(0x5000a0)=0x80501000;
    unsigned q=0x501000;
    AT(q)=0x2010001; AT(q+4)=0xa0000;AT(q+8)=0x20;AT(q+12)=1000u<<16;
    AT(q+40)=0x10101;AT(q+44)=0x7005e;AT(q+48)=0x30000;
    memcpy(original,ram,sizeof ram);
    dk64_counts c=dk64_range_tick(ram,sizeof ram,1);
    assert(c.meshes==6 && c.cards==2 && c.cues==1);
    assert(AT(q+12)==(1400u<<16));
    assert(AT(0x30001c)==(1700u<<16));
    assert(AT(0x30001c+640)==((900u<<16)|10));
    for(unsigned j=0;j<3;j++){
        c=dk64_range_tick(ram,sizeof ram,1);assert(c.meshes==6 && c.cards==2 && !c.cues);
    }
    dk64_range_tick(ram,sizeof ram,0);assert(!memcmp(original,ram,sizeof ram));
    AT(0x200000)=0;AT(q+12)=400u<<16;
    dk64_range_tick(ram,sizeof ram,1);assert(AT(q+12)==(400u<<16) && AT(0x30001c)==(600u<<16));
    AT(0x200000)=1u<<24;
    AT(0x300014+19*64)=0x80300000;
    c=dk64_range_tick(ram,sizeof ram,1);assert(!c.meshes && !c.cards);
    AT(0x300014+19*64)=0;
    AT(0x30001c)=0xfffe0000u;AT(0x30001c+64)=0x00000001;
    AT(0x30001c+2*64)=(800u<<16)|2;
    AT(0x300000+3*64)=0x807ffffc;
    AT(0x300000+4*64)=0x80400401;
    AT(0x300000+5*64)=0;
    AT(q+12)=1000u<<16; AT(q+40)=0x10201;
    dk64_range_tick(ram,sizeof ram,1);
    assert(AT(q+12)==(1000u<<16));
    assert(AT(0x30001c)==0xfffe0000u && AT(0x30001c+64)==1);
    assert(AT(0x30001c+128)==((800u<<16)|2));
    for(unsigned k=3;k<6;k++)assert(AT(0x30001c+k*64)==((600u<<16)|k));
    AT(q+40)=0x10101;AT(q+76)=0x80501000;
    dk64_range_tick(ram,sizeof ram,1);assert(AT(q+12)==(1000u<<16));
    memcpy(ram,original,sizeof ram);
    unsigned bad[][2]={{0x7f6000,0x807ffffc},{0x7f6c18,0xffffffff},{0x747d70,4096},{0x7f6c28,0xffffffff},{0x7fc924,0},{0x47021c,0x7fffffff}};
    for(unsigned i=0;i<sizeof(bad)/sizeof(bad[0]);i++){
        unsigned a=bad[i][0];AT(a)=bad[i][1];
        dk64_range_tick(ram,sizeof ram,1);
        assert(AT(a)==bad[i][1]);AT(a)=original[a/4];assert(!memcmp(original,ram,sizeof ram));
    }
    assert(!dk64_range_tick(NULL,sizeof ram,1).cues);
    assert(!dk64_range_tick(ram,0x400000,1).meshes);
    AT(0x76a0a8)=176;
    AT(0x76a050)=0x80520000u; AT(0x76a054)=0x80540000u;
    AT(0x76a058)=5048;
    AT(0x51fff4)=5048u*8;
    assert(!dk64_has_space(ram));
    AT(0x53fff4)=5048u*8;
    assert(dk64_has_space(ram));
    AT(q+12)=1400u<<16;
    assert(dk64_range_tick(ram,sizeof ram,1).cues && AT(q+12)==(3800u<<16));
    assert(!dk64_range_tick(ram,sizeof ram,1).cues);
    AT(0x76a054)=0x80521000u;AT(0x520ff4)=5048*8;
    assert(!dk64_has_space(ram));
    AT(0x76a054)=0x80540000u;
    for(unsigned i=12;i<20;++i)AT(0x100000+i*144+132)=0x390000;
    c=dk64_range_tick(ram,sizeof ram,1);
    assert(c.cards==10 && AT(0x30001c+10*64)>>16==900 && AT(0x30001c+12*64)>>16==3000);
    for(unsigned i=0;i<5;++i) {
        c=dk64_range_tick(ram,sizeof ram,1);
        assert(c.cards==10 && AT(0x30001c+11*64)>>16==900);
    }
    unsigned plants[]={0x39,0x43,0x46,0x3d,5,0x44,0x1df,0x1e7};
    for(unsigned i=12;i<20;++i){
        AT(0x100000+i*144+132)=plants[i-12]<<16;
        AT(0x30001c+i*64)=((i==12?920u:600u)<<16)|i;
        AT(0x300004+i*64)=0x44fa0000; /* x=2000 */
    }
    c=dk64_range_tick(ram,sizeof ram,1);
    assert(c.cards==10);
    for(unsigned i=12;i<20;++i)assert(AT(0x30001c+i*64)==((3000u<<16)|i));
    dk64_range_tick(ram,sizeof ram,0);
    for(unsigned i=12;i<20;++i)assert(AT(0x30001c+i*64)==((600u<<16)|i));
    AT(0x30001c+12*64)=(733u<<16)|12;
    AT(0x300014+19*64)=0x80300000;
    c=dk64_range_tick(ram,sizeof ram,1);
    assert(!c.cards && AT(0x30001c+19*64)==((600u<<16)|19));
    AT(0x300014+19*64)=0;
    c=dk64_range_tick(ram,sizeof ram,1);
    assert(c.cards==9 && AT(0x30001c+12*64)==((733u<<16)|12));
    AT(0x30001c+12*64)=(600u<<16)|12;
    dk64_range_tick(ram,sizeof ram,1);
    AT(0x76a058)=3000;
    c=dk64_range_tick(ram,sizeof ram,1);
    assert(c.cards==2 && AT(0x30001c+12*64)>>16==600);
    assert(AT(q+12)==(1400u<<16));
    assert(dk64_range_tick(ram,sizeof ram,0).cues && AT(q+12)==(1000u<<16));
    /* Atlas uses only the verified normal pair. Deliberately put generic
     * sprites first to check that they keep their two existing slots. */
    AT(0x76a0a8)=7; AT(0x76a088)=1000;
    AT(0x51fff4)=AT(0x53fff4)=3000u*8;
    for(unsigned i=12;i<20;++i)AT(0x300004+i*64)=0x447a0000; /* 1000 */
    assert(!dk64_has_space(ram) && dk64_buffer_pair(ram,3000u));
    c=dk64_range_tick(ram,sizeof ram,1);
    assert(c.cards==10 && AT(q+12)==(1400u<<16));
    for(unsigned i=12;i<20;++i)assert(AT(0x30001c+i*64)==(((2560u)<<16)|i));
    AT(0x76a088)=2220;
    c=dk64_range_tick(ram,sizeof ram,1);assert(c.cards==10);
    AT(0x76a088)=2480;
    c=dk64_range_tick(ram,sizeof ram,1);assert(c.cards==2);
    AT(0x76a088)=2220;
    c=dk64_range_tick(ram,sizeof ram,1);assert(c.cards==2);
    AT(0x76a088)=1000;
    AT(0x51fff4)=2048u;
    assert(dk64_range_tick(ram,sizeof ram,1).cards==2);
    AT(0x51fff4)=24000u;
    AT(0x300014+19*64)=0x80300000;
    assert(!dk64_range_tick(ram,sizeof ram,1).cards);
    assert(AT(0x30001c+12*64)==((600u<<16)|12));
    AT(0x300014+19*64)=0;
    for(unsigned m=0;m<216;++m) {
        AT(0x76a0a8)=m;
        int target=(m==7||m==12||m==15||m==34||m==38||m==99||m==134||m==135||m==164||m==168||m==169);
        c=dk64_range_tick(ram,sizeof ram,1);
        assert(c.cards==(target?10:2));
        dk64_range_tick(ram,sizeof ram,0);
        for(unsigned i=10;i<20;++i) assert(AT(0x30001c+i*64)==((600u<<16)|i));
    }
    /* 24 out of 26 ground sprites compete at 2000 units, no general
     * slots involved. Tight budgets, markers and rollback are independent. */
    memcpy(original,ram,sizeof ram);
    AT(0x76a0a8)=38;AT(0x747d70)=26;
    for(unsigned i=0;i<26;++i){
        model(i,2);
        AT(0x100000+i*144+132)=(i==0?0x4cu:i==1?0x1e2u:0x39u)<<16;
        AT(0x300004+i*64)=0x44fa0000;
    }
    AT(0x300014+19*64)=0x80300000+20*64;
    AT(0x300014+25*64)=0;
    AT(0x76a088)=2070;
    assert(dk64_range_tick(ram,sizeof ram,1).cards==2);
    assert(AT(0x30001c)>>16==2560 && AT(0x30001c+64)>>16==2560);
    AT(0x76a088)=2150;
    assert(dk64_range_tick(ram,sizeof ram,1).cards==2);
    AT(0x76a088)=1100;
    assert(dk64_range_tick(ram,sizeof ram,1).cards==24);
    AT(0x76a088)=2479;
    assert(dk64_range_tick(ram,sizeof ram,1).cards==24);
    AT(0x76a088)=2480;
    assert(!dk64_range_tick(ram,sizeof ram,1).cards);
    /* Under the exact same pressure the explicit policy must not throttle.
     * Returning to Adaptive or losing a validated pair must roll back. */
    assert(dk64_range_tick(ram,sizeof ram,DK64_ENABLED).cards==26);
    assert(dk64_range_tick(ram,sizeof ram,DK64_ADAPTIVE).cards==0);
    AT(0x76a088)=0;
    assert(dk64_range_tick(ram,sizeof ram,DK64_ENABLED).cards==26);
    AT(0x51fff4)=0;
    assert(!dk64_range_tick(ram,sizeof ram,DK64_ENABLED).cards);
    AT(0x51fff4)=24000;
    AT(0x30001c)=(1152u<<16);
    AT(0x30001c+64)=(1153u<<16)|1;
    AT(0x30001c+128)=(1152u<<16)|2;
    AT(0x30001c+192)=(1153u<<16)|3;
    dk64_range_tick(ram,sizeof ram,0);
    assert(AT(0x30001c)>>16==1152 && AT(0x30001c+64)>>16==1153);
    for(unsigned i=2;i<26;++i)assert(AT(0x30001c+i*64)==((600u<<16)|i));
    AT(0x30001c)=600u<<16; AT(0x30001c+64)=(600u<<16)|1;
    AT(0x76a0a8)=176;AT(0x76a058)=5048;AT(0x51fff4)=AT(0x53fff4)=5048*8;
    AT(0x100000+2*144+132)=0x56u<<16;
    assert(dk64_range_tick(ram,sizeof ram,1).cards==25);
    assert(AT(0x30001c)>>16==3000 && AT(0x30001c+64)>>16==3000);
    assert(AT(0x30001c+128)>>16==600);
    dk64_range_tick(ram,sizeof ram,0);
    for(unsigned i=0;i<26;++i)assert(AT(0x30001c+i*64)==((600u<<16)|i));
    memcpy(ram,original,sizeof ram);
    puts("PASS Canopy limits, new types, Atlas migration, pressure, underwater exclusion");
    AT(0x76a0a8)=38;
    AT(0x30001c+12*64)=(888u<<16)|12;
    dk64_range_tick(ram,sizeof ram,1);
    assert(AT(0x30001c+12*64)==((888u<<16)|12));
    dk64_range_tick(ram,sizeof ram,0);
    AT(0x76a0a8)=176;
    puts("PASS Atlas map filters, pressure thresholds, native capacity, foreign fields and rollback");
    AT(0x7fc400)=0x80480000;
    unsigned sp=0x480000;
    AT(sp)=118<<16;AT(sp+84)=0x4893b480;
    AT(sp+92)=0x80689f80;AT(sp+96)=0x80689fec;
    AT(sp+104)=0x80480000;
    assert(!dk64_training(ram,1) && AT(sp+84)==0x4893b480);
    AT(sp+104)=0;
    AT(sp+92)++;
    assert(!dk64_training(ram,1));
    AT(sp+92)--;
    unsigned actor=0x490000;
    AT(sp+84)=0x49306440;AT(sp+68)=0x80490000;AT(sp+72)=1u<<24;
    AT(actor+88)=134;AT(actor+296)=0xca7e0000u|500;
    assert(dk64_training(ram,1)==1 && AT(sp+84)==0x4b095440);
    assert(AT(actor+296)==(0xca7e0000u|3000));
    assert(dk64_training(ram,1)==1 && AT(actor+296)==(0xca7e0000u|3000));
    assert(!dk64_training(ram,0) && AT(actor+296)==(0xca7e0000u|500));
    AT(actor+88)=133;
    assert(dk64_training(ram,1)==1 && AT(actor+296)==(0xca7e0000u|500));
    AT(actor+88)=134;AT(sp+72)=0;
    assert(dk64_training(ram,1)==1 && AT(actor+296)==(0xca7e0000u|500));
    AT(sp+72)=1u<<24;AT(actor+296)=0x1234ffff;
    assert(dk64_training(ram,1)==1 && AT(actor+296)==0x1234ffff);
    AT(sp+68)=0x807ffffc;
    assert(dk64_training(ram,1)==1);
    AT(sp+68)=0x80490000; AT(actor+296)=500;
    AT(0x76a0a8)=7;
    assert(!dk64_training(ram,1) && AT(actor+296)==500);
    AT(0x76a0a8)=176;
    assert(!dk64_training(ram,0) && AT(sp+84)==0x4893b480);
    AT(sp)=53<<16;
    assert(!dk64_training(ram,1));
    assert(dk64_mode("2")==2 && dk64_mode("1")==1 && dk64_mode("0")==0);
    assert(!dk64_mode("1x") && !dk64_mode(NULL) && !dk64_mode("12") && !dk64_mode(""));
    AT(0x76a058)=5048; AT(0x51fff4)=AT(0x53fff4)=5048*8;
    AT(0x76a088)=3300;
    AT(actor+88)=69;AT(actor+296)=0xdead0000u|500;
    AT(sp+72)=1u<<24;AT(sp+4)=AT(actor+124)=0x44000000;
    AT(sp+12)=AT(actor+132)=0x45000000;
    assert(dk64_vines(ram,1)==1 && AT(sp+84)==0x4b095440);
    assert(AT(actor+296)==(0xdead0000u|3000));
    AT(0x76a088)=4300;assert(dk64_vines(ram,1)==1);
    AT(0x76a088)=4400;assert(!dk64_vines(ram,1));
    assert(AT(actor+296)==(0xdead0000u|500) && AT(sp+84)==0x4893b480);
    assert(dk64_vines(ram,2)==1 && AT(actor+296)==(0xdead0000u|3000));
    assert(!dk64_vines(ram,0) && AT(actor+296)==(0xdead0000u|500));
    AT(sp+104)=0x80480000;
    assert(!dk64_vines(ram,2) && AT(sp+84)==0x4893b480);
    AT(sp+104)=0;AT(sp+72)=0;
    assert(dk64_vines(ram,2)==1 && AT(actor+296)==(0xdead0000u|500));
    AT(sp+72)=1u<<24; AT(actor+124)=0;
    assert(dk64_vines(ram,2)==1 && AT(actor+296)==(0xdead0000u|500));
    AT(actor+124)=AT(sp+4);AT(actor+88)=134;
    assert(dk64_vines(ram,2)==1 && AT(actor+296)==(0xdead0000u|500));
    AT(actor+88)=69;AT(actor+296)=777;
    assert(dk64_vines(ram,2)==1 && AT(actor+296)==777);
    AT(actor+296)=500;AT(0x51fff4)=0;
    assert(!dk64_vines(ram,2) && AT(sp+84)==0x4893b480);
    AT(0x76a058)=3000;AT(0x51fff4)=AT(0x53fff4)=24000;
    AT(0x76a0a8)=7;
    assert(!dk64_vines(ram,1));
    assert(dk64_vines(ram,2)==1 && AT(sp+84)==0x49afc800 && AT(actor+296)==1200);
    assert(!dk64_vines(ram,0) && AT(actor+296)==500);
    AT(0x76a0a8)=34;
    assert(!dk64_vines(ram,2) && AT(sp+84)==0x4893b480 && AT(actor+296)==500);
    puts("PASS vine ownership, stale actors, cycles, rollback, modes, map limits and buffer gates");
    puts("PASS stale buffers, two budgets, reversible barrel range and spawner guards");
    puts("PASS bounds, budget, signatures, original distances, restore, cycles, disabled and hidden cases");
}
