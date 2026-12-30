#ifndef RMGXR_BT_DEMO_H
#define RMGXR_BT_DEMO_H
#include "RmgXrBKDialogue.h"

/* Two post-intro sequences have count-based speech and player logic.
 * Do not shorten any line, including a line advanced with a button.
 * The caller still requires an actual two-VI wait and HLE list. */
static inline int bt_paired_speech(const uint32_t *ram,size_t bytes)
{
    if (!ram || bytes<0x400000U || ram[0x127630/4]!=3 || ram[0x127640/4]) return 0;
    const unsigned id=ram[0x128a10/4]&65535U;
    switch (ram[0x132dc0/4]) {
    case 0x200af:
        return id==0x15be || id==0x1638 || (id>=0x15c6 && id<=0x15c9) ||
               id==0xcdd || id==0xcdf;
    case 0x20141:
        return id==0x1622 || id==0x1624;
    default: return 0;
    }
}

/* Always exclude recorded input, including transitions with high flags set. */
static inline int bt_recording(const uint32_t *ram,size_t bytes)
{
    return ram && bytes>=0x400000U && (ram[0x127630/4]&0xffffU)==5U;
}

/* The native submit returns to 0x800a78f0. Tail-call the original
 * housekeeping routine there, except after a fresh one-VI submit.
 * In that case wait once more and return to the original argument
 * loads at 0x800a78e4. Both blocking calls keep return addresses in
 * native code, even if a state load or live toggle removes the hook.
 *
 * The original branch delay slot saves the sign-extended skip flag in
 * the unused word at sp+0x10. 0x40000000 uniquely marks the second pass.
 * Account for both waits in the elapsed halfword used by fades. Never
 * pair after a stall, which already used the whole two-VI budget. */
enum { BT_DEMO_CODE=0x2e010, BT_DEMO_MARK=0xa78a0, BT_DEMO_CALL=0xa78f0 };
static const uint32_t bt_demo_code[]={
    0x3c098008,0x952a8f64,0x15000007,0x3c0b4000, /* elapsed, check marker */
    0x254cffff,0x15800007,0xafab0010,            /* only elapsed == 1 */
    0x3c1f800a,0x08005504,0x37ff78e4,            /* wait -> reload list */
    0x150b0002,0x254a0001,0xa52a8f64,            /* retire second pass */
    0x0800561e,0                                 /* native tail call */
};
static const uint32_t bt_demo_call[]={0x0c00b804,0x8fa80010};
static const uint32_t bt_demo_return[]={0x0c00561e,0};

/* Sample a one-VI deadline at the two wait-loop polls only. Keep the
 * original VI manager word readable and writable by the game. It may
 * switch to a native one-VI wait during a single line of dialogue. */
static const unsigned bt_wait_poll[]={0x15204,0x15244};
static const uint32_t bt_wait_get=0x0c005461,bt_wait_one=0x24020001;

static inline int bt_wait_matches(const uint32_t *ram,int owned)
{
    const uint32_t poll=owned ? bt_wait_one : bt_wait_get;
    return ram[bt_wait_poll[0]/4]==poll && ram[bt_wait_poll[1]/4]==poll &&
        !ram[0x15208/4] && !ram[0x15248/4] && ram[0x15220/4]==0x0058c823 &&
        ram[0x15260/4]==0x004a5823;
}

static inline void bt_demo_restore(int owned,void *data,size_t bytes,
                                   bk_invalidate_fn invalidate,void *cpu)
{
    if (!owned || !data || bytes<0x400000U) return;
    char *p=(char*)data;
    for (unsigned i=0;i<2;++i) {
        char *poll=p+bt_wait_poll[i];
        if (!memcmp(poll,&bt_wait_one,4)) {
            memcpy(poll,&bt_wait_get,4);
            if (invalidate) invalidate(cpu,0x80000000U+bt_wait_poll[i],4);
        }
    }
    const uint32_t mark=0xafb80010;
    if (!memcmp(p+BT_DEMO_MARK,&mark,4)) {
        memset(p+BT_DEMO_MARK,0,4);
        if (invalidate) invalidate(cpu,0x80000000U+BT_DEMO_MARK,4);
    }
    for (unsigned i=0;i<2;++i) {
        char *slot=p+BT_DEMO_CALL+4*i;
        if (!memcmp(slot,bt_demo_call+i,4)) {
            memcpy(slot,bt_demo_return+i,4);
            if (invalidate) invalidate(cpu,0x80000000U+BT_DEMO_CALL+4*i,4);
        }
    }
    for (unsigned i=0;i<sizeof(bt_demo_code)/4;++i) {
        char *slot=p+BT_DEMO_CODE+4*i;
        if (!memcmp(slot,bt_demo_code+i,4)) memset(slot,0,4);
    }
    if (invalidate) invalidate(cpu,0x80000000U+BT_DEMO_CODE,sizeof(bt_demo_code));
}

static inline int bt_demo_tick(uint32_t *ram,size_t bytes,int enable,int *owned,
                               bk_invalidate_fn invalidate,void *cpu)
{
    static const uint32_t empty[sizeof(bt_demo_code)/4]={0};
    static const uint32_t setup[]={0x87187634,0x3c198012,0x17000014};
    static const uint32_t submit[]={0x8fa4001c,0x0c00689c,0x8fa50018};
    if (!owned) return 0;
    if (!enable || !invalidate || !bt_paired_speech(ram,bytes) ||
        !bt_wait_matches(ram,*owned) ||
        ram[0x2dffc/4]!=0x03e00008 || ram[0x2e000/4]!=0x27bd0048 ||
        ram[0x2e070/4]!=0x3c0e8004 || ram[0xa7840/4]!=0x27bdffe0 ||
        memcmp(ram+0xa7894/4,setup,sizeof(setup)) ||
        ram[0xa78a8/4]!=0x0c005504 || ram[0xa78ac/4]!=0xafb90018 ||
        ram[0x15418/4]!=0x0c00546f || ram[0x1a270/4]!=0x27bdffe8 ||
        ram[0x15878/4]!=0x3c038008 || ram[0xa78f8/4]!=0x0c03918a ||
        memcmp(ram+0xa78e4/4,submit,sizeof(submit)) ||
        ram[BT_DEMO_MARK/4]!=(*owned ? 0xafb80010U : 0U) ||
        memcmp(ram+BT_DEMO_CALL/4,*owned ? bt_demo_call : bt_demo_return,sizeof(bt_demo_call)) ||
        memcmp(ram+BT_DEMO_CODE/4,*owned ? bt_demo_code : empty,sizeof(bt_demo_code))) {
        bt_demo_restore(*owned,ram,bytes,invalidate,cpu);
        *owned=0;
        return 0;
    }
    if (!*owned) {
        for (unsigned i=0;i<2;++i) {
            ram[bt_wait_poll[i]/4]=bt_wait_one;
            invalidate(cpu,0x80000000U+bt_wait_poll[i],4);
        }
        memcpy(ram+BT_DEMO_CODE/4,bt_demo_code,sizeof(bt_demo_code));
        ram[BT_DEMO_MARK/4]=0xafb80010;
        memcpy(ram+BT_DEMO_CALL/4,bt_demo_call,sizeof(bt_demo_call));
        invalidate(cpu,0x80000000U+BT_DEMO_CODE,sizeof(bt_demo_code));
        invalidate(cpu,0x80000000U+BT_DEMO_MARK,BT_DEMO_CALL+8-BT_DEMO_MARK);
        *owned=1;
    }
    return 1;
}
#endif
