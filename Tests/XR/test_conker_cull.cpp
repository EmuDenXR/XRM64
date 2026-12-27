#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrConkerCullTest.h"
#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrFramePacing.h"
#include "../../Source/3rdParty/mupen64plus-video-GLideN64/src/RMGXRConkerBatch.h"
#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrVisibilityPolicy.h"
#include <array>
#include <cassert>
#include <iostream>
static unsigned invalidations=0;
static void invalidate(void*,uint32_t address,size_t size){assert(!address&&!size);++invalidations;}
int main(int argc,char**){
 using rmgxr::conker::CanAppend;
 for(unsigned cmd=0;cmd<256;++cmd) {
    const bool tri4=cmd>=0x10 && cmd<=0x1f;
    assert(CanAppend(cmd,0x10,12,true,false,true)==tri4);
    assert(CanAppend(0x1f,cmd,60,true,false,true)==tri4);
 }
 assert(!CanAppend(16,17,12,false,false,true));
 assert(!CanAppend(16,17,12,true,true,true));
 assert(!CanAppend(16,17,12,true,false,false));
 assert(!CanAppend(16,17,0,true,false,true));
 assert(!CanAppend(16,17,63,true,false,true));
 assert(!CanAppend(16,17,84,true,false,true));
 for(unsigned flags=0;flags<16;flags++)
    assert(rmgxr::conker::Opaque(flags&1,flags&2,flags&4,flags&8)==(flags==1));
 assert(!CanAppend(16,17,~0U,true,false,true));
 uint64_t start=1000;
 auto recover=[&](double ms){return rmgxr_recover_lag(ms,&start,"1",nullptr,100,1,0);};
 assert(!recover(1)&&!recover(-50)&&!recover(-125.01)&&!recover(-1000));
 assert(!rmgxr_recover_lag(-65,&start,nullptr,nullptr,100,1,0));
 assert(!rmgxr_recover_lag(-65,&start,"0",nullptr,100,1,0));
 assert(!rmgxr_recover_lag(-65,&start,"1","0",100,1,0));
 assert(!rmgxr_recover_lag(-65,&start,"1","1",250,1,0));
 assert(!rmgxr_recover_lag(-65,&start,"1","1",100,0,0));
 assert(!rmgxr_recover_lag(-65,&start,"1","1",100,1,1));
 for(int hz : {50,60})for(int lag=51;lag<=125;++lag){
    uint64_t origin=100;
    assert(rmgxr_recover_lag(-lag,&origin,"1",nullptr,100,1,0));
    assert(origin==100u+lag-50);
    assert(3*1000./hz >= 50); // at most three VI periods of retained debt
 }
 assert(start==1000);
 assert(recover(-70.2)&&start==1021);
 assert(recover(-125)&&start==1096);
 assert(recover(-50.01)&&start==1097);
 assert(rmgxr_visibility_requested(nullptr,nullptr,"1","1"));
 assert(rmgxr_visibility_requested("1","1","1","1"));
 assert(!rmgxr_visibility_requested("0","1","1","1"));
 assert(!rmgxr_visibility_requested(nullptr,"0","1","1"));
 assert(!rmgxr_visibility_requested(nullptr,nullptr,"0","1"));
 assert(!rmgxr_visibility_requested(nullptr,nullptr,"1","0"));
 assert(!rmgxr_visibility_requested(nullptr,nullptr,nullptr,"1"));
 assert(!rmgxr_visibility_requested("",nullptr,"1","1"));

 if(argc>1){std::array<uint32_t,256> reference{};for(unsigned i=0;i<128;++i)assert(bool(std::cin>>std::hex>>reference[i]));
  const auto original=reference;rmgxr_conker_cull_state state{};
  assert(rmgxr_conker_cull_apply(&state,reference.data(),sizeof(reference),"00E2920665F2329B95797A7EAABC2390",1,invalidate,nullptr)==1);
  assert(reference[36]==0x4480e000U&&reference[38]==0x4480d800U&&invalidations==1);
  assert(rmgxr_conker_cull_apply(&state,reference.data(),sizeof(reference),"00E2920665F2329B95797A7EAABC2390",0,invalidate,nullptr)==3&&reference==original);
  std::cout<<"User ROM reference PASS: production fingerprint accepted; two local FPU load replacements and exact restoration; no ROM output saved\n";return 0;}

 std::array<uint32_t,1024> ram{};const size_t index=16;
 for(unsigned i=0;i<128;++i)ram[index+i]=0x90000000U+i;
 ram[index]=0x3c0a800d;ram[index+1]=0x8d4a3668;
 ram[index+2]=0x3c0b800d;ram[index+3]=0x8d6b366c;
 ram[index+36]=0xc43c35e0;ram[index+38]=0xc43b35e4;
 const auto original=ram;const uint32_t fingerprint=rmgxr_conker_window_hash(ram.data()+index);
 rmgxr_conker_cull_state state{};
 auto apply=[&](int requested){return rmgxr_conker_cull_transaction(&state,ram.data(),sizeof(ram),requested,fingerprint,invalidate,nullptr);};
 assert(apply(0)==0&&ram==original&&invalidations==0);
 assert(apply(1)==1&&invalidations==1&&state.offset==index*4);
 for(size_t i=0;i<ram.size();++i)assert(ram[i]==(i==index+36?0x4480e000U:i==index+38?0x4480d800U:original[i]));
 for(unsigned i=0;i<5000;++i)assert(apply(1)==2);assert(invalidations==1);
 assert(apply(0)==3&&ram==original&&invalidations==2);
 ram[index+36]=0x4480e000;state={};assert(apply(1)==1&&invalidations==3);assert(apply(0)==3&&ram==original);
 state={};ram[index+12]^=1;auto corrupt=ram;assert(apply(1)==0&&ram==corrupt);ram=original;
 state={};ram[index+38]=0;corrupt=ram;assert(apply(1)==0&&ram==corrupt);ram=original;
 std::copy(original.begin()+index,original.begin()+index+128,ram.begin()+256);state={};auto duplicated=ram;
 assert(apply(1)==-5&&ram==duplicated);ram=original;
 state={};const unsigned before=invalidations;
 assert(rmgxr_conker_cull_apply(&state,ram.data(),sizeof(ram),"wrong",1,invalidate,nullptr)==-1);
 assert(rmgxr_conker_cull_apply(&state,ram.data(),sizeof(ram),"00E2920665F2329B95797A7EAABC2390",1,invalidate,nullptr)==0);
 assert(ram==original&&invalidations==before);state={};
 assert(rmgxr_conker_cull_transaction(&state,ram.data(),sizeof(ram),1,fingerprint,nullptr,nullptr)==-3);
 assert(rmgxr_conker_cull_transaction(&state,ram.data(),32,1,fingerprint,invalidate,nullptr)==-3);
 state={SIZE_MAX,1,0};assert(apply(1)==1);assert(apply(0)==3&&ram==original);
 state={};ram.fill(0);assert(apply(1)==0&&state.retry==59);assert(apply(1)==0&&state.retry==58);
 std::cout<<"Conker cull transaction PASS: exactly two writes, one full alias-cache invalidation, 5000 stable ticks, restoration, partial repair, ROM/signature/bounds/ambiguity/null guards and unloaded-page throttling\n";
}
