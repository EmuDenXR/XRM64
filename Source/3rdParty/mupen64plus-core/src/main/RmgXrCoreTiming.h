#ifndef RMGXR_CORE_TIMING_H
#define RMGXR_CORE_TIMING_H
#include <stdint.h>
#include <stdio.h>
#include <string.h>
enum { RMGXR_CT_HOOKS,RMGXR_CT_FRAME,RMGXR_CT_CHEATS,RMGXR_CT_LIMITER,RMGXR_CT_INPUT,RMGXR_CT_PAUSE,RMGXR_CT_NETPLAY,RMGXR_CT_PHASES };
typedef struct {
 FILE*file;uint64_t frequency,last,end,cpu,rsp,phase[RMGXR_CT_PHASES],tlb_maps,rsp_calls;unsigned frames,reports;
} rmgxr_core_timing;
static void rmgxr_ct_report(rmgxr_core_timing*s){
 static const char*names[]={"hooks","frame_callback","cheats","limiter","input","pause","netplay"};unsigned i;
 if(!s->file||!s->frames)return;
 if(s->reports++<256){double scale=1000.0/(double)s->frequency/s->frames;
  fprintf(s->file,"VI frames=%u between_vi_ms=%.4f rsp_subset_ms=%.4f rsp_calls=%.2f tlb_maps=%.2f",s->frames,s->cpu*scale,s->rsp*scale,(double)s->rsp_calls/s->frames,(double)s->tlb_maps/s->frames);
  for(i=0;i<RMGXR_CT_PHASES;++i)fprintf(s->file," %s_ms=%.4f",names[i],s->phase[i]*scale);
  fputc('\n',s->file);fflush(s->file);
 }
 s->frames=0;s->cpu=0;s->rsp=0;s->tlb_maps=0;s->rsp_calls=0;memset(s->phase,0,sizeof(s->phase));
}
static void rmgxr_ct_close(rmgxr_core_timing*s){if(s->file){rmgxr_ct_report(s);fclose(s->file);}memset(s,0,sizeof(*s));}
static void rmgxr_ct_open(rmgxr_core_timing*s,const char*path,uint64_t frequency,unsigned emumode,unsigned cpo,unsigned denom,const char*md5){
 rmgxr_ct_close(s);if(!path||!path[0]||!frequency)return;
 s->file=fopen(path,"w");if(!s->file)return;s->frequency=frequency;
 fprintf(s->file,"CORE-TIMING1.15K emumode=%u count_per_op=%u denom=%u md5=%s; between_vi includes RSP/video; rsp_subset is NOT additive\n",emumode,cpo,denom,md5?md5:"");fflush(s->file);
}
static void rmgxr_ct_enter(rmgxr_core_timing*s,uint64_t now){if(!s->file)return;if(s->end&&now>=s->end)s->cpu+=now-s->end;s->last=now;}
static void rmgxr_ct_mark(rmgxr_core_timing*s,unsigned phase,uint64_t now){if(!s->file)return;if(phase<RMGXR_CT_PHASES&&now>=s->last)s->phase[phase]+=now-s->last;s->last=now;}
static void rmgxr_ct_leave(rmgxr_core_timing*s,uint64_t now){if(!s->file)return;s->end=now;if(++s->frames>=60)rmgxr_ct_report(s);}
#endif
