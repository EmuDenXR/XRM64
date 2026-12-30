#ifndef RMGXR_BT_DIALOGUE_H
#define RMGXR_BT_DIALOGUE_H
#include "RmgXrBTDemo.h"

/* Tooie US 1.0. A fresh world and HUD draw every VI. Only the message
 * manager and its two text widgets advance at their native two-VI rate.
 * Never change the global delta, sound tasks or the input sample rate. */
typedef struct { unsigned module, phase; } bt_dialogue_clock;
enum { BT_TEXT_CALL=0xc04b0, BT_TEXT_CODE=0x2e010, BT_TEXT_GATE=0x2e03c };
static const uint32_t bt_text_body[]={
    0x3c098003,0x8d28e03c,0x11000003,0xad20e03c, /* consume one pending tick */
    0x080300a1,0,0x03e00008,0,          /* tail-call original UI update */
    0x3c018003,0x03e00008,0xc420e040,   /* widget seconds */
    0,0x3d088889                         /* gate, 2/60 s */
};
static const bk_dialogue_word bt_widget_calls[]={
    {0x05d4,0x0c02217e,0x0c00b80c}, {0x05e4,0x0c0363fe,0x0c00b80c},
    {0x2094,0x0c02217e,0x0c00b80c}, {0x20a4,0x0c0363fe,0x0c00b80c},
    {0x20c8,0x0c036401,0x0c00b80c}
};

/* The widget library can move *during* a line. The resolved dispatcher
 * jump, unlike a slot in the game's module table, follows heap compaction.
 * Snapshot buffers can be unaligned. Never write a retired heap address. */
static uint32_t bt_text_read(const char *p,unsigned offset)
{
    uint32_t value;
    memcpy(&value,p+offset,4);
    return value;
}

static unsigned bt_text_module(const char *p,size_t bytes)
{
    if(!p || bytes<0x400000) return 0;
    const uint32_t jump=bt_text_read(p,0x87b00);
    if((jump>>26)!=2 || bt_text_read(p,0x87b04)!=0x20080010) return 0;
    const unsigned module=((jump&0x03ffffffU)<<2)-16U;
    if((module&15) || module<0x140000 || module>0x400000-0x20cc ||
        bt_text_read(p,module+0x48)!=0x80000000U+module+0x2044 ||
        bt_text_read(p,module+0x2044)!=0x27bdff98 ||
        bt_text_read(p,module+0x2058)!=0x8c8e01e4) return 0;
    return module;
}

static int bt_text_scene(const uint32_t *ram,size_t bytes)
{
    if(!ram || bytes<0x400000 || ram[0x127630/4]!=3 || ram[0x127640/4]) return 0;
    const unsigned room=ram[0x132dc0/4], map=room&65535U;
    return (room>>16)==2 && map && map!=0x18b && map!=0x158 &&
        (map<0xa1 || map>0xac) && (ram[0x128a10/4]&65535U)!=65535U;
}

static void bt_text_write(char *p, unsigned off, uint32_t from, uint32_t to,
                          bk_invalidate_fn invalidate,void *cpu)
{
    if(from==to || bt_text_read(p,off)!=from) return;
    memcpy(p+off,&to,4);
    if(invalidate) invalidate(cpu,0x80000000U+off,4);
}

static void bt_text_restore(const bt_dialogue_clock *d,void *data,size_t bytes,
                            bk_invalidate_fn invalidate,void *cpu)
{
    char *p=(char*)data;
    if(!d->module || !p || bytes<0x400000) return;
    const unsigned module=bt_text_module(p,bytes);
    for (unsigned i=0;i<2;++i)
        bt_text_write(p,bt_wait_poll[i],bt_wait_one,bt_wait_get,invalidate,cpu);
    bt_text_write(p,BT_TEXT_CALL,0x0c00b804,0x0c0300a1,invalidate,cpu);
    for(unsigned i=0;module && i<sizeof(bt_widget_calls)/sizeof(bt_widget_calls[0]);++i){
        const bk_dialogue_word *w=bt_widget_calls+i;
        bt_text_write(p,module+w->offset,w->active,w->original,invalidate,cpu);
    }
    for(unsigned i=0;i<sizeof(bt_text_body)/4;++i){
        const unsigned off=BT_TEXT_CODE+4*i;
        bt_text_write(p,off,off==BT_TEXT_GATE?1U:bt_text_body[i],0,invalidate,cpu);
    }
}

static int bt_text_tick(bt_dialogue_clock *d,uint32_t *ram,size_t bytes,int enabled,
                        bk_invalidate_fn invalidate,void *cpu)
{
    const unsigned module=enabled && bt_text_scene(ram,bytes) ?
        bt_text_module((const char*)ram,bytes) : 0;
    const int active=d->module!=0;
    if(!module || !invalidate || !bt_wait_matches(ram,active) ||
        ram[0x2dffc/4]!=0x03e00008 ||
        ram[0xc0284/4]!=0x3c0e8013 || ram[0xc02a4/4]!=0x0c021f9e ||
        ram[0xc02c8/4]!=0x0c021ec0 || ram[0xc02ec/4]!=0x0c021ec0 ||
        ram[0xc04b4/4] || ram[BT_TEXT_CALL/4]!=(active?0x0c00b804U:0x0c0300a1U) ||
        ram[0x2e000/4]!=0x27bd0048 || ram[0x2e070/4]!=0x3c0e8004) goto stop;
    for(unsigned i=0;i<sizeof(bt_widget_calls)/sizeof(bt_widget_calls[0]);++i){
        const bk_dialogue_word *w=bt_widget_calls+i;
        if(ram[(module+w->offset)/4]!=(active?w->active:w->original)) goto stop;
    }
    for(unsigned i=0;i<sizeof(bt_text_body)/4;++i){
        const unsigned off=BT_TEXT_CODE+4*i;
        if(off==BT_TEXT_GATE ? ram[off/4]>(unsigned)active :
            ram[off/4]!=(active?bt_text_body[i]:0)) goto stop;
    }
    if(!active){
        for (unsigned i=0;i<2;++i)
            bt_text_write((char*)ram,bt_wait_poll[i],bt_wait_get,bt_wait_one,invalidate,cpu);
        memcpy(ram+BT_TEXT_CODE/4,bt_text_body,sizeof(bt_text_body));
        invalidate(cpu,0x80000000U+BT_TEXT_CODE,sizeof(bt_text_body));
        for(unsigned i=0;i<sizeof(bt_widget_calls)/sizeof(bt_widget_calls[0]);++i){
            const bk_dialogue_word *w=bt_widget_calls+i;
            bt_text_write((char*)ram,module+w->offset,w->original,w->active,invalidate,cpu);
        }
        bt_text_write((char*)ram,BT_TEXT_CALL,0x0c0300a1,0x0c00b804,invalidate,cpu);
    }
    d->module=module;
    /* A missed update can still run on the next VI. Never accumulate
     * multiple ticks or spin through pages after a stall. */
    if(d->phase) ram[BT_TEXT_GATE/4]=1;
    d->phase^=1U;
    return 1;
stop:
    bt_text_restore(d,ram,bytes,invalidate,cpu);
    d->module=d->phase=0;
    return 0;
}
#endif
