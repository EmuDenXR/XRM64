#ifndef RMGXR_BK_GEOMETRY_H
#define RMGXR_BK_GEOMETRY_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>

/* Shared fixed-point helpers for paired dialogue draws. */
static int32_t bk_component(const uint32_t *m,unsigned i)
{
    const unsigned shift=(1U-(i&1U))*16U;
    return (int32_t)((m[i/2]>>shift)<<16 | ((m[8+i/2]>>shift)&65535U));
}

/* Require small changes in the same affine transform. Do not average
 * perspective, cuts, teleports, sign flips or unrelated model slots. */
static int bk_half_pose(uint32_t *dst,const uint32_t *a,const uint32_t *b)
{
    uint32_t tmp[16]={0};
    for (unsigned i=0;i<16;i++) {
        const int32_t x=bk_component(a,i),y=bk_component(b,i);
        const int64_t delta=(int64_t)y-x;
        const int limit=i<12 ? 16384 : 96*65536;
        if (delta>limit || delta < -limit) return 0;
        if ((i&3)==3 && (delta || x!=(i==15 ? 65536 : 0))) return 0;
        const uint32_t mid=(uint32_t)(x+delta/2);
        const unsigned shift=(1U-(i&1U))*16U;
        tmp[i/2]|=(mid>>16)<<shift;
        tmp[8+i/2]|=(mid&65535U)<<shift;
    }
    memcpy(dst,tmp,sizeof(tmp));
    return 1;
}
#endif
