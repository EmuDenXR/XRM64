#ifndef RMGXR_BK_TITLE_H
#define RMGXR_BK_TITLE_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>

/* BK US 1.0 title map. At one VI per frame the automatic demo trigger
 * is reached at ~58.55 s, during the final shots. At three VIs the same
 * contact occurs at 67.43 s. Gate that contact until the next original
 * update is due. Start uses a different trigger. No audio or camera writes. */
enum { BK_TITLE_EXIT=0x001d1600, BK_TITLE_HELD=0x001dff00 };

static unsigned bk_title_marker(const uint32_t *ram,size_t bytes)
{
    /* The cell grid moves during compaction. Resolve (1113,358,-1426)
     * through its live cell instead of assuming a fixed heap address. */
    if (!ram || bytes<0x400000 || ram[0x3835d4/4]!=0x1e ||
        ram[0x381fd0/4]!=16 || ram[0x381fd4/4]!=5 || ram[0x381fd8/4]!=16 ||
        ram[0x36f9f4/4]!=0x8031d09c || ram[0x31d0a8/4]!=0x0c0d2e5a ||
        ram[0x307cdc/4]!=0x240100ff || ram[0x307ce4/4]!=0x12810044 ||
        ram[0x307d50/4]!=0x1454001e || ram[0x2e46bc/4]!=0xe426e8f0) return 0;
    const uint32_t base=ram[0x381fa0/4]-0x80000000U;
    if (!base || (base&3) || base>bytes-16*5*16*12) return 0;
    const uint32_t *cell=ram+base/4+(9+16+6*80)*3;
    if ((cell[0]&31)!=1) return 0;
    uint32_t offset=cell[1]-0x80000000U;
    if (!offset || (offset&3) || offset>bytes-20) return 0;
    const uint32_t *marker=ram+offset/4;
    if (marker[0]!=0x04590166 || marker[1]!=0xfa6e1906) return 0;
    return offset+8;
}

/* Only the collision group byte changes. Group FF never participates in
 * contact tests. Restore the original group on exit and in state copies. */
static void bk_title_restore(unsigned offset,void *data,size_t bytes)
{
    const uint32_t held[]={0x04590166,0xfa6e1906,BK_TITLE_HELD};
    const uint32_t original=BK_TITLE_EXIT;
    if (data && offset>=8 && bytes>=12 && offset<=bytes-4 &&
        !memcmp((char*)data+offset-8,held,sizeof(held)))
        memcpy((char*)data+offset,&original,sizeof(original));
}

static int bk_title_tick(unsigned *owned,uint32_t *ram,size_t bytes,int requested)
{
    const unsigned offset=requested ? bk_title_marker(ram,bytes) : 0;
    float elapsed=0;
    if (offset) memcpy(&elapsed,ram+0x37e8f0/4,4);
    const int valid=offset && elapsed>=0 && elapsed<90 &&
        (ram[offset/4]==BK_TITLE_EXIT || (*owned && ram[offset/4]==BK_TITLE_HELD));
    if (!valid || elapsed>=67.4f) {
        bk_title_restore(*owned,ram,bytes);
        if (valid && *owned && *owned!=offset) bk_title_restore(offset,ram,bytes);
        *owned=0;
        return valid;
    }
    ram[offset/4]=BK_TITLE_HELD;
    *owned=offset;
    return 1;
}
#endif
