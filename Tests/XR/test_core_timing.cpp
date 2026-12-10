#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrCoreTiming.h"
#include <cassert>
#include <fstream>
#include <sstream>
#include <iostream>
int main(){
 rmgxr_core_timing s={0};rmgxr_ct_open(&s,nullptr,1000,2,1,0,"TEST");rmgxr_ct_enter(&s,10);rmgxr_ct_mark(&s,0,20);rmgxr_ct_leave(&s,30);assert(!s.file&&!s.frames&&!s.cpu);
 const char*path="Tests/XR/results/core-timing-fixture.log";rmgxr_ct_open(&s,path,1000,2,1,0,"TEST");assert(s.file);s.end=100;
 for(unsigned i=0;i<60;++i){uint64_t t=100+i*50;rmgxr_ct_enter(&s,t+20);for(unsigned p=0;p<RMGXR_CT_PHASES;++p)rmgxr_ct_mark(&s,p,t+21+p);s.rsp+=5;++s.rsp_calls;s.tlb_maps+=17;rmgxr_ct_leave(&s,t+50);}
 assert(s.frames==0&&s.reports==1);rmgxr_ct_close(&s);
 std::ifstream f(path);std::stringstream text;text<<f.rdbuf();assert(text.str().find("emumode=2 count_per_op=1")!=std::string::npos);assert(text.str().find("between_vi_ms=20.0000 rsp_subset_ms=5.0000 rsp_calls=1.00 tlb_maps=17.00")!=std::string::npos);assert(text.str().find("hooks_ms=1.0000")!=std::string::npos);f.close();
 rmgxr_ct_open(&s,path,1000,2,1,0,"TEST");for(unsigned i=0;i<60*270;++i){rmgxr_ct_enter(&s,i);rmgxr_ct_leave(&s,i+1);}rmgxr_ct_close(&s);
 std::ifstream bounded(path);std::string line;unsigned lines=0;while(std::getline(bounded,line))++lines;assert(lines==257);
 std::cout<<"Core timing PASS:unarmed no writes/counters, exact phase durations, RSP subset, map counts, effective config metadata, bounded256reports and lifecycle reset\n";
}
