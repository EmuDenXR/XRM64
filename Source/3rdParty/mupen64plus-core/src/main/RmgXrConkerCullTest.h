#ifndef RMGXR_CONKER_CULL_TEST_H
#define RMGXR_CONKER_CULL_TEST_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>

/* Experimental, opt-in USA world-piece angular-cull test. Not a 360-degree
 * visibility patch. Changes two local FPU loads only; global camera scales,
 * shared sphere/sky routines, near/far tests and rendering remain untouched.
 * Locate the paged routine by a guarded RAM fingerprint, never by assuming
 * the recompiler's virtual address is a physical RDRAM offset. */
typedef struct {
    size_t offset;
    unsigned active, retry;
} rmgxr_conker_cull_state;

static uint32_t rmgxr_conker_window_hash(const uint32_t* words)
{
    uint32_t hash=2166136261U;
    unsigned i;
    for(i=0;i<128;++i){
        uint32_t word=words[i];
        if(i==36&&word==0x4480e000U)word=0xc43c35e0U;
        if(i==38&&word==0x4480d800U)word=0xc43b35e4U;
        hash=(hash^word)*16777619U;
    }
    return hash;
}
static int rmgxr_conker_window_valid(const uint32_t* words,uint32_t fingerprint)
{
    return words[0]==0x3c0a800dU && words[1]==0x8d4a3668U &&
           words[2]==0x3c0b800dU && words[3]==0x8d6b366cU &&
           (words[36]==0xc43c35e0U||words[36]==0x4480e000U) &&
           (words[38]==0xc43b35e4U||words[38]==0x4480d800U) &&
           rmgxr_conker_window_hash(words)==fingerprint;
}
/* The fingerprint parameter lets CPU fixtures exercise the exact guarded
 * transaction on synthetic data. Production always supplies the verified hash. */
static int rmgxr_conker_cull_transaction(rmgxr_conker_cull_state* state,
    uint32_t* dram,size_t bytes,int requested,uint32_t fingerprint,
    void(*invalidate)(void*,uint32_t,size_t),void* user)
{
    size_t offset,found=0,candidate=0;
    uint32_t* words;
    unsigned changed=0;
    if(!state||!dram||bytes<512||!invalidate)return -3;
    if(state->active){
        if(state->offset<=bytes-512 && !(state->offset&3) &&
           rmgxr_conker_window_valid(dram+state->offset/4,fingerprint)){
            candidate=state->offset;found=1;
        }else{state->active=0;state->retry=0;}
    }
    if(!found){
        if(!requested){state->retry=0;return 0;}
        if(state->retry){--state->retry;return 0;}
        state->retry=59; /* At most one full bounded RAM scan per 60 VIs. */
        for(offset=0;offset<=bytes-512;offset+=4){
            words=dram+offset/4;
            if(rmgxr_conker_window_valid(words,fingerprint)){
                candidate=offset;if(++found>1)return -5;
            }
        }
        if(!found)return 0; /* Routine not resident yet. No writes. */
    }
    words=dram+candidate/4;
    if(words[36]!=(requested?0x4480e000U:0xc43c35e0U))++changed;
    if(words[38]!=(requested?0x4480d800U:0xc43b35e4U))++changed;
    if(changed){
        words[36]=requested?0x4480e000U:0xc43c35e0U;
        words[38]=requested?0x4480d800U:0xc43b35e4U;
        /* Paged code can have TLB/KSEG aliases. Invalidate all exactly once
         * per transaction, as core reset/cheat paths already support. */
        invalidate(user,0,0);
    }
    state->offset=candidate;state->active=requested!=0;
    return requested?(changed?1:2):(changed?3:0);
}
static int rmgxr_conker_cull_apply(rmgxr_conker_cull_state* state,
    uint32_t* dram,size_t bytes,const char* md5,int requested,
    void(*invalidate)(void*,uint32_t,size_t),void* user)
{
    if(!md5||strcmp(md5,"00E2920665F2329B95797A7EAABC2390")!=0){
        if(state){state->active=0;state->retry=0;}
        return requested?-1:0;
    }
    return rmgxr_conker_cull_transaction(state,dram,bytes,requested,
        0xa80d69edU,invalidate,user);
}
#endif
