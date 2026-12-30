#ifndef RMGXR_FRAME_STATS_H
#define RMGXR_FRAME_STATS_H
#include <stdint.h>

/* V1 snapshot shared by the emulation thread and the XR producer. No RDRAM
 * pointers cross threads. Counts are cumulative, including during repeated VIs. */
typedef struct {
    uint32_t vi, flips;
    int game_mode, visibility, tier, timing;
} rmgxr_frame_stats;
typedef void (*rmgxr_read_frames)(rmgxr_frame_stats *);

/* Keep the selected menu policy separate from the scene's active tier.
 * A live request overrides the launch setting even while emulation is paused.
 * Zero game bits mean unsupported, netplay or not a native stereo session. */
static inline int rmgxr_visibility_selection(unsigned request, int launch)
{
    if (!(request & 12u)) return -1;
    return (request & 3u)==3u ? launch : (int)(request & 3u);
}

/* The menu stays editable during scripted scenes. Negative tier values
 * describe a disabled or refused fix, 0 a scene guard and 3 active work. */
static inline int rmgxr_dk64_visibility_tier(int selected, int gate, int active)
{
    return !selected ? -1 : !gate ? 0 : active ? 3 : -2;
}

/* Observe the N64 video output before headset reprojection or interpolation.
 * Ignore blanking and small origin offsets (including alternate field lines).
 * Same-buffer rendering cannot be identified from VI origin alone. */
static inline int rmgxr_vi_flip(uint32_t *last, uint32_t origin, uint32_t status)
{
    origin &= 0x00ffffffU;
    if (!(status & 2U) || !origin) return 0;
    uint32_t prior = *last;
    *last = origin;
    return prior && (origin > prior ? origin-prior : prior-origin) >= 4096U;
}
#endif
