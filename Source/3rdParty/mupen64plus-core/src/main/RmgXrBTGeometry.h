#ifndef RMGXR_BT_GEOMETRY_H
#define RMGXR_BT_GEOMETRY_H
#include "RmgXrBKGeometry.h"
#include "RmgXrTooieTask.h"

/* Tooie US 1.0 F3DEX2. Unlike BK, matrix slots are sparse and can
 * repeat. Only interpolate unambiguous model/view transforms matched
 * by slot, command and geometry. The combined world camera is handled separately. */
enum {
    BT_BANK_A=0x1683a0, BT_BANK_B=0x17afb0,
    BT_MATRICES=(BT_BANK_B-BT_BANK_A-16)/64,
    BT_COLOR_A=0x3de240, BT_COLOR_B=0x3bc480
};
typedef struct {
    uint32_t matrix[BT_MATRICES][16],key[BT_MATRICES];
    unsigned room,pc,pending,length;
} bt_geometry;
typedef struct {
    uint32_t *color[2], *bank;
    uint32_t image;
    unsigned colors,count;
    uint16_t changed[BT_MATRICES];
} bt_draw;

/* Tooie folds the world view into the first projection slot. A pan
 * over stationary models still needs a new view on the intermediate
 * draw. Only accept the observed half-scale perspective with nearly
 * parallel depth and W columns, and small motion on each component.
 * Leave HUD, orthographic and secondary projections exactly as built. */
static int bt_half_camera(uint32_t *dst,const uint32_t *a,const uint32_t *b)
{
    uint32_t tmp[16]={0};
    for (unsigned frame=0;frame<2;++frame) {
        const uint32_t *m=frame ? b : a;
        int64_t norm=0;
        for (unsigned i=3;i<12;i+=4) {
            const int64_t w=bk_component(m,i),z=bk_component(m,i-1);
            if (w < -32800 || w>32800 || z-w < -2048 || z-w>2048) return 0;
            norm+=w*w;
        }
        if (norm<32736LL*32736 || norm>32800LL*32800) return 0;
    }
    for (unsigned i=0;i<16;++i) {
        const int32_t x=bk_component(a,i);
        const int64_t delta=(int64_t)bk_component(b,i)-x;
        const int limit=i<12 ? 4096 : 320*65536;
        if (delta>limit || delta < -limit) return 0;
        const uint32_t mid=(uint32_t)(x+delta/2);
        const unsigned shift=(1U-(i&1U))*16U;
        tmp[i/2]|=(mid>>16)<<shift;
        tmp[8+i/2]|=(mid&65535U)<<shift;
    }
    memcpy(dst,tmp,sizeof(tmp));
    return 1;
}

static int bt_draw_begin(bt_geometry *h,bt_draw *draw,uint32_t *ram,size_t bytes,
                         uint32_t pc,uint32_t length,int active)
{
    uint32_t used;
    if (bytes<0x400000 || !rmgxr_tooie_task(ram,bytes,&used) ||
        pc!=(ram[0x3f420/4]&0x7fffffffU) || length!=used*8 || length<16 ||
        (pc!=0x159600 && pc!=0x160cd0) || ram[0x7bcd0/4]!=0x80159600 ||
        ram[pc/4]!=0xde000000 || ram[pc/4+1]!=0x123340 ||
        ram[(pc+length)/4-2]!=0xdf000000 ||
        ram[0x78f80/4]!=0x80000000U+BT_COLOR_A ||
        ram[0x78f84/4]!=0x80000000U+BT_COLOR_B || ram[0x78f60/4]>>16>1) return 0;
    /* Adaptive visibility can reference slots above 511. Bound both
     * banks by their actual heap links, including the 16-byte headers. */
    if (ram[(BT_BANK_A-12)/4]!=0x80000000U+BT_BANK_B-16 ||
        ram[(BT_BANK_B-12)/4]!=0x80000000U+BT_BANK_B+BT_MATRICES*64) return 0;
    const unsigned bank=pc==0x159600 ? BT_BANK_A : BT_BANK_B;
    const uint32_t room=ram[0x132dc0/4];
    const uint32_t target=ram[0x78f60/4]>>16 ? BT_COLOR_A : BT_COLOR_B;
    uint32_t key[BT_MATRICES]={0};
    unsigned depth=0,aux=0,n=0,camera=0;
    draw->image=draw->colors=draw->count=0;
    for (unsigned j=0;j<length;j+=8) {
        uint32_t *cmd=ram+(pc+j)/4;
        const uint32_t a=cmd[0],b=cmd[1];
        if ((a>>24)==0xff) {
            if (a==0xff10012f && b==0x137840) ++depth;
            else if (a==0xff48012f && b==0x3ab540) ++aux;
            else if (a==0xff10012f && (b==BT_COLOR_A || b==BT_COLOR_B)) {
                if (draw->colors>=2 || (draw->colors && draw->image!=b)) return 0;
                draw->image=b;
                draw->color[draw->colors++]=cmd+1;
            } else return 0;
        }
        if ((a>>24)!=0xda) continue;
        const uint32_t offset=(b&0x7fffffffU)-bank;
        const unsigned slot=offset/64;
        if ((a&~7U)!=0xda380000 || (offset&63) || slot>=BT_MATRICES || j+16>length)
            return 0;
        if (!slot && a==0xda380007 && (camera || (!key[0] && cmd[2]==0xda380003 &&
            (cmd[3]&0x7fffffffU)==bank+64))) {
            camera=1;
            key[0]=a;
            continue;
        }
        if (!slot) camera=0;
        if (key[slot] || (a&4)) {
            key[slot]=1;
            continue;
        }
        uint32_t tag=a^(cmd[2]*33U);
        if ((cmd[2]>>24)==0xde) tag^=cmd[3];
        key[slot]=tag>1 ? tag : tag+2U;
    }
    for (unsigned i=camera;i<BT_MATRICES;++i) n+=key[i]>1;
    if (!n || depth!=1 || aux>1 || draw->colors!=1+aux) return 0;
    if (target!=draw->image) {
        if (!h->pending || h->room!=room || h->pc!=pc || h->length!=length) return 0;
        for (unsigned i=0;i<draw->colors;++i) *draw->color[i]=target;
        h->pending=0;
        return 1;
    }
    const int pair=active && (ram[0x78f64/4]>>16)==1;
    const int match=pair && h->room==room && h->pc && h->pc!=pc;
    draw->bank=ram+bank/4;
    for (unsigned slot=0;slot<BT_MATRICES;++slot) {
        if (key[slot]<=1) continue;
        uint32_t *current=draw->bank+slot*16;
        uint32_t *last=h->matrix[slot];
        uint32_t real[16];
        memcpy(real,current,sizeof(real));
        if (match && h->key[slot]==key[slot] &&
            (slot==0 && camera ? bt_half_camera(current,last,real) : bk_half_pose(current,last,real)))
            draw->changed[draw->count++]=(uint16_t)slot;
        memcpy(last,real,sizeof(real));
    }
    memcpy(h->key,key,sizeof(key));
    h->room=room;
    h->pc=pc;
    h->pending=pair;
    h->length=length;
    return 1;
}

static void bt_draw_end(const bt_geometry *h,const bt_draw *draw)
{
    for (unsigned i=0;i<draw->count;++i) {
        const unsigned slot=draw->changed[i];
        memcpy(draw->bank+16*slot,h->matrix[slot],sizeof(h->matrix[slot]));
    }
    for (unsigned i=0;i<draw->colors;++i) *draw->color[i]=draw->image;
}
#endif
