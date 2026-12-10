#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrConkerSkySectors.h"
#include <array>
#include <cassert>
#include <iostream>
#include <vector>
static unsigned invalidations=0;
static void invalidate(void*,uint32_t address,size_t bytes){assert(!address&&!bytes);++invalidations;}
int main(int argc,char**){
 const char*md5="00E2920665F2329B95797A7EAABC2390";
 if(argc>1){
  std::array<uint32_t,2048>ram{};
  for(const auto*p:{&rmgxr_conker_sky_allocator,&rmgxr_conker_sky_sector,&rmgxr_conker_sky_horizontal}){
   for(unsigned i=0;i<128;++i)assert(bool(std::cin>>std::hex>>ram[64+i]));const auto original=ram;
   // Supply a mapping whose virtual start equals the routine for this fixture.
   assert(rmgxr_conker_sky_page(ram.data(),sizeof(ram),md5,p->vram,p->vram+511,256,p,1,invalidate,nullptr)==1);
   for(unsigned j=0;j<p->count;++j)assert(ram[64+p->index[j]]==p->replacement[j]);
   assert(rmgxr_conker_sky_page(ram.data(),sizeof(ram),md5,p->vram,p->vram+511,256,p,0,invalidate,nullptr)==1&&ram==original);
  }
  std::cout<<"Actual local ROM PASS: allocator/sector fingerprints, exact guarded instruction transactions and restoration; no game data written\n";return 0;
 }
 std::array<uint32_t,2048>ram{};
 for(auto p:{rmgxr_conker_sky_allocator,rmgxr_conker_sky_sector,rmgxr_conker_sky_horizontal}){
  const auto start=p.vram&~4095U;const unsigned at=(p.vram-start)/4;
  for(unsigned i=0;i<128;++i)ram[at+i]=0x90000000U+i;
  for(unsigned j=0;j<p.count;++j)ram[at+p.index[j]]=p.original[j];p.fingerprint=rmgxr_conker_sky_hash(ram.data()+at,&p);
  const auto original=ram;unsigned before=invalidations;
  auto apply=[&](int enabled){return rmgxr_conker_sky_page(ram.data(),sizeof(ram),md5,start,start+4095,0,&p,enabled,invalidate,nullptr);};
  assert(apply(0)==2&&ram==original&&invalidations==before);assert(apply(1)==1&&invalidations==before+1);
  for(unsigned i=0;i<ram.size();++i){uint32_t expected=original[i];for(unsigned j=0;j<p.count;++j)if(i==at+p.index[j])expected=p.replacement[j];assert(ram[i]==expected);}
  for(unsigned i=0;i<5000;++i)assert(apply(1)==2);assert(invalidations==before+1);
  assert(apply(0)==1&&ram==original&&invalidations==before+2);
  ram[at+8]^=1;auto corrupt=ram;assert(apply(1)==-3&&ram==corrupt);ram=original;
  assert(rmgxr_conker_sky_page(ram.data(),sizeof(ram),"other",start,start+4095,0,&p,1,invalidate,nullptr)==-1);
  assert(rmgxr_conker_sky_page(ram.data(),sizeof(ram),md5,start,start+4095,2,&p,1,invalidate,nullptr)==-2);
  assert(rmgxr_conker_sky_page(ram.data(),sizeof(ram),md5,start,start+4095,8192,&p,1,invalidate,nullptr)==-2);
  assert(rmgxr_conker_sky_page(ram.data(),sizeof(ram),md5,start+4096,start+8191,0,&p,1,invalidate,nullptr)==0);
  assert(rmgxr_conker_sky_page(ram.data(),sizeof(ram),md5,start,start+4095,0,&p,1,nullptr,nullptr)==-2);
  assert(ram==original);
 }
 std::vector<uint32_t>dram(0x200000);
 assert(!rmgxr_conker_sky_capacity(dram.data(),dram.size()*sizeof(uint32_t)));
 for(unsigned count=0;count<4;++count){
  dram[0x82fa0/4]=count;const unsigned stride=(count==1?448:304)*16*4;
  for(unsigned i=0;i<=count;++i){dram[(0xdbe88+i*8)/4]=0x80200000+i*0x20000;dram[(0xdbe8c+i*8)/4]=0x80200000+i*0x20000+stride;}
  assert(rmgxr_conker_sky_capacity(dram.data(),dram.size()*sizeof(uint32_t)));
  dram[0xdbe8c/4]-=stride*3/4;assert(!rmgxr_conker_sky_capacity(dram.data(),dram.size()*sizeof(uint32_t)));dram[0xdbe8c/4]+=stride*3/4;
  dram[0xdbe8c/4]^=1;assert(!rmgxr_conker_sky_capacity(dram.data(),dram.size()*sizeof(uint32_t)));dram[0xdbe8c/4]^=1;
 }
 dram[0x82fa0/4]=2;dram[(0xdbe88+8)/4]=dram[0xdbe88/4];dram[(0xdbe8c+8)/4]=dram[0xdbe8c/4];assert(!rmgxr_conker_sky_capacity(dram.data(),dram.size()*sizeof(uint32_t)));
 dram[0x82fa0/4]=1;dram[0xdbe88/4]=0x807ff000;dram[0xdbe8c/4]=0x80806000;assert(!rmgxr_conker_sky_capacity(dram.data(),dram.size()*sizeof(uint32_t)));
 dram[0x82fa0/4]=4;assert(!rmgxr_conker_sky_capacity(dram.data(),dram.size()*sizeof(uint32_t)));
 // Exact runtime metadata: index0 means one camera, with a304-vertex x4 bank.
 dram.assign(dram.size(),0);dram[0x82fa0/4]=0;dram[0xdbe88/4]=0x80202110;dram[0xdbe8c/4]=0x80206d10;assert(rmgxr_conker_sky_capacity(dram.data(),dram.size()*sizeof(uint32_t)));
 dram[0xdbe88/4]=0x801fb3f0;dram[0xdbe8c/4]=0x801fc6f0;assert(!rmgxr_conker_sky_capacity(dram.data(),dram.size()*sizeof(uint32_t)));
 assert(!rmgxr_conker_sky_capacity(nullptr,0));
 std::cout<<"Conker sky guard PASS: mapped-page fingerprint/alias invalidation/idempotence/restoration/wrong-ROM/bounds; expanded bank stride and non-overlap, old/missing/out-of-RAM capacity refused\n";
}
