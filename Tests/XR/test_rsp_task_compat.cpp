#include <cassert>
#include <cstdint>
#include <memory>
#include <array>
#include <vector>
#include <iostream>
extern "C" {
#include "../../Source/3rdParty/mupen64plus-core/src/device/rcp/rsp/rsp_core.c"
}
static std::vector<std::pair<int,unsigned>> events;
static rsp_core* current=nullptr;static unsigned calls=0,unprotected=0,protectedCalls=0;static bool yieldTask=false;static unsigned pluginReturn=0xffffffffU;static unsigned completionBits=SP_STATUS_HALT|SP_STATUS_BROKE|SP_STATUS_TASKDONE;static bool pluginIRQ=true;
extern "C" {
rsp_plugin_functions rsp{};
int rmgxr_core_timing_active=0;
uint64_t rmgxr_core_timing_rsp_begin(void){return 1;}
void rmgxr_core_timing_rsp_end(uint64_t){}
void cp0_update_count(r4300_core*){}
void protect_framebuffers(fb*){++protectedCalls;}
void unprotect_framebuffers(fb*){++unprotected;}
void pre_framebuffer_read(fb*,uint32_t){}
void post_framebuffer_write(fb*,uint32_t,uint32_t){}
void add_interrupt_event(cp0*,int type,unsigned delay){events.emplace_back(type,delay);}
unsigned*get_event(const interrupt_queue*,int type){for(auto&e:events)if(e.first==type)return &e.second;return nullptr;}
void remove_event(interrupt_queue*,int type){for(auto i=events.begin();i!=events.end();++i)if(i->first==type){events.erase(i);break;}}
void raise_rcp_interrupt(mi_controller*mi,uint32_t bits){mi->regs[MI_INTR_REG]|=bits;}
void signal_rcp_interrupt(mi_controller*mi,uint32_t bits){mi->regs[MI_INTR_REG]|=bits;}
void clear_rcp_interrupt(mi_controller*mi,uint32_t bits){mi->regs[MI_INTR_REG]&=~bits;}
void DebugMessage(int,const char*,...){}
}
static unsigned echoPlugin(unsigned budget){
 assert(budget==0xffffffffU);assert((current->regs2[SP_PC_REG]&~0xfffU)==0);++calls;
 if(!yieldTask){current->regs[SP_STATUS_REG]|=completionBits;if(pluginIRQ)current->mi->regs[MI_INTR_REG]|=MI_INTR_SP;}
 current->regs2[SP_PC_REG]=0x320;return pluginReturn;
}
int main(){
 auto cpu=std::make_unique<r4300_core>();mi_controller mi{};rdp_core dp{};rsp_core sp{};std::array<uint32_t,1024>mem{};
 mi.r4300=cpu.get();sp.mi=&mi;sp.dp=&dp;sp.mem=mem.data();current=&sp;rsp.doRspCycles=echoPlugin;
 for(unsigned bits:{unsigned(SP_STATUS_HALT|SP_STATUS_BROKE|SP_STATUS_TASKDONE),unsigned(SP_STATUS_BROKE|SP_STATUS_TASKDONE),unsigned(SP_STATUS_HALT)})for(unsigned returned:{0U,1U,0xffffffffU})for(unsigned type:{1U,2U,7U}){
  completionBits=bits;
  pluginReturn=returned;
  events.clear();mi.regs[MI_INTR_REG]=0;sp.regs[SP_STATUS_REG]=SP_STATUS_INTR_BREAK;sp.rsp_wait=0;sp.regs2[SP_PC_REG]=0xabcd0123;mem[0xfc0/4]=type;yieldTask=false;unsigned before=calls;
  do_SP_Task(&sp);assert(calls==before+1);assert(sp.regs2[SP_PC_REG]==0xabcd0320);auto*pending=get_event(nullptr,SP_INT);assert(pending&&*pending==(type==1?1000:type==2?4000:0));assert(!get_event(nullptr,RSP_TSK_EVT));
  for(unsigned i=0;i<8800;++i){clear_rsp_wait(&sp,WAIT_PENDING_DP_SYNC);write_rsp_regs(&sp,SP_STATUS_REG*4,SP_SET_SIG0,~0U);}assert(calls==before+1);
  remove_event(nullptr,SP_INT);rsp_interrupt_event(&sp);assert(sp.regs[SP_STATUS_REG]&SP_STATUS_HALT);assert(mi.regs[MI_INTR_REG]&MI_INTR_SP);
 }
 events.clear();mi.regs[MI_INTR_REG]=0;sp.rsp_wait=0;sp.regs[SP_STATUS_REG]=SP_STATUS_INTR_BREAK;mem[0xfc0/4]=1;yieldTask=true;unsigned before=calls;
 do_SP_Task(&sp);assert(!sp.first_run);assert(*get_event(nullptr,SP_INT)==1000);
 for(unsigned i=0;i<8800;++i){do_SP_Task(&sp);clear_rsp_wait(&sp,WAIT_PENDING_DP_SYNC);write_rsp_regs(&sp,SP_STATUS_REG*4,SP_SET_SIG0,~0U);}assert(calls==before+1);
 yieldTask=false;remove_event(nullptr,SP_INT);rsp_interrupt_event(&sp);assert(calls==before+2);assert(*get_event(nullptr,SP_INT)==1000);assert(sp.first_run);
 remove_event(nullptr,SP_INT);rsp_interrupt_event(&sp);assert(sp.regs[SP_STATUS_REG]&SP_STATUS_HALT);
 before=calls;do_SP_Task(&sp);assert(calls==before);
 mi.regs[MI_INTR_REG]=0;write_rsp_regs(&sp,SP_STATUS_REG*4,SP_CLR_HALT,~0U);assert(calls==before+1);
 // Completion without IRQ must preserve HALT for CPU polling.
 events.clear();sp.first_run=1;sp.rsp_wait=0;sp.regs[SP_STATUS_REG]=0;mi.regs[MI_INTR_REG]=0;pluginIRQ=false;completionBits=SP_STATUS_HALT|SP_STATUS_BROKE;
 before=calls;do_SP_Task(&sp);assert(calls==before+1);assert(!get_event(nullptr,SP_INT));assert(sp.regs[SP_STATUS_REG]&SP_STATUS_HALT);do_SP_Task(&sp);assert(calls==before+1);
 pluginIRQ=true;
 events.clear();sp.rsp_wait=0;sp.regs[SP_STATUS_REG]=SP_STATUS_INTR_BREAK;mi.regs[MI_INTR_REG]=MI_INTR_DP;dp.dpc_regs[DPC_STATUS_REG]=DPC_STATUS_FREEZE;dp.do_on_unfreeze=0;
 unsigned u=unprotected,p=protectedCalls;do_SP_Task(&sp);assert(dp.do_on_unfreeze&DELAY_DP_INT);assert(!get_event(nullptr,DP_INT));assert(unprotected==u+1&&protectedCalls==p+1);
 std::cout<<"RSP task compatibility PASS:production scheduler/echo plugin, full budget, graphics/audio/other IRQ timing, zero self events, irrelevant writes no replay, yielded continuation, HALT/start and frozen DP handling\n";
}
