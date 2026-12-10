#ifndef RMGXR_SM64_CULL_PROFILE_H
#define RMGXR_SM64_CULL_PROFILE_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
/* SM64 USA and Europe retail: obj_is_in_view, verified against the user's exact ROM.
 * Only a RAM copy is changed; the CPU-thread caller invalidates compiled code.
 * Return: 0 not loaded/off; 1 applied; 2 already active; 3 restored;
 * negative: ROM, signature or RAM/cache-invalidation guard refused. */
static int rmgxr_sm64_cull_apply(uint32_t* dram,size_t bytes,const char* md5,int requested,
    void(*invalidate)(void*,uint32_t,size_t),void* user)
{
    static const uint32_t usaAddress[3]={0x8027D618U,0x8027D6A0U,0x8027D6D4U};
    static const uint32_t usaOriginal[3]={0x3c01c2c8U,0x45000003U,0x45000003U};
    static const uint32_t usaReplacement[3]={0x3c01469cU,0x10000003U,0x10000003U};
    static const uint32_t euAddress[3]={0x8026D508U,0x8026D564U,0x8026D588U};
    static const uint32_t euOriginal[3]={0x3c01c2c8U,0x45020004U,0x45000003U};
    static const uint32_t euReplacement[3]={0x3c01469cU,0x10000004U,0x10000003U};
    const int usa=md5&&strcmp(md5,"20B854B239203BAF6C961B850A4A51A2")==0;
    const int eu=md5&&strcmp(md5,"45676429EF6B90E65B517129B700308E")==0;
    const uint32_t*address=eu?euAddress:usaAddress;
    const uint32_t*original=eu?euOriginal:usaOriginal;
    const uint32_t*replacement=eu?euReplacement:usaReplacement;
    const size_t start=eu?0x26d420U/4U:0x27d518U/4U,count=eu?96U:121U;
    const uint32_t expected=eu?0x73c9d2aaU:0x54646ebbU;
    uint32_t hash=2166136261U;unsigned i,j,patched=0;int loaded=0;
    if(!usa&&!eu)return requested?-1:0;
    if(!dram||bytes<(start+count)*4U||!invalidate)return requested?-3:0;
    for(i=0;i<count;++i){
        uint32_t word=dram[start+i];loaded|=word!=0;
        for(j=0;j<3;++j)if(start+i==((address[j]&0x7fffffU)/4U)&&word==replacement[j]){word=original[j];++patched;break;}
        hash=(hash^word)*16777619U;
    }
    if(!loaded)return 0;
    if(hash!=expected)return requested?-2:0;
    if(!requested&&!patched)return 0;
    if(requested&&patched==3)return 2;
    /* Complete fingerprint preflight above: never make a partial guarded patch. */
    for(j=0;j<3;++j){
        const size_t index=(address[j]&0x7fffffU)/4U;
        const uint32_t value=requested?replacement[j]:original[j];
        if(dram[index]!=value){dram[index]=value;invalidate(user,address[j],4);}
    }
    return requested?1:3;
}
#endif
