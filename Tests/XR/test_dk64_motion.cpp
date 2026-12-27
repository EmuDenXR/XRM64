/* DK Isles patrol regression. No game assets needed. */
#include <cassert>
#include <cstdio>
#include <cstring>
#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrDK64Visibility.h"
static uint32_t ram[0x800000/4];
#define AT(a) ram[(a)/4]
static uint32_t f(float v) { uint32_t u; std::memcpy(&u,&v,4); return u; }
static int step(int enable=1) { return dk64_isles_motion(ram,sizeof(ram),enable); }

int main()
{
    const uint32_t type0[]={0x00b2001a,0x01f80000,0x01000001,0xaa46050c,0x0e030602,0x5e5e2319};
    const uint32_t type5[]={0x00b7001c,0x02500000,0,0xaa460508,0x08020a0a,0x5e5e0100};
    auto d=&AT(0x75eb80);
    std::memcpy(d,type0,sizeof(type0));
    std::memcpy(d+30,type5,sizeof(type5));
    AT(0x76a0a8)=34; AT(0x755694)=0x80100000;
    AT(0x100000)=16u<<16; AT(0x100004)=0x80110000;
    AT(0x7fc924)=0x80200000;
    auto table=&AT(0x110000);
    for (unsigned i=0;i<16;++i) {
        auto sp=table+18*i;
        unsigned t=i<3 ? 0u : i>=7 && i<10 ? 5u : 59u;
        sp[17]=t<<24;
        sp[16]=0xf0f00533u;
        sp[6]=0x80300000u+512*i;
        auto a=dk64_view(ram,sp[6],0x12c);
        a[1]=0x80121000;
        a[22]=178+t;
        a[24]=0x1068377u;
        a[31]=f(630.f); a[74]=0xff01f4u;
    }
    auto a=&AT(0x300000), other=a+7*128;
    assert(!dk64_isles_motion(nullptr,sizeof(ram),1));
    assert(!dk64_isles_motion(ram,sizeof(ram)-4,1));
    d[34]^=1; assert(!step() && d[3]==type0[3]); d[34]^=1;
    AT(0x100000)=15u<<16; assert(!step()); AT(0x100000)=16u<<16;
    table[18*4+17]=0; assert(!step()); table[18*4+17]=59u<<24;
    AT(0x200210)=0x7fc00000; assert(!step()); AT(0x200210)=0;
    assert(step()==1 && !step());
    assert(d[3]==0xaa46140c && d[33]==0xaa461408);
    assert(a[74]==((255u<<16)|1699) && other[74]==a[74]);
    assert(a[24]==0x1060377u && table[16]==0xf0f00533u);
    assert(a[3*128+74]==0xff01f4u);
    unsigned prev=255;
    for (unsigned dist=1200;dist<=1680;++dist) {
        a[31]=f(float(dist)); assert(!step());
        unsigned alpha=a[74]>>16;
        assert(alpha<=prev && prev-alpha<=1);
        prev=alpha;
    }
    assert(!prev);
    AT(0x200210)=f(1680.f);
    assert(!step() && (a[74]>>16)==255);
    table[16]=0xf0f00633u;
    assert(!step() && a[74]==0xff01f4 && a[24]==0x1068377u);
    assert(step(0)==-1 && !step(0) && other[74]==0xff01f4);
    assert(!memcmp(d,type0,sizeof(type0)) && !memcmp(d+30,type5,sizeof(type5)));
    table[16]=0xf0f00533u;
    a[24]|=0x400; other[22]=17;
    table[6+18]=0x807ffffc;
    a[2*128+74]=0xff01f5u;
    assert(step()==1 && a[74]==0xff01f4 && other[74]==0xff01f4 && a[2*128+74]==0xff01f5);
    AT(0x76a0a8)=7; AT(0x755694)=0xffffffff;
    assert(step()==-1 && d[3]==type0[3] && d[33]==type5[3] && !step());
    puts("DK Isles patrol activation, fade, stale state and map guards passed.");
}
