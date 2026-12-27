#ifndef RMGXR_BANJO_BUDGET_H
#define RMGXR_BANJO_BUDGET_H

/* Use completed top-level graphics tasks as a proxy for guest list
 * pressure. This is not a host GPU timer or a guarantee on the next list.
 * Start only with evidence of headroom. Tolerate short audio-only gaps.
 * If busy, wait for sustained spare capacity before retrying. */
typedef struct { unsigned active, wait, gaps; } rmgxr_banjo_budget;
static int rmgxr_banjo_allow(rmgxr_banjo_budget *b, unsigned used, unsigned capacity)
{
    if (!used && capacity && ++b->gaps < 12)
        return b->active;
    b->gaps = 0;
    if (!capacity || used >= capacity * 7U / 10U || !used) {
        if (used || b->active) b->wait = 90;
        b->active = 0;
    } else if (!b->active) {
        if (used > capacity / 2U) b->wait = 90;
        else if (!b->wait || !--b->wait) b->active = 1;
    }
    return b->active;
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
#endif
