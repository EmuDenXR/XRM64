/* DK64 adventure patrol coverage. Synthetic memory, no game files required. */
#include <cassert>
#include <cstdio>
#include <cstring>
#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrDK64Visibility.h"
static uint32_t ram[0x800000/4];
#define AT(a) ram[(a)/4]
static uint32_t f(float v) { uint32_t u; std::memcpy(&u,&v,4); return u; }
static unsigned step(int mode=DK64_ENABLED) { return dk64_field_motion(ram,sizeof ram,mode); }

int main()
{
    const uint32_t native[]={0x00b2001a,0x01f80000,0x01000001,0xaa46050c,0x0e030602,0x5e5e2319};
    auto d=&AT(0x75eb80), t=&AT(0x110000), a=&AT(0x300000);
    std::memcpy(d,native,sizeof native);
    AT(0x76a050)=0x80520000; AT(0x76a054)=0x80540000; AT(0x76a058)=3000;
    AT(0x51fff4)=AT(0x53fff4)=3000*8; AT(0x76a088)=1520;
    AT(0x727a04)=0x9171000e; AT(0x727e50)=0x0c1ca032;
    AT(0x76a0a8)=169; AT(0x755694)=0x80100000; AT(0x7fc924)=0x80200000;
    AT(0x100000)=2u<<16; AT(0x100004)=0x80110000;
    t[4]=0x201; t[6]=0x80300000; t[16]=0xf0f00533;
    /* A deleted slot can still point to the first enemy. */
    auto alias=t+18;
    alias[4]=0x202; alias[6]=t[6]; alias[16]=0xabcd0233;
    a[1]=0x80121000; a[22]=178; a[24]=0x1068377; a[31]=f(630); a[74]=0xff01f4;
    assert(!dk64_field_motion(nullptr,sizeof ram,2));
    assert(!dk64_field_motion(ram,sizeof ram-4,2));
    assert(!step(DK64_OFF) && d[3]==native[3]);
    assert(step()==1 && d[3]==0xaa46130c && a[74]==((255u<<16)|1697));
    assert(t[16]==0xf0f00533 && alias[16]==0xabcd0233 && a[24]==0x1060377);
    alias[16]=0x12fe0733;
    assert(step()==1 && alias[16]==0x12fe0733);
    unsigned last=255;
    a[31]=f(1682);
    for (int i=0;i<24;++i) {
        assert(step()==1);
        unsigned now=a[74]>>16;
        assert(now<=last && last-now<=12);
        last=now;
    }
    assert(!last);
    AT(0x200210)=f(1682);
    assert(step()==1 && (a[74]>>16)==12);
    assert(step(DK64_OFF)==0 && a[74]==0xff01f4 && a[24]==0x1068377);
    assert(!std::memcmp(d,native,sizeof native));
    assert(step()==1);
    t[16]=0x600;
    assert(!step() && a[74]==0xff01f4 && a[24]==0x1068377);
    t[16]=0x500;
    assert(step()==1);
    alias[16]=0x300; /* Shared descriptor with scripted encounter. */
    assert(!step() && d[3]==native[3] && a[74]==0xff01f4);
    alias[16]=0x200;
    a[24]|=0x400;
    assert(!step() && a[74]==0xff01f4);
    a[24]&=~0x400u; t[17]=4;
    assert(!step() && a[74]==0xff01f4);
    t[17]=0; a[22]++;
    assert(!step() && d[3]==native[3]);
    a[22]--; d[2]^=1;
    assert(!step() && d[3]==native[3]);
    d[2]^=1; AT(0x200210)=0x7fc00000;
    assert(!step() && d[3]==native[3]);
    AT(0x200210)=0; AT(0x727a04)^=1;
    assert(!step() && d[3]==native[3]);
    AT(0x727a04)^=1; AT(0x76a058)=176;
    assert(!step()); AT(0x76a058)=3000;
    alias[4]^=4; assert(!step()); alias[4]^=4;
    assert(step()==1);
    AT(0x76a0a8)=34; AT(0x755694)=0x807ffffc;
    assert(!step() && !std::memcmp(d,native,sizeof native));
    float near[8]={};
    for (float& dist:near) dist=800.f*800.f;
    assert(dk64_patrol_radius(near,6,0,1700,20,DK64_ENABLED)==19);
    assert(!dk64_patrol_radius(near,7,0,1700,20,DK64_ENABLED));
    assert(!dk64_patrol_radius(near,5,0,1700,20,DK64_ADAPTIVE));
    assert(!dk64_patrol_radius(near,4,0,2150,20,DK64_ADAPTIVE));
    assert(dk64_patrol_radius(near,4,19,2150,20,DK64_ADAPTIVE)==19);
    assert(!dk64_patrol_radius(near,4,19,2480,20,DK64_ADAPTIVE));
    assert(!dk64_patrol_radius(near,4,19,2800,20,DK64_ENABLED));
    assert(!dk64_patrol_radius(near,4,19,1400,44,DK64_ENABLED));
    near[6]=1950.f*1950.f;
    assert(dk64_patrol_radius(near,7,0,1700,20,DK64_ENABLED)==17);
    assert(dk64_patrol_radius(near,7,19,1700,20,DK64_ENABLED)==19);
    puts("DK64 map, encounter, alias, respawn, opacity, density and draw limits passed.");
}
