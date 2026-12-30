#ifndef RMGXR_BK_DIALOGUE_H
#define RMGXR_BK_DIALOGUE_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* BK US 1.0, offline only. The engine advances the camera and world with
 * elapsed time, but the text state machine also counts calls. Gate only the
 * dialogue update. The drawing pass, audio tasks and game delta are untouched.
 * Offsets are physical byte offsets in the core's host-word RDRAM. */
typedef struct { unsigned period, phase; } rmgxr_bk_dialogue;
typedef void (*bk_invalidate_fn)(void *,uint32_t,size_t);
typedef struct { uint32_t offset, original, active; } bk_dialogue_word;
static const bk_dialogue_word bk_dialogue_code[]={
    /* Replace a no-op and the next JAL with a load and a call to the same
     * stub. It branches to the update or falls through to the adjacent
     * return. Both destinations are fixed, even for corrupt guest data. */
    {0x335074,0x0c0c6d97,0x3c088034},
    {0x335078,0,0x8d08dc64},
    {0x33507c,0x0c0c434b,0x0c0c6d97},
    {0x335080,0,0},
    {0x31b65c,0x03e00008,0x1500d5b3},
    {0x31b660,0,0},
    {0x31b664,0x03e00008,0x03e00008},
    {0x31b668,0,0},
    {0x310d2c,0x3c088038,0x3c088038},
    {0x310d30,0x25082e20,0x25082e20},
    /* Supply the widget with its own integer VI step and seconds. Keep
     * the null check, argument setup and both controller paths intact. */
    {0x316ef4,0x27bdff90,0x27bdff90},
    {0x316f00,0x0c0cf764,0x3c028034},
    {0x316f04,0x00808025,0x8c42dc68},
    {0x316f08,0x1200035c,0x1080035c},
    {0x316f0c,0xafa20048,0xafa20048},
    {0x316f10,0x8e0e01a4,0x8c8e01a4},
    {0x316f14,0x27a50058,0x27a50058},
    {0x316f18,0x00002025,0x00808025},
    {0x316f3c,0x0c0cf767,0x3c018034},
    {0x316f40,0,0xc420dc6c},
    {0x316f4c,0x0c09396a,0x0c09396a},
    {0x316f50,0x27a50058,0x00002025},
    {0x316f60,0x0c0cf76e,0x3c018034},
    {0x316f64,0,0xc420dc6c},
    /* Three verified alignment words between resident functions. */
    {0x33dc5c,0x03e00008,0x03e00008},
    {0x33dc60,0x46001006,0x46001006},
    {0x33dc70,0x3c018038,0x3c018038}
};
enum { BK_GATE=0x33dc64/4, BK_STEP=0x33dc68/4, BK_SECONDS=0x33dc6c/4,
       BK_CLOCK_WORDS=sizeof(bk_dialogue_code)/sizeof(bk_dialogue_code[0]) };

static uint32_t bk_seconds(unsigned period)
{
    float seconds=(float)period/60.0f;
    uint32_t word;
    memcpy(&word,&seconds,sizeof(word));
    return word;
}

/* Restore only owned words. State serialization may supply an unaligned
 * byte buffer. Never invalidate live code when cleaning a snapshot. */
static void bk_dialogue_restore(const rmgxr_bk_dialogue *d,void *data,size_t bytes,
                                bk_invalidate_fn invalidate,void *cpu)
{
    unsigned i;
    char *ram=(char*)data;
    uint32_t word;
    if (!d->period || !ram || bytes<0x400000) return;
    for (i=0;i<BK_CLOCK_WORDS;++i) {
        const bk_dialogue_word *p=bk_dialogue_code+i;
        if (p->original==p->active) continue;
        memcpy(&word,ram+p->offset,4);
        if (word!=p->active) continue;
        memcpy(ram+p->offset,&p->original,4);
        if (invalidate) invalidate(cpu,0x80000000U+p->offset,4);
    }
    for (i=BK_GATE;i<=BK_SECONDS;++i) {
        memcpy(&word,ram+i*4,4);
        if (i==BK_GATE ? word<=1 : word==(i==BK_STEP ? d->period : bk_seconds(d->period)))
            memset(ram+i*4,0,4);
    }
}

static int bk_box_moving(const uint32_t *ram,size_t bytes,unsigned slot)
{
    const uint32_t box=ram[slot/4]-0x80000000U;
    if ((box&3) || box>bytes-0x1a8) return 0;
    const unsigned state=(ram[(box+0x134)/4]>>16)&255U;
    /* Opening and closing use the engine's real delta. A parked second
     * portrait can stay in state 6 while the other speaker is typing. */
    return (state==5 || state==6) && (ram[(box+0x1a4)/4]&0x10000U);
}

/* Called once per VI. Change code only on entry/exit, never per letter. */
static int bk_dialogue_tick(rmgxr_bk_dialogue *d,uint32_t *ram,size_t bytes,unsigned period,
                            bk_invalidate_fn invalidate,void *cpu)
{
    unsigned i;
    if (!ram || bytes<0x400000 || !invalidate || (period!=2 && period!=3)) goto stop;
    for (i=0;i<BK_CLOCK_WORDS;++i) {
        const bk_dialogue_word *p=bk_dialogue_code+i;
        if (ram[p->offset/4]!=(d->period ? p->active : p->original)) goto stop;
    }
    if (ram[BK_GATE]>(d->period!=0) || ram[BK_STEP]!=d->period ||
        ram[BK_SECONDS]!=bk_seconds(d->period)) goto stop;
    if (!d->period) {
        for (i=0;i<BK_CLOCK_WORDS;++i) {
            const bk_dialogue_word *p=bk_dialogue_code+i;
            if (p->active==p->original) continue;
            ram[p->offset/4]=p->active;
            invalidate(cpu,0x80000000U+p->offset,4);
        }
    }
    if (period!=d->period) d->phase=0;
    d->period=period;
    ram[BK_GATE]=!d->phase || bk_box_moving(ram,bytes,0x382f3c) || bk_box_moving(ram,bytes,0x382f40);
    ram[BK_STEP]=period;
    ram[BK_SECONDS]=bk_seconds(period);
    d->phase=(d->phase+1)%period;
    return 1;
stop:
    bk_dialogue_restore(d,ram,bytes,invalidate,cpu);
    d->period=d->phase=0;
    return 0;
}
#endif
