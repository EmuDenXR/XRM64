#ifndef RMGXR_FRAME_PACING_H
#define RMGXR_FRAME_PACING_H

#include <stdint.h>
#include <string.h>

/* A heavy direct-eye draw can exceed three NTSC VIs. Retain at most
 * 50 ms of lateness for cheaper VIs to recover, rounding the excess up.
 * Never issue extra VIs or advance the guest past its real-time deadline.
 * Long stalls, pause/resume, speed changes and netplay keep the old reset. */
static int rmgxr_recover_lag(double sleep_ms, uint64_t *start_ms,
    const char *active, const char *setting, int speed, int limited, int netplay)
{
    if (!(sleep_ms < -50.0 && sleep_ms >= -125.0) || !start_ms ||
        !limited || speed != 100 || netplay || !active || strcmp(active, "1") ||
        (setting && strcmp(setting, "1")))
        return 0;
    const double discard = -50.0 - sleep_ms;
    const uint64_t whole = (uint64_t)discard;
    *start_ms += whole + (discard > (double)whole);
    return 1;
}
#endif
