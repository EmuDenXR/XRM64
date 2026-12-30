#ifndef RMGXR_TOOIE_CYCLES_H
#define RMGXR_TOOIE_CYCLES_H

/* A normal branch includes the instruction and its delay slot. Count
 * both before rounding so short branches no longer cost two unscaled
 * ticks, and a nonempty basic block always advances the guest timer. */
static inline int rmgxr_tooie_block_ticks(int preceding)
{
    return (preceding + 2 + 7) >> 3;
}

int rmgxr_tooie_fixed_60(void);
#endif
