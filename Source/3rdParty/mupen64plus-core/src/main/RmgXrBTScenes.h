#ifndef RMGXR_BT_SCENES_H
#define RMGXR_BT_SCENES_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* Tooie US 1.0. The title, file selection and twelve opening story
 * rooms advance their camera on elapsed VIs even while text is visible.
 * Phase 5 recordings keep the native wait and draw path.
 * The caller checks the game, scheduler
 * signature, original three-VI wait and adaptive budget. */
static unsigned bt_scene_wait(const uint32_t *ram,size_t bytes)
{
    if (!ram || bytes<0x400000U || ram[0x127630U/4]!=3U) return 0;
    const uint32_t room=ram[0x132dc0U/4];
    const unsigned map=room&0xffffU;
    const unsigned message=ram[0x128a10U/4]&0xffffU;
    const uint32_t elapsed=ram[0x127638U/4];
    /* A running, positive, finite scene clock. Leave initialization,
     * loading and stale room metadata alone. */
    if ((room>>16)!=2 || !elapsed || elapsed>=0x7f800000U) return 0;
    if (map==0x18b || map==0x158) return message==0xffffU ? 3U : 0U;
    if (map<0xa1 || map>0xac) return 0;
    if (message!=0xffffU && (message<0xe06 || message>0xe37)) return 0;
    return 3U;
}

/* The world consumes elapsed VIs but dialogue page changes also count
 * calls. At one VI per draw, restore some reading time at the existing
 * end-of-page pause. Only touch a completed opening-story page at its
 * exact initial 1/12-second timer, never a running timer or guest code. */
static void bt_scene_dialogue_tick(uint32_t *ram,size_t bytes)
{
    if (!bt_scene_wait(ram,bytes) || (ram[0x128a10U/4]&0xffffU)==0xffffU) return;
    for (unsigned slot=0;slot<2;++slot) {
        const uint32_t at=ram[0x1289d0U/4+slot]-0x80000000U;
        if ((at&7U) || at<0x140000U || at>0x400000U-0x1e8U) continue;
        uint32_t *box=ram+at/4;
        const uint32_t state=box[0x170/4], line=box[0x19c/4];
        const unsigned length=line>>24;
        if (state<0x02030079U || state>0x02030080U ||
            (box[0x1cc/4]>>16)!=0x0502 || !length || length>32 ||
            ((line>>8)&255U)!=length || box[0x1c4/4]!=0x3daaaaabU) continue;

        /* First pages lose more update ticks to the portrait opening.
         * The widget uses 17 ms per VI. Keep halfway between ticks so
         * decrementing the timer cannot re-arm the initial value. */
        const float seconds=(box[0x1e4/4]&0x20000U ? 15.5f : 25.5f)*0.017f;
        memcpy(box+0x1c4/4,&seconds,sizeof(seconds));
    }
}

#endif
