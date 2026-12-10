#include "../../Source/3rdParty/RMGXRDiagnostics/TinyCopyProbe.h"
#include <cassert>
#include <vector>
#include <iostream>
using namespace rmgxr::diagnostics;
int main(){
    std::vector<std::uint8_t> ram(256);
    TinyCopyProbe p;
    p.Record(0,8,2,0,0,8,8);p.Record(128,8,2,0,0,8,8);
    auto s=p.Sample(ram.data(),ram.size());
    assert(s.copies==2&&s.unique==1&&s.pairs==1&&s.maxChanged==0&&s.changedAtLeastHalf==0);
    for(unsigned i=0;i<32;++i){std::uint16_t v=0xfffc;std::memcpy(ram.data()+128+((i^1u)*2),&v,2);}
    s=p.Sample(ram.data(),ram.size());
    assert(s.unique==2&&s.minChanged==32&&s.maxChanged==32&&s.changedAtLeastHalf==1);
    // One fewer changed pixel must not cross the detector comparison threshold.
    std::uint16_t zero=0;std::memcpy(ram.data()+128+((31u^1u)*2),&zero,2);
    s=p.Sample(ram.data(),ram.size());assert(s.maxChanged==31&&s.changedAtLeastHalf==0);
    p.Record(128,8,2,0,0,8,8); // Same output is counted once per publication.
    assert(p.Sample(ram.data(),ram.size()).copies==2);
    p.Record(255,8,2,0,0,8,8);p.Record(256,8,2,0,0,8,8);
    s=p.Sample(ram.data(),ram.size());assert(s.invalid==2);
    TinyCopyProbe other;
    other.Record(0,320,2,0,0,8,8);other.Record(0,8,1,0,0,8,8);
    other.Record(0,8,2,1,0,8,8);assert(other.Sample(ram.data(),ram.size()).copies==0);
    for(unsigned i=0;i<65;++i)other.Record(i*128,8,2,0,0,8,8);
    s=other.Sample(ram.data(),ram.size());assert(s.dropped==1&&s.copies==2&&s.invalid==62);
    std::cout<<"Tiny COPY probe PASS: identical/changed32, byte swap, bounds, dedup, overflow and unrelated-target rejection\n";
}
