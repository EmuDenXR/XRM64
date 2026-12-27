#ifndef RMGXR_TOOIE_TASK_H
#define RMGXR_TOOIE_TASK_H

#include <stdint.h>
#include <stddef.h>

/* US 1.0. Read the resident graphics OSTask, not the next list's cursor.
 * The game uses two adjacent 3800-command allocations, each preceded by
 * a 16-byte header. Verify both links before trusting capacity. */
static int rmgxr_tooie_task(const uint32_t *ram, size_t bytes, uint32_t *used)
{
    const uint32_t size=3800U*8U;
    uint32_t a,b,list,len;
    if (!ram || !used || bytes<0x7bcd8U || ram[0x3f3f0U/4]!=1U) return 0;
    a=ram[0x7bcd0U/4];
    b=ram[0x7bcd4U/4];
    list=ram[0x3f420U/4];
    len=ram[0x3f424U/4];
    if (a<0x80000010U || a>=0x80800000U || (a&15U) ||
        b!=a+size+16U || b>0x80800000U-size ||
        bytes < b-0x80000000U+size ||
        (list!=a && list!=b) || !len || len>size || (len&7U)) return 0;
    if (ram[(a-0x8000000cU)/4]!=b-16U ||
        ram[(b-0x8000000cU)/4]!=b+size) return 0;
    *used=len/8U;
    return 1;
}

#endif
