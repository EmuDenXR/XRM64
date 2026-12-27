#include <cassert>
#include <cstdio>
#include <cstdint>
#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrKazooieLoad.h"

static uint32_t ram[0x400000/4];
static uint32_t *slot(unsigned i){return ram+0x283008/4+i*6;}
static unsigned load(){return bk_display_list_load(ram,sizeof(ram));}
static void task(unsigned i,uint32_t begin,unsigned n){
    auto *t=slot(i);
    t[0]=1; t[2]=begin;t[3]=begin+n*8;
    auto *end=ram+(t[3]-0x80000000U)/4;
    end[-4]=0xe9000000U;
    end[-2]=0xb8000000U;
}
int main(){
    assert(load()==0);
    const uint32_t a=ram[0x276580/4]=0x80090000;
    const uint32_t b=ram[0x276584/4]=0x800a0000;
    ram[0x2831e8/4]=1;
    task(0,a,480);
    task(19,b,635);
    task(18,a,2900);
    assert(load()==635);
    assert(!bk_display_list_load(ram,0x2831e8));
    slot(19)[0]=0; // audio
    assert(load()==480);
    slot(19)[0]=1;
    slot(0)[3]+=8; // interrupted write
    assert(load()==635);
    slot(0)[3]=a+8*(BK_DL_COMMANDS+1);
    assert(load()==BK_DL_COMMANDS);
    slot(0)[3]=0xfffffff8;
    assert(load()==BK_DL_COMMANDS);
    ram[0x276580/4]=0x803fff00;
    assert(!load());
    ram[0x276580/4]=a;
    ram[0x2831e8/4]=20;
    assert(!load());
    std::puts("BK display list budget PASS: wrap, stale slots, audio, bounds, saturation");
}
