#include "RmgXrPaperGeneral.h"
#include "RmgXrPaperGeneralData.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* Emulator CPU thread only. No saved-state serialization of patched code.
 * Original allocator words live in host memory, never distributed as ROM data. */
static struct {char md5[33];uint32_t original[42];int saved,installed,angular,tripped,warned,pending;unsigned save_wait;unsigned long long frames;} state;
static uint32_t hash_words(const uint32_t*p,size_t n){uint32_t h=2166136261U;size_t i;for(i=0;i<n;++i)h=(h^p[i])*16777619U;return h;}
static int identity(const char *m){return m&&!strcmp(m,rmgxr_paper_general_profile.rom_md5)&&!strcmp(m,state.md5);}
static void noop(void*u,uint32_t a,size_t n){(void)u;(void)a;(void)n;}
static unsigned half(const uint32_t*r,unsigned a){return(r[a/4]>>((a&2)?0:16))&65535U;}
static unsigned byte(const uint32_t*r,unsigned a){return((const unsigned char*)r)[a^3];}
void rmgxr_paper_general_begin(const char *md5){memset(&state,0,sizeof(state));if(md5&&strlen(md5)==32)memcpy(state.md5,md5,33);}
static int mainline_enabled(void){const char *p=getenv("RMG_XR_PAPER_WORLD_CULL");return p&&!strcmp(p,"1");}
int rmgxr_paper_general_selected(void){
 const char *on=getenv("RMG_XR_CULL_PROFILE"),*id=getenv("RMG_XR_CULL_PROFILE_ID"),*md5=getenv("RMG_XR_CULL_ROM_MD5"),*camera=getenv("RMG_XR_NATIVE_CAMERA"),*eyes=getenv("RMG_XR_DIRECT_EYES");
 const char *mainline=getenv("RMG_XR_PAPER_WORLD_CULL");
 if(mainline&&!strcmp(mainline,"0"))return 0;
 if(mainline_enabled()&&identity(state.md5)&&camera&&!strcmp(camera,"1")&&eyes&&!strcmp(eyes,"1"))return 1;
 return on&&!strcmp(on,"1")&&id&&!strcmp(id,rmgxr_paper_general_profile.id)&&md5&&!strcmp(md5,rmgxr_paper_general_profile.rom_md5)&&camera&&!strcmp(camera,"1")&&eyes&&!strcmp(eyes,"1");
}
int rmgxr_paper_general_state_blocked(const char *md5){const char*p=getenv("RMG_XR_PAPER_GENERAL_COMPARISON");return ((p&&!strcmp(p,"1"))||rmgxr_paper_general_selected())&&md5&&!strcmp(md5,rmgxr_paper_general_profile.rom_md5);}
static int queue_preflight(uint32_t*r,size_t bytes){
 size_t i;uint32_t h=2166136261U;
 if(!r||bytes<0x11D9B8U)return -3;
 if(!state.saved){if(hash_words(r+0x11D910/4,42)!=RMGXR_PAPER_GENERAL_QUEUE_ORIGINAL_HASH)return -2;return 0;}
 for(i=0;i<42;++i){uint32_t w=r[0x11D910/4+i];if(w==rmgxr_paper_general_queue_code[i])w=state.original[i];else if(w!=state.original[i])return -2;h=(h^w)*16777619U;}
 return h==RMGXR_PAPER_GENERAL_QUEUE_ORIGINAL_HASH?0:-2;
}
static void write_queue(uint32_t*r,int enabled,void(*invalidate)(void*,uint32_t,size_t),void*u){size_t i;for(i=0;i<42;++i){uint32_t w=enabled?rmgxr_paper_general_queue_code[i]:state.original[i];if(r[0x11D910/4+i]!=w){r[0x11D910/4+i]=w;invalidate(u,0x8011D910U+(uint32_t)i*4,4);}}}
static unsigned clear_markers(uint32_t*r,size_t bytes){
 unsigned i,n=0;if(bytes<0x2BAE00U)return 0;
 /* The actual three constructor-owned lists, not arbitrary guest pointers. */
 for(i=0;i<3;++i)if(r[0x1533A0/4+i]!=RMGXR_PAPER_GENERAL_TASK_BASE+i*4096U)return 0;
 for(i=0;i<3;++i){uint32_t pos=(RMGXR_PAPER_GENERAL_TASK_BASE-0x80000000U)/4+i*1024+255*4,f=r[pos];if((f&0xFFFF0000U)==RMGXR_PAPER_GENERAL_QUEUE_MARKER&&(f&0xFFU)==(f&0x23U)&&(f&1)){++n;r[pos]=f&~RMGXR_PAPER_GENERAL_QUEUE_MARKER;}}
 return n;
}
int rmgxr_paper_general_dma(uint32_t*r,size_t bytes,uint32_t dram,uint32_t cart,uint32_t length,const char*md5,int requested,void(*invalidate)(void*,uint32_t,size_t),void*u){
 uint32_t *probe;int result,q;
 if(!requested)return 0;
 if(!identity(md5))return -1;
 if(cart<0xA5DD0U||cart>0xE79B0U||length>0xE79B0U-cart||dram<0x10F6D0U||cart-0xA5DD0U!=dram-0x10F6D0U||dram>=0x11D9B8U||length<0x11D9B8U-dram)return 0;
 if(!invalidate||bytes>0x800000U)return -3;
 q=queue_preflight(r,bytes);if(q<0)return q;
 if(r[0x116B90/4]!=0x27BDFF10U)return -2;
 /* Prove both windows before the first actual guest write. Allocation is only
  * at the boot DMA boundary, and failure leaves guest RAM unchanged. */
 probe=(uint32_t*)malloc(bytes);if(!probe)return -3;memcpy(probe,r,bytes);
 result=rmgxr_cull_apply(&rmgxr_paper_general_profile,probe,bytes,md5,!state.tripped,noop,NULL);free(probe);if(result<0)return result;
 if(!state.saved){memcpy(state.original,r+0x11D910/4,sizeof(state.original));state.saved=1;}
 result=rmgxr_cull_apply(&rmgxr_paper_general_profile,r,bytes,md5,!state.tripped,invalidate,u);if(result<0)return result;
 write_queue(r,1,invalidate,u);state.installed=1;state.angular=!state.tripped;state.pending=0;
 return state.tripped?4:1;
}
int rmgxr_paper_general_restore(uint32_t*r,size_t bytes,const char*md5,int keep_queue,void(*invalidate)(void*,uint32_t,size_t),void*u){
 int result,q;if(!identity(md5)||!state.installed)return 0;if(!invalidate)return -3;q=queue_preflight(r,bytes);if(q<0)return q;
 result=rmgxr_cull_apply(&rmgxr_paper_general_profile,r,bytes,md5,0,invalidate,u);if(result<0)return result;
 state.angular=0;if(!keep_queue){write_queue(r,0,invalidate,u);clear_markers(r,bytes);state.installed=0;}return 3;
}
void rmgxr_paper_general_tick(uint32_t*r,size_t bytes,const char*md5,void(*invalidate)(void*,uint32_t,size_t),void*u,void(*emit)(const char*)){
 unsigned area,map,context,last,overflow=0;char line[768];int original,patched,queue;
 const char *flag=getenv("RMG_XR_PAPER_GENERAL_COMPARISON");
 if(!((flag&&!strcmp(flag,"1"))||rmgxr_paper_general_selected())||!identity(md5)||!emit||!r||bytes<0x1533B4U||bytes>0x800000U)return;
 ++state.frames;area=half(r,0x740AA);map=half(r,0x740B0);context=byte(r,0x74094);last=r[0x14B7F0/4];
 original=hash_words(r+0x116B90/4,1089)==rmgxr_paper_general_profile.fingerprint;
 patched=hash_words(r+0x116B90/4,1089)==RMGXR_PAPER_GENERAL_MODEL_HASH;
 queue=hash_words(r+0x11D910/4,42)==RMGXR_PAPER_GENERAL_QUEUE_HASH;
 if(state.installed&&queue)overflow=clear_markers(r,bytes);
 if(overflow&&!state.tripped){int restored;state.tripped=1;restored=rmgxr_paper_general_restore(r,bytes,md5,1,invalidate,u);snprintf(line,sizeof(line),"PAPER-GENERAL CAPACITY_FALLBACK area=%u map=%u markedLists=%u restore=%d status=%s; at least one late draw omitted in triggering frame; queue protector retained; not approval",area,map,overflow,restored,restored==3?"ANGULAR_RESTORED_FOR_SESSION":"RESTORE_REFUSED_STOP");emit(line);if(restored==3){patched=0;original=1;}}
 if(state.installed&&!queue&&patched&&invalidate){int result=rmgxr_cull_apply(&rmgxr_paper_general_profile,r,bytes,md5,0,invalidate,u);if(result>=0){state.angular=0;state.tripped=1;patched=0;original=1;}}
 if(state.installed&&(!queue||(!original&&!patched))&&!state.warned){state.warned=1;emit("PAPER-GENERAL REFUSED foreign resident code; stop this trial; no blind overwrite or guessed restoration");}
 if((state.frames%120)==1){const char *status=state.tripped?"CAPACITY_FALLBACK":patched&&queue&&state.angular?(context==0&&r[0x1512CC/4]==0x80151770U?"WORLD_ELIGIBLE":"ACTIVE_CODE_WAITING_WORLD"):original?"CPU_OFF_OR_WAITING":"WAITING_ENGINE";
  snprintf(line,sizeof(line),"PAPER-GENERAL %s area=%u map=%u context=%u worldList=%u lastExecutedTasks=%u softLimit=128 capacity=256 queueProtector=%u; WORLD static bounds models only; Z/W/hidden/simulation preserved; later models can retain original culling; not a pixel-visibility claim",status,area,map,context,r[0x1512CC/4]==0x80151770U,last,queue);emit(line);}
}

#include "RmgXrPaperState.inc"
