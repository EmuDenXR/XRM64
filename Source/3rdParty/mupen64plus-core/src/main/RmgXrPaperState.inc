/* Included after the profile implementation; host state stays on the CPU
 * thread. Native serialization transforms only an owned snapshot, never live
 * guest instructions/registers. No original ROM routine payload is embedded. */
#include "RmgXrPaperState.h"
static uint32_t paper_le32(const unsigned char*p){return(uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void paper_put32(unsigned char*p,uint32_t v){unsigned i;for(i=0;i<4;++i)p[i]=(unsigned char)(v>>(8*i));}
static uint32_t paper_meta_hash(const unsigned char*p){unsigned i;uint32_t h=2166136261U;for(i=0;i<24;++i)h=(h^p[i])*16777619U;return h;}
static int paper_protected(uint32_t pc){pc&=0x1FFFFFFFU;return(pc>=0x116B90U&&pc<0x117C94U)||(pc>=0x11D910U&&pc<0x11D9B8U);}
static int paper_zero(const uint32_t*r,size_t a,size_t n){size_t i;for(i=0;i<n;++i)if(r[a/4+i])return 0;return 1;}
/* 1 original, 2 exact own code, 0 not resident/foreign. Both windows must agree
 * with a full known signature; no normalization of arbitrary instruction words. */
static int paper_model_kind(const uint32_t*r){uint32_t h=hash_words(r+0x116B90/4,1089);return h==rmgxr_paper_general_profile.fingerprint?1:h==RMGXR_PAPER_GENERAL_MODEL_HASH?2:0;}
static int paper_queue_kind(const uint32_t*r){uint32_t h=hash_words(r+0x11D910/4,42);return h==RMGXR_PAPER_GENERAL_QUEUE_ORIGINAL_HASH?1:h==RMGXR_PAPER_GENERAL_QUEUE_HASH?2:0;}
static int paper_queue_ready(const uint32_t*r){unsigned i;if(r[0x1533AC/4]>2U)return 0;for(i=0;i<3;++i)if(r[0x1533A0/4+i]!=RMGXR_PAPER_GENERAL_TASK_BASE+i*4096U)return 0;return 1;}
static int paper_native_host(void){const uint32_t one=1;return *(const unsigned char*)&one==1;}
static int paper_state_identity(const char*m){if(!m||strcmp(m,rmgxr_paper_general_profile.rom_md5))return 0;return identity(m)?1:-1;}
void rmgxr_paper_state_job_done(void){state.save_wait=0;}
static int paper_shape(const uint32_t*r,size_t bytes){
 unsigned i;if(!r||bytes<0x2BAE00U||bytes>0x800000U)return -3;
 if(r[0x1533B0/4]>256U)return -10;
 if(r[0x1533B0/4]){if(r[0x1533AC/4]>2U)return -10;for(i=0;i<3;++i)if(r[0x1533A0/4+i]!=RMGXR_PAPER_GENERAL_TASK_BASE+i*4096U)return -10;}
 return 0;
}
int rmgxr_paper_general_seed_rom(const unsigned char*rom,size_t bytes){
 unsigned i;uint32_t q[42];if(!identity(state.md5)||!rom||bytes<0xB40B8U)return 0;
 for(i=0;i<42;++i){const unsigned char*p=rom+0xB4010U+i*4;q[i]=(uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];}
 if(hash_words(q,42)!=RMGXR_PAPER_GENERAL_QUEUE_ORIGINAL_HASH)return -2;
 memcpy(state.original,q,sizeof(q));state.saved=1;return 1;
}
int rmgxr_paper_state_ready(const uint32_t*r,size_t bytes,const char*md5,uint32_t pc,uint32_t ra){
 int m,q,result,id=paper_state_identity(md5);if(id!=1)return id;if(!paper_native_host())return -13;result=paper_shape(r,bytes);if(result<0)return result;
 m=paper_model_kind(r);q=paper_queue_kind(r);
 if(((!m||!q)&&!(paper_zero(r,0x116B90,1089)&&paper_zero(r,0x11D910,42)))||paper_protected(pc)||paper_protected(ra)||(m&&(r[0x1533B0/4]||!paper_queue_ready(r)))){
  if(++state.save_wait>4096U){state.save_wait=0;return -11;}return state.save_wait==1?3:2;
 }
 state.save_wait=0;return 1;
}
static int paper_canonical(uint32_t*r,size_t bytes,unsigned*flags){
 int m=paper_model_kind(r),q=paper_queue_kind(r),result;*flags=state.tripped?1U:0U;
 if(!m||!q){if(paper_zero(r,0x116B90,1089)&&paper_zero(r,0x11D910,42))return 0;return -2;}
 if(q==2&&!state.saved)return -8;
 result=rmgxr_cull_apply(&rmgxr_paper_general_profile,r,bytes,state.md5,0,noop,NULL);if(result<0)return result;
 if(q==2)memcpy(r+0x11D910/4,state.original,sizeof(state.original));
 if(clear_markers(r,bytes))*flags|=1U;
 *flags|=2U;return 1;
}
int rmgxr_paper_state_snapshot(uint32_t*r,size_t bytes,const char*md5,unsigned char*meta){
 unsigned flags;int result,id=paper_state_identity(md5);if(id!=1)return id;if(!paper_native_host())return -13;if(!meta)return -3;
 result=paper_shape(r,bytes);if(result<0)return result;
 if(r[0x1533B0/4])return -9;
 if(paper_model_kind(r)&&!paper_queue_ready(r))return -10;
 result=paper_canonical(r,bytes,&flags);if(result<0)return result;
 memset(meta,0,32);memcpy(meta,"RMGXPST1",8);paper_put32(meta+8,1);paper_put32(meta+12,flags);paper_put32(meta+16,RMGXR_PAPER_GENERAL_MODEL_HASH);paper_put32(meta+20,RMGXR_PAPER_GENERAL_QUEUE_HASH);paper_put32(meta+24,paper_meta_hash(meta));return 1;
}
int rmgxr_paper_state_preload(unsigned char*body,size_t bytes,const char*md5,const unsigned char*meta,unsigned*out){
 unsigned flags=0,canonical=0;uint32_t pc,ra;uint32_t*r;int m,q,result,tag=0,id=paper_state_identity(md5);
 if(out)*out=0;
 if(id!=1)return id;
 if(!paper_native_host())return -13;
 if(!body||!out||bytes<RMGXR_PAPER_STATE_PC+16U)return -3;
 if(meta&&!memcmp(meta,"RMGXPST",7)){
  if(memcmp(meta,"RMGXPST1",8)||paper_le32(meta+8)!=1||paper_le32(meta+16)!=RMGXR_PAPER_GENERAL_MODEL_HASH||paper_le32(meta+20)!=RMGXR_PAPER_GENERAL_QUEUE_HASH||paper_le32(meta+24)!=paper_meta_hash(meta)||paper_le32(meta+28)||paper_le32(meta+12)>3U)return -12;
  flags=paper_le32(meta+12);tag=1;
 }
 r=(uint32_t*)(body+RMGXR_PAPER_STATE_RAM);result=paper_shape(r,0x800000U);if(result<0)return result;
 pc=paper_le32(body+RMGXR_PAPER_STATE_PC);ra=paper_le32(body+RMGXR_PAPER_STATE_RA);m=paper_model_kind(r);q=paper_queue_kind(r);
 /* Original legacy states can resume inside original functions. Reapplication
  * waits. Unknown patched mid-function/busy states have no register migration. */
 if((tag||m==2||q==2)&&(paper_protected(pc)||paper_protected(ra)||r[0x1533B0/4]))return -9;
 if(tag&&(m==2||q==2))return -12;
 if(tag&&m&&!paper_queue_ready(r))return -10;
 result=paper_canonical(r,0x800000U,&canonical);if(result<0)return result;
 *out=flags|(canonical&1U)|4U;return 1;
}
void rmgxr_paper_state_loaded(const char*md5,unsigned flags,void(*invalidate)(void*,uint32_t,size_t),void*u){
 if(!identity(md5)||!(flags&4U))return;
 state.tripped=state.tripped||!!(flags&1U);state.installed=0;state.angular=0;state.warned=0;state.frames=0;state.save_wait=0;state.pending=rmgxr_paper_general_selected();
 /* Existing native loader invalidates all compiled code via set_pc. Explicit
  * aliases additionally establish the profile window's cache boundary. */
 if(invalidate){invalidate(u,0x80116B90U,4356);invalidate(u,0xA0116B90U,4356);invalidate(u,0x8011D910U,168);invalidate(u,0xA011D910U,168);}
}
void rmgxr_paper_state_boundary(uint32_t*r,size_t bytes,const char*md5,uint32_t pc,uint32_t ra,void(*invalidate)(void*,uint32_t,size_t),void*u,void(*emit)(const char*)){
 int result;if(!state.pending||!identity(md5)||!rmgxr_paper_general_selected()||!r||bytes<0x1533B4U||paper_protected(pc)||paper_protected(ra)||r[0x1533B0/4])return;
 if(paper_model_kind(r)!=1||paper_queue_kind(r)!=1||!paper_queue_ready(r))return;
 /* Reuse the same full two-window preflight at a proven CPU safe point. This
  * is resident state reapplication, not a claim that a DMA occurred. */
 result=rmgxr_paper_general_dma(r,bytes,0x10F6D0U,0xA5DD0U,0x41BE0U,md5,1,invalidate,u);
 if(result>0){state.pending=0;if(emit)emit(result==4?"PAPER-GENERAL CAPACITY_FALLBACK state load: original angular path retained; bounded allocator restored":"PAPER-GENERAL APPLIED id=paper-usa-world-model-angle revision=1 ROM=A722F8161FF489943191330BF8416496 source=STATE_SAFE_BOUNDARY; both signatures verified; not approval");}
 else if(result<0){state.pending=0;if(emit)emit("PAPER-GENERAL REFUSED state reapplication signature/cache guard; original loaded state retained");}
}
const char*rmgxr_paper_state_reason(int r){switch(r){case -1:return "Paper ROM/session identity mismatch; reopen exact ROM";case -2:return "resident engine signature unknown; no state/device mutation";case -3:return "invalid state size/cache boundary";case -8:return "original allocator unavailable; reopen exact ROM";case -9:return "patched/claimed-canonical state is inside a changed function or has queued draws; no safe register migration";case -10:return "invalid task count/index/list pointers";case -11:return "safe save point not reached after 4096 interrupts; retry after engine/room transition";case -12:return "unsupported/corrupt Paper state metadata or noncanonical payload";case -13:return "Paper native-state canonicalization currently requires a little-endian host";default:return "Paper state guard refused";}}
