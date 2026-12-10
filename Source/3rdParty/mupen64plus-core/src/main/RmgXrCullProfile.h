#ifndef RMGXR_CULL_PROFILE_H
#define RMGXR_CULL_PROFILE_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>

/* CPU-thread only; host-word RDRAM. One exact ROM and resident code window.
 * No address masking: only aligned cached KSEG0 RDRAM addresses are accepted. */
typedef struct { uint32_t address, original, replacement; } rmgxr_cull_patch;
typedef struct {
    const char *id, *revision, *rom_md5;
    uint32_t window_address;
    size_t window_words;
    uint32_t fingerprint; /* FNV-1a over original uint32_t words, not bytes. */
    const rmgxr_cull_patch *patches;
    size_t patch_count;
} rmgxr_cull_profile;
enum {
    RMGXR_CULL_IDLE=0, RMGXR_CULL_APPLIED=1, RMGXR_CULL_ACTIVE=2,
    RMGXR_CULL_RESTORED=3, RMGXR_CULL_ROM_REFUSED=-1,
    RMGXR_CULL_SIGNATURE_REFUSED=-2, RMGXR_CULL_MEMORY_REFUSED=-3,
    RMGXR_CULL_DESCRIPTOR_REFUSED=-4
};

static int rmgxr_cull_apply(const rmgxr_cull_profile *p, uint32_t *dram,
    size_t bytes, const char *md5, int requested,
    void (*invalidate)(void *,uint32_t,size_t), void *user)
{
    size_t start,i,j,patched=0;
    uint32_t hash=2166136261U;
    int loaded=0;
    if(!p||!p->rom_md5||!md5||strcmp(md5,p->rom_md5)!=0)
        return requested?RMGXR_CULL_ROM_REFUSED:RMGXR_CULL_IDLE;
    if(!p->patches||!p->patch_count||!p->window_words||p->patch_count>p->window_words||
        p->window_address<0x80000000U||p->window_address>=0x80800000U||
        (p->window_address&3U))return RMGXR_CULL_DESCRIPTOR_REFUSED;
    start=(p->window_address-0x80000000U)/4U;
    if(!dram||!invalidate||start>bytes/4U||p->window_words>bytes/4U-start||
        p->window_words>(0x80800000U-p->window_address)/4U)
        return RMGXR_CULL_MEMORY_REFUSED;
    for(j=0;j<p->patch_count;++j){
        const rmgxr_cull_patch *patch=p->patches+j;
        if((patch->address&3U)||patch->address<p->window_address||
            (patch->address-p->window_address)/4U>=p->window_words||
            patch->original==patch->replacement)return RMGXR_CULL_DESCRIPTOR_REFUSED;
        for(i=0;i<j;++i)if(p->patches[i].address==patch->address)
            return RMGXR_CULL_DESCRIPTOR_REFUSED;
    }
    for(i=0;i<p->window_words;++i)loaded|=dram[start+i]!=0;
    if(!loaded)return RMGXR_CULL_IDLE;
    /* Validate every instruction and the entire original function before any
     * write. A mix of our original/replacement words permits safe recovery;
     * foreign changes are refused, including during restoration. */
    for(i=0;i<p->window_words;++i){
        uint32_t word=dram[start+i];
        for(j=0;j<p->patch_count;++j){
            const rmgxr_cull_patch *patch=p->patches+j;
            if(i==(patch->address-p->window_address)/4U){
                if(word==patch->replacement){word=patch->original;++patched;}
                else if(word!=patch->original)return RMGXR_CULL_SIGNATURE_REFUSED;
                break;
            }
        }
        hash=(hash^word)*16777619U;
    }
    if(hash!=p->fingerprint)return RMGXR_CULL_SIGNATURE_REFUSED;
    if(!requested&&!patched)return RMGXR_CULL_IDLE;
    if(requested&&patched==p->patch_count)return RMGXR_CULL_ACTIVE;
    for(j=0;j<p->patch_count;++j){
        const rmgxr_cull_patch *patch=p->patches+j;
        const size_t index=(patch->address-0x80000000U)/4U;
        const uint32_t value=requested?patch->replacement:patch->original;
        if(dram[index]!=value){dram[index]=value;invalidate(user,patch->address,4);}
    }
    return requested?RMGXR_CULL_APPLIED:RMGXR_CULL_RESTORED;
}
#endif
