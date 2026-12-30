#ifndef RMGXR_BANJO_FPS_H
#define RMGXR_BANJO_FPS_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "RmgXrBKDialogue.h"
#include "RmgXrBKTitle.h"
#include "RmgXrBTScenes.h"
#include "RmgXrBTDemo.h"
#include "RmgXrBTDialogue.h"

/* Only the USA builds identified at launch. Shorten the scheduler wait
 * while retaining elapsed VI time for the world, the system audio clock
 * and normal speed limiting. BK can separately pace its dialogue UI. */
enum { BANJO_RATE_OFF, BANJO_RATE_KAZOOIE, BANJO_RATE_TOOIE };
/* Only the fixed Tooie policy changes generated branch costs. Adaptive
 * uses the same CP0 parameters but must keep its own timing. */
static inline int banjo_fixed_tooie(unsigned game, int mode)
{
    return game==BANJO_RATE_TOOIE && mode==60;
}

typedef struct { unsigned game, owns_wait, test_intro, bk_scenes, bt_scenes; rmgxr_bk_dialogue dialogue; unsigned title; int demo, demo_ready; bt_dialogue_clock text; } rmgxr_banjo_rate;

/* Only the VI handler consumes requests. Bind undo tokens to both the
 * launch and ROM so an old settings window cannot touch the next run. */
static unsigned banjo_rate_code(int rate)
{
    return rate==-1 ? 2U : (rate==60);
}

static unsigned banjo_rate_session(unsigned previous,unsigned game,int rate)
{
    return ((previous+16U)&0x7ffffff0U)|(game<<2)|banjo_rate_code(rate);
}

/* Tooie previously included supported scenes whenever the 60 FPS fix
 * was active. Preserve that default for launchers without a scene key. */
static inline unsigned banjo_scene_session(unsigned previous,unsigned game,const char *option)
{
    const int enabled=option ? !strcmp(option,"1") : game==BANJO_RATE_TOOIE;
    return banjo_rate_session(previous,game,game && enabled ? 60 : 0);
}

static unsigned banjo_rate_request(unsigned current,unsigned game,int rate)
{
    if (!game || ((current>>2)&3U)!=game || (rate!=-1 && rate!=0 && rate!=60)) return 0;
    return (current&~3U)|banjo_rate_code(rate);
}

static int banjo_rate_can_restore(unsigned current,unsigned game,unsigned token)
{
    return game && ((current>>2)&3U)==game && !((token^current)&~3U) && (token&3U)!=3U;
}

/* Measure work in units of a VI. Two VIs cover both halves of a 30 Hz
 * guest frame. One scheduling spike cannot cause a rate change. */
typedef struct {
    uint64_t start;
    double first;
    unsigned odd,pressure,recovery,limited,scene_period;
    double load_sum, retry_load;
    unsigned pairs, trial, backoff;
} rmgxr_banjo_pressure;

/* During BK scenes include complete two- or three-VI frames. A short
 * upload burst at the start of speech must not pin the whole conversation
 * to the native rate. Retain the sustained overload fallback. */
static void banjo_scene_budget(rmgxr_banjo_pressure *p,unsigned period)
{
    if (period==p->scene_period) return;
    memset(p,0,sizeof(*p));
    p->scene_period=period;
}

/* Only ordinary gameplay uses this path. At the native two-VI wait, a
 * window of 12 complete frames is about 400 ms. A late upload counts
 * towards the mean instead of erasing the preceding good frames. */
static void banjo_gameplay_recovery(rmgxr_banjo_pressure *p,double load)
{
    p->load_sum+=load;
    if (++p->pairs<12) return;
    const double mean=p->load_sum/12;
    p->pairs=0;
    p->load_sum=0;
    if (mean>0.62) {
        p->recovery=0;
        return;
    }
    /* Some emulation work is paid on both VIs even at 30 FPS. Try 60
     * after a second window for marginal loads. If the trial overloads
     * again, space out retries (at most 6.4 s) until the load drops. */
    if (mean+0.07<p->retry_load) p->backoff=0;
    const unsigned windows=(mean>0.54 ? 2U : 1U)<<p->backoff;
    if (++p->recovery<(windows>16U ? 16U : windows)) return;
    p->limited=p->recovery=0;
    p->retry_load=mean;
    p->trial=30; /* One second of paired samples at the fast rate. */
}

static void banjo_rate_sample(rmgxr_banjo_pressure *p,double elapsed)
{
    if (p->scene_period) {
        p->first+=elapsed;
        if (++p->odd<12) return;
        const double load=p->first/12;
        p->first=0;
        p->odd=0;
        if (!p->limited) {
            if (load>1.02) p->limited=1;
        } else if (load>(p->scene_period==3 ? 0.38 : 0.54)) p->recovery=0;
        else if (++p->recovery==2) p->limited=p->recovery=0;
        return;
    }
    if (!p->odd) { p->odd=1; p->first=elapsed; return; }
    p->odd=0;
    const double load=(elapsed+p->first)*0.5;
    if (p->limited) {
        banjo_gameplay_recovery(p,load);
    } else {
        if (load>1.02) p->pressure+=load>1.2 ? 2U : 1U;
        else if (p->pressure) --p->pressure;
        if (p->pressure>=4) {
            if (p->trial && p->backoff<4) ++p->backoff;
            p->trial=p->pressure=0;
            p->limited=1;
        } else if (p->trial && !--p->trial) {
            p->backoff=0;
            p->retry_load=0;
        }
    }
}

static void banjo_rate_budget(unsigned game,int sixty,unsigned *cycles,unsigned *shift)
{
    if (game && sixty) {
        const unsigned minimum=game==BANJO_RATE_KAZOOIE ? 1U : 3U;
        *cycles=1;
        if (*shift<minimum) *shift=minimum;
    }
}

static unsigned banjo_wait_offset(unsigned game)
{
    return game==BANJO_RATE_KAZOOIE ? 0x2808dcU : 0x7913cU;
}

static int banjo_wait_present(unsigned game,const uint32_t *ram,size_t bytes)
{
    /* Vi manager setter and getter, including the address of the wait word.
     * Never change these instructions, even if a ROM hack moved the data. */
    static const uint32_t bk[]={0x3c018028,0x03e00008,0xac2408dc,0x3c028028,0x03e00008,0x8c4208dc};
    static const uint32_t bt[]={0x3c018008,0x03e00008,0xac24913c,0x3c028008,0x03e00008,0x8c42913c};
    if (!ram || bytes<0x400000U) return 0;
    if (game==BANJO_RATE_KAZOOIE) return !memcmp(ram+0x24bf94U/4U,bk,sizeof(bk));
    return game==BANJO_RATE_TOOIE && !memcmp(ram+0x15178U/4U,bt,sizeof(bt));
}

/* The opening story keeps animating while a map change is pending.
 * The flag alone also covers skips and unrelated transitions. Match the
 * complete request (flag, destination and entrance) observed on each cut.
 * The separate engine-mode guard stops the override during actual loading. */
static int bk_opening_fade(unsigned map,uint32_t request)
{
    switch (map) {
    case 0x85: return request==0x017b0001U;
    case 0x7b: return request==0x01810001U;
    case 0x81: return request==0x017d0001U;
    case 0x7d: return request==0x017c0001U;
    case 0x7c: return request==0x01860001U;
    case 0x86: return request==0x01890001U;
    case 0x89: return request==0x01011201U;
    default: return 0;
    }
}

/* Native VIs per update. Only support observed waits, never guess the
 * rate from a missing framebuffer or change demo playback. */
static unsigned banjo_native_wait(const rmgxr_banjo_rate *rate,const uint32_t *ram,size_t bytes)
{
    if (rate->game==BANJO_RATE_KAZOOIE) {
        const unsigned map=ram[0x3835d4U/4U];
        const uint32_t request=ram[0x37e8f4U/4U];
        /* Only live play and story scenes. Mode 7 replays recorded input. */
        if (ram[0x37e8e4U/4U]!=3 || ram[0x37e8ecU/4U]) return 0;
        if ((request>>24) && !(rate->bk_scenes && bk_opening_fade(map,request))) return 0;
        if (rate->bk_scenes) {
            switch (map) {
            case 0x1e: case 0x85: case 0x7b: case 0x86: return 3;
            case 0x1f: case 0x91: case 0x81: case 0x7c: case 0x7d: case 0x89: return 2;
            }
        } else if ((ram[0x382f50U/4U]>>16)!=0xffffU) return 0;
        return map && map<0x94 && !(map>=0x1e && map<=0x20)
            && !(map>=0x7b && map<=0x7e) && !(map>=0x81 && map<=0x8a) && map!=0x91 ? 2U : 0U;
    }
    /* Even a recording with a valid player object must keep its native wait. */
    if (bt_recording(ram,bytes)) return 0;
    if (bt_paired_speech(ram,bytes)) return rate->bt_scenes && rate->demo_ready ? 2U : 0U;
    const unsigned scene=bt_scene_wait(ram,bytes);
    if (scene) return rate->bt_scenes ? scene : 0U;
    const unsigned room=ram[0x132dc0U/4U], map=room&0xffffU;
    if ((room>>16)!=2 || ram[0x127640U/4U] || !map || map==0x18b || map==0x158 || map==0xa1)
        return 0;
    if ((ram[0x128a10U/4U]&0xffffU)!=0xffffU) return 0; /* message ID */
    /* Tooie spells and dialogue depend on update counts. A missing player
     * during a transition provides no evidence for increasing the rate. */
    const unsigned index=ram[0x1354dcU/4U];
    if (index>=8) return 0;
    const uint32_t player=ram[0x135490U/4U+index]-0x80000000U;
    if ((player&3) || player>bytes-0xa4) return 0;
    const uint32_t state=ram[(player+0xa0U)/4U]-0x80000000U;
    if ((state&3) || state>bytes-0x2c) return 0;
    const unsigned form=(ram[(state+0x28U)/4U]>>16)&255;
    return form==1 ? 2U : 0U; /* ordinary Banjo only */
}

/* Legacy diagnostic independent of BK scenes. Only these two text-free
 * spans can borrow a VI. Called after signature and memory-size checks. */
static unsigned banjo_intro_wait(unsigned game,const uint32_t *ram)
{
    if (game==BANJO_RATE_KAZOOIE)
        return ram[0x3835d4U/4]==0x89 && ram[0x37e8e4U/4]==3 &&
            !ram[0x37e8ecU/4] && !(ram[0x37e8f4U/4]>>24) &&
            (ram[0x382f50U/4]>>16)==0xffffU ? 2U : 0U;
    return game==BANJO_RATE_TOOIE && ram[0x132dc0U/4]==0x2018bU &&
        (ram[0x127630U/4]&0xffffU)==3U && !ram[0x127640U/4] &&
        (ram[0x128a10U/4]&0xffffU)==0xffffU ? 3U : 0U;
}

static void banjo_rate_tick(rmgxr_banjo_rate *state,uint32_t *ram,size_t bytes,int sixty,int limited,
                            bk_invalidate_fn invalidate,void *cpu)
{
    if (!sixty && !state->owns_wait && !state->dialogue.period && !state->title && !state->demo && !state->text.module) return;
    if (!banjo_wait_present(state->game,ram,bytes)) {
        if (state->text.module) bt_text_tick(&state->text,ram,bytes,0,invalidate,cpu);
        if (state->game==BANJO_RATE_TOOIE)
            bt_demo_tick(ram,bytes,0,&state->demo,invalidate,cpu);
        if (state->title) bk_title_tick(&state->title,ram,bytes,0);
        if (state->dialogue.period) bk_dialogue_tick(&state->dialogue,ram,bytes,0,invalidate,cpu);
        state->owns_wait=0;
        return;
    }
    uint32_t *wait=ram+banjo_wait_offset(state->game)/4U;
    /* Only undo our own 1-VI override. Discard ownership on any
     * replacement by the game's scheduler or an external cheat. */
    if (*wait!=1) state->owns_wait=0;
    unsigned native=0;
    if (sixty) {
        native=banjo_native_wait(state,ram,bytes);
        if (!native && state->test_intro && sixty==60 &&
            (state->game!=BANJO_RATE_TOOIE || state->bt_scenes))
            native=banjo_intro_wait(state->game,ram);
    }
    /* Keep the title exit on elapsed scene time even if Adaptive
     * temporarily reverts to the original draw interval. */
    const int title=state->game==BANJO_RATE_KAZOOIE && native==3 &&
        ram[0x3835d4/4]==0x1e && (*wait==3 || state->owns_wait==3);
    if ((title || state->title) && !bk_title_tick(&state->title,ram,bytes,title) && title) native=0;
    if (limited) native=0;
    if (state->game==BANJO_RATE_KAZOOIE) {
        const unsigned dialogue=native && state->bk_scenes && (ram[0x382f50/4]>>16)!=0xffff &&
            (*wait==native || state->owns_wait==native) ? native : 0;
        if ((dialogue || state->dialogue.period) &&
            !bk_dialogue_tick(&state->dialogue,ram,bytes,dialogue,invalidate,cpu) && dialogue)
            native=0; /* Unknown widget code: retain original dialogue timing. */
    } else if (state->game==BANJO_RATE_TOOIE) {
        const int paired=sixty==-1 && bt_paired_speech(ram,bytes);
        const int speech=sixty==60 && !limited && state->bt_scenes && bt_text_scene(ram,bytes);
        const int two=*wait==2 || state->owns_wait==2;
        if (state->demo && !paired) bt_demo_tick(ram,bytes,0,&state->demo,invalidate,cpu);
        if (state->text.module || speech) {
            /* Only shorten the two scheduler polls. Keep the game's
             * wait word visible so a mid-line switch to one VI can
             * immediately release the widget gate (e.g. 0x1624). */
            bt_text_tick(&state->text,ram,bytes,speech && two,invalidate,cpu);
            if (speech) native=0;
        }
        if (paired) {
            bt_demo_tick(ram,bytes,native==2 && state->demo_ready && two,&state->demo,invalidate,cpu);
            native=0;
        }
    }
    if (state->owns_wait && state->owns_wait!=native) {
        *wait=state->owns_wait;
        state->owns_wait=0;
    } else if (native && *wait==native) {
        *wait=1;
        state->owns_wait=native;
    }
    if (state->game==BANJO_RATE_TOOIE && state->owns_wait==3)
        bt_scene_dialogue_tick(ram,bytes);
}
#endif
