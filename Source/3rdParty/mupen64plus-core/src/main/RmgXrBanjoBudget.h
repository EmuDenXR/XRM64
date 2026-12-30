#ifndef RMGXR_BANJO_BUDGET_H
#define RMGXR_BANJO_BUDGET_H

/* Use completed top-level graphics tasks as a proxy for guest list
 * pressure. This is not a host GPU timer or a guarantee on the next list.
 * Start only with evidence of headroom. Tolerate short audio-only gaps.
 * If busy, wait for sustained spare capacity before retrying. */
typedef struct { unsigned active, wait, gaps, burst, spiralDense; } rmgxr_banjo_budget;
static int rmgxr_banjo_allow_scene(rmgxr_banjo_budget *b, unsigned used, unsigned capacity, int spiral)
{
    /* Full visibility at the house reaches 2706 of 3800 commands for
     * nine frames. Avoid tearing down the whole scene for a brief burst.
     * Require an already active, validated task. Keep at least 950 spare
     * commands and retain the ordinary cooldown for sustained pressure. */
    const unsigned limit=capacity*7U/10U;
    const int transient=spiral && capacity==3800 && b->active &&
        used>=limit && used<2850U && b->burst<12U;
    if (transient) ++b->burst;
    else if (!spiral || (used && used<limit)) b->burst=0;
    /* Keep the normal nine-task house burst intact. On sustained
     * pressure trim the extra range before the twelve-task guard trips.
     * Remember a failed attempt too, so the next admitted task after
     * cooldown cannot immediately restart the wide/stock cycle. */
    if (!spiral) b->spiralDense=0;
    else if (b->burst>=10U || (used>=limit && !transient)) b->spiralDense=1;
    if (!used && capacity && ++b->gaps < 12)
        return b->active;
    b->gaps = 0;
    if (!capacity || (used>=limit && !transient) || !used) {
        if (used || b->active) b->wait = 90;
        b->active = 0;
    } else if (!b->active) {
        if (used > capacity / 2U) b->wait = 90;
        else if (!b->wait || !--b->wait) b->active = 1;
    }
    return b->active;
}
static inline int rmgxr_banjo_allow(rmgxr_banjo_budget *b, unsigned used, unsigned capacity)
{
    return rmgxr_banjo_allow_scene(b,used,capacity,0);
}
/* Match draw load to the scene. Once an active area has exceeded
 * its allowance, keep it compact until an actual map change so the
 * drop in load cannot cause a wide/stock oscillation. The hard guard
 * remains authoritative. New large grids start conservatively. */
typedef struct { unsigned map, compact, busy, stable; } rmgxr_bk_load;
static int rmgxr_bk_range(rmgxr_bk_load *s,unsigned map,unsigned cells,unsigned used,int allow)
{
    if(!map || map>255U || !cells || cells>91U*32U)return allow;
    /* The first guest list for these three maps can already be too
     * large to issue safely. Map 69 can stop submitting before a high
     * command count becomes observable. Do not wait for feedback. */
    if(map==7U || map==27U || map==69U){s->map=map; s->compact=1; return allow?2:0;}
    if(map!=s->map){
        s->map=map; s->compact=cells>=1600U; s->busy=0; s->stable=0;
    }
    if(cells>=1600U || used>=2000U) s->compact=1;
    if(!allow)return 0;
    if(used){
        if(used>=(cells<=900U?1770U:1250U)){if(++s->busy>=5U)s->compact=1;}
        else s->busy=0;
        if(s->stable<30U)++s->stable;
    }
    if(s->compact)return 2;
    return cells<=900U && s->stable>=12U?3:1;
}
/* Enabled uses a fixed range independent of typical load. Preserve
 * the admission guard and a bounded per-grid ceiling. Never retry
 * an overflowing tier repeatedly within the same map. */
static int rmgxr_bk_fixed(rmgxr_bk_load *s,unsigned map,unsigned cells,unsigned used,int allow)
{
    if(!map || map>255U || !cells || cells>91U*32U)return allow;
    if(map!=s->map){s->map=map;s->compact=0;}
    if(used>=2590U || map==7U || map==27U || map==69U)s->compact=1;
    if(!allow)return 0;
    return s->compact?2:(cells<=900U?3:1);
}
/* Use spare capacity only after sustained evidence from the current map.
 * Never let an optional step re-enable a rejected list. The soft threshold
 * is below either game's hard guard. On overload latch off for this map,
 * otherwise widening and shrinking the draw could feed back indefinitely. */
typedef struct { unsigned scene, samples, wide, blocked; } rmgxr_banjo_margin;
static int rmgxr_banjo_margin_tick(rmgxr_banjo_margin *s, unsigned scene,
    unsigned used, int eligible, unsigned entry, unsigned stop)
{
    if (!scene || scene!=s->scene) {
        s->scene=scene;
        s->samples=s->wide=s->blocked=0;
    }
    if (!scene || !eligible || used>=stop) {
        if (s->wide) s->blocked=1;
        s->samples=s->wide=0;
        return 0;
    }
    if (!s->blocked && !s->wide && used) {
        if (used>entry) s->samples=0;
        else if (++s->samples>=36U) s->wide=1;
    }
    return s->wide;
}

static int rmgxr_bk_margin(rmgxr_banjo_margin *s,unsigned map,unsigned cells,
    unsigned used,int tier,int fixed)
{
    const int safe=map && map<=255U && map!=7 && map!=27 && map!=69 && cells && cells<=91U*32U;
    if (fixed) return safe && tier==3 ? 5 : tier;
    const int allow=safe && ((tier==2 && cells>=1600U) || tier==3);
    if (rmgxr_banjo_margin_tick(s,map,used,allow,1050U,1320U))
        return tier==2 ? 4 : 5;
    return tier;
}

/* The US attract recordings pan through dense areas on these three grids.
 * Wide tiers hit 2712/2659/2609 commands, tripping the 2590 guard for
 * at least 90 ticks. Start those recordings at a stable extended range.
 * Never override a rejected task, a loading grid or normal gameplay. */
static int rmgxr_bk_demo_range(unsigned map,unsigned cells,unsigned state,int tier)
{
    if (tier && state==7U && ((map==2U && cells==1904U) ||
        (map==13U && cells==1260U) || (map==28U && cells==396U)))
        return 2;
    return tier;
}

static int rmgxr_bt_margin(rmgxr_banjo_margin *s,unsigned map,unsigned used,int tier)
{
    /* Let a recovering compact scene finish its return to the wider
     * original tier. Expanding while that streak is in progress can
     * keep the command count just above the recovery threshold. */
    const int recovering=used && used<720U && !(s->scene==map && s->wide);
    if (rmgxr_banjo_margin_tick(s,map,used,tier==2 && !recovering,900U,1300U)) return 5;
    return tier;
}
#endif
