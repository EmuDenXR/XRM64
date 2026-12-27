#ifndef RMGXR_KAZOOIE_LOAD_H
#define RMGXR_KAZOOIE_LOAD_H
#include <stddef.h>
#include <stdint.h>

/* USA 1.0 only. Graphics cache owns two 29,600-byte display-list stacks.
 * The task ring interleaves audio and graphics and wraps at twenty entries.
 * Read the latest complete F3DEX task per stack, not stale history at the
 * same address or the CPU's current write cursor. Returns zero when there
 * is no complete evidence and a saturated count for capacity violations. */
enum { BK_DL_COMMANDS=3700 };
static unsigned bk_display_list_load(const uint32_t *ram,size_t bytes)
{
    unsigned index,checked,seen=0,peak=0;
    uint32_t stack[2];
    if(!ram || bytes<0x2831ecU)return 0;
    index=ram[0x2831e8U/4U];
    if(index>=20)return 0;
    stack[0]=ram[0x276580U/4U];
    stack[1]=ram[0x276584U/4U];
    if(stack[0]==stack[1])return 0;
    for(checked=0;checked<2;++checked){
        uint32_t addr=stack[checked];
        if(addr<0x80000000U || addr>0x80400000U-BK_DL_COMMANDS*8U ||
           (addr&7U) || addr-0x80000000U+BK_DL_COMMANDS*8U>bytes)return 0;
    }
    for(checked=0;checked<20 && seen!=3U;++checked){
        const uint32_t *task;
        unsigned bit,used;
        const uint32_t *end;
        index=index==0?19:index-1;
        task=ram+0x283008U/4U+6U*index;
        if(task[0]!=1U)continue;
        bit=task[2]==stack[0]?1U:task[2]==stack[1]?2U:0U;
        if(!bit || (seen&bit))continue;
        seen|=bit;
        if(task[3]<task[2] || (task[3]&7U))continue;
        used=(task[3]-task[2])/8U;
        if(used>=BK_DL_COMMANDS)return BK_DL_COMMANDS;
        if(used<2)continue;
        end=ram+(task[3]-0x80000000U)/4U;
        if(end[-4]!=0xe9000000U || end[-3] || end[-2]!=0xb8000000U || end[-1])continue;
        if(used>peak)peak=used;
    }
    return peak;
}
#endif
