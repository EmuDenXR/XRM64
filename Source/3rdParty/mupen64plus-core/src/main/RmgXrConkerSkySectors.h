#ifndef RMGXR_CONKER_SKY_SECTORS_H
#define RMGXR_CONKER_SKY_SECTORS_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>

/* Isolated opt-in USA adapter. Called on CPU TLB publication, not a render
 * callback or an assumed physical offset. Wider admission requires the game's
 * actual expanded buffer pairs. Optional horizontal sphere test retains all
 * original near/far and vertical checks. */
typedef struct {
    uint32_t vram, fingerprint, index[2], original[2], replacement[2];unsigned count;
} rmgxr_conker_sky_patch;
static const rmgxr_conker_sky_patch rmgxr_conker_sky_allocator={
    0x15000ad0U,0x5bfc2144U,{41,43},
    {0x00048940U,0x00041900U},{0x000489c0U,0x00041980U},2};
static const rmgxr_conker_sky_patch rmgxr_conker_sky_sector={
    0x15111af4U,0xe3f67363U,{45,49},
    {0x3c0142a0U,0x3c0142beU},{0x3c014334U,0x3c014334U},2};
static const rmgxr_conker_sky_patch rmgxr_conker_sky_horizontal={
    0x150a6210U,0x197002bfU,{42,0},
    {0xc42635e0U,0},{0x44803000U,0},1};

static uint32_t rmgxr_conker_sky_hash(const uint32_t* words,const rmgxr_conker_sky_patch* p)
{
    unsigned i,j;uint32_t hash=2166136261U;
    for(i=0;i<128;++i){
        uint32_t word=words[i];
        for(j=0;j<p->count;++j)if(i==p->index[j]&&word==p->replacement[j])word=p->original[j];
        hash=(hash^word)*16777619U;
    }
    return hash;
}
/* Each camera has two adjacent 16-byte-vertex frame banks. Validate real game
 * pointer stride, not merely whether allocation code was patched at some time.
 * Old savestates, missing/old allocations and unexpected camera counts refuse. */
static int rmgxr_conker_sky_capacity(const uint32_t* dram,size_t bytes)
{
    uint32_t last,i,stride,lo[4],hi[4];
    if(!dram||bytes<0xdbea8U)return 0;
    /* The allocator loops inclusively: D_80082FA0 is LAST camera index.
     * Its ==1 bank-size branch is separate from that loop's count. */
    last=dram[0x82fa0U/4];
    if(last>3)return 0;
    stride=(last==1?448U:304U)*16U*4U;
    for(i=0;i<=last;++i){
        uint32_t first=dram[(0xdbe88U+i*8U)/4],second=dram[(0xdbe8cU+i*8U)/4];
        if((first&0xe000000fU)!=0x80000000U||(second&0xe000000fU)!=0x80000000U)return 0;
        first&=0x1fffffffU;second&=0x1fffffffU;
        if(first<0x1000U||second<first||second-first!=stride||second>bytes||stride>bytes-second)return 0;
        lo[i]=first;hi[i]=second+stride;
    }
    for(i=0;i<=last;++i){unsigned j;for(j=0;j<i;++j)if(lo[i]<hi[j]&&lo[j]<hi[i])return 0;}
    return 1;
}
/* Fingerprint the entire 512-byte window before either write. Exact virtual
 * mapping provenance plus ROM guard avoids full-RAM scans and ambiguous hits.
 * Return 1 changed, 2 already desired, 0 unrelated mapping, negative refusal. */
static int rmgxr_conker_sky_page(uint32_t* dram,size_t bytes,const char* md5,
    uint32_t start,uint32_t end,uint32_t physical,const rmgxr_conker_sky_patch* p,
    int enable,void(*invalidate)(void*,uint32_t,size_t),void* user)
{
    size_t offset;uint32_t* words;unsigned j,changed=0;
    if(!p||p->count<1||p->count>2)return -2;
    for(j=0;j<p->count;++j)if(p->index[j]>=128)return -2;
    if(p->vram<start||(uint64_t)p->vram+511U>end)return 0;
    if(!md5||strcmp(md5,"00E2920665F2329B95797A7EAABC2390"))return -1;
    if(!dram||!invalidate||physical&3U||start&3U||bytes<512U)return -2;
    offset=(size_t)physical+(p->vram-start);
    if(offset>bytes-512U)return -2;
    words=dram+offset/4;
    for(j=0;j<p->count;++j)if(words[p->index[j]]!=p->original[j]&&words[p->index[j]]!=p->replacement[j])return -3;
    if(rmgxr_conker_sky_hash(words,p)!=p->fingerprint)return -3;
    for(j=0;j<p->count;++j){uint32_t value=enable?p->replacement[j]:p->original[j];if(words[p->index[j]]!=value)++changed;}
    if(changed){
        for(j=0;j<p->count;++j)words[p->index[j]]=enable?p->replacement[j]:p->original[j];
        invalidate(user,0,0); /* paged code can also have KSEG aliases */
    }
    return changed?1:2;
}
#endif
