#ifndef RMGXR_BANJO_GROUP_H
#define RMGXR_BANJO_GROUP_H
#include "RmgXrCullProfile.h"

/* Validate every sorted window first. On a state or overlay change,
 * restore any still-recognized patches without touching foreign code. */
static int banjo_window_ready(const rmgxr_cull_profile *p,const uint32_t *ram,size_t bytes)
{
    const size_t start=(p->window_address-0x80000000U)/4U;
    size_t i,j=0,patched=0;
    uint32_t hash=2166136261U;
    int loaded=0;
    if(!ram || start>bytes/4 || p->window_words>bytes/4-start)
        return RMGXR_CULL_MEMORY_REFUSED;
    for(i=0;i<p->window_words;++i){
        uint32_t word=ram[start+i];
        loaded|=word!=0;
        if(j<p->patch_count && p->patches[j].address==p->window_address+4*i){
            const rmgxr_cull_patch *q=p->patches+j++;
            if(word==q->replacement){word=q->original; ++patched;}
        }
        hash=(hash^word)*16777619U;
    }
    if(!loaded)return RMGXR_CULL_IDLE;
    if(j!=p->patch_count || hash!=p->fingerprint)return RMGXR_CULL_SIGNATURE_REFUSED;
    return patched==p->patch_count?RMGXR_CULL_ACTIVE:RMGXR_CULL_APPLIED;
}

static int banjo_apply_group(const rmgxr_cull_profile *const *list,size_t count,
    uint32_t *ram,size_t bytes,const char *md5,int enabled,
    void (*invalidate)(void *,uint32_t,size_t),void *opaque)
{
    int result=RMGXR_CULL_IDLE,refused=0;
    size_t i;
    if(!count || !md5 || strcmp(md5,list[0]->rom_md5))
        return enabled?RMGXR_CULL_ROM_REFUSED:RMGXR_CULL_IDLE;
    if(!invalidate || !ram)return RMGXR_CULL_MEMORY_REFUSED;
    if(enabled){
        int active=1;
        for(i=0;i<count;++i){
            int ready=banjo_window_ready(list[i],ram,bytes);
            if(ready<=0){ enabled=0; refused=ready; break; }
            if(ready!=RMGXR_CULL_ACTIVE)active=0;
        }
        if(enabled && active)return RMGXR_CULL_ACTIVE;
    }
    for(i=0;i<count;++i){
        const rmgxr_cull_profile *p=list[i];
        int changed;
        if(!enabled){
            /* Off is the default. Only validate complete windows that may
             * need restoration, including states from earlier test builds. */
            size_t j;
            for(j=0;j<p->patch_count;++j){
                const rmgxr_cull_patch *w=p->patches+j;
                size_t at=(w->address-0x80000000U)/4;
                if(at<bytes/4 && ram[at]==w->replacement)break;
            }
            if(j==p->patch_count)continue;
        }
        changed=rmgxr_cull_apply(p,ram,bytes,md5,enabled,invalidate,opaque);
        if(changed<0){
            if(enabled){
                for(i=0;i<count;++i)rmgxr_cull_apply(list[i],ram,bytes,md5,0,invalidate,opaque);
                return changed;
            }
            refused=changed;
        }else if(changed==RMGXR_CULL_APPLIED || changed==RMGXR_CULL_RESTORED)result=changed;
    }
    return refused<0?refused:result;
}

#endif
