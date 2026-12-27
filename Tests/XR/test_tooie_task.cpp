#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrTooieTask.h"
#include <cassert>
#include <cstdio>
#include <vector>

int main()
{
    std::vector<uint32_t> mem(0x400000/4);
    auto *r=mem.data();
    uint32_t used=10;
    auto valid=[&](){return rmgxr_tooie_task(r,mem.size()*4,&used);};
    assert(!valid() && used==10);
    const uint32_t a=0x80159600U, b=0x80160cd0U;
    r[0x3f3f0/4]=1;
    r[0x7bcd0/4]=a;
    r[0x7bcd4/4]=b;
    r[0x3f420/4]=a;
    r[0x3f424/4]=819*8;
    r[(a-0x8000000cU)/4]=b-16;
    r[(b-0x8000000cU)/4]=b+3800*8;
    assert(valid() && used==819);
    r[0x3f420/4]=b;
    r[0x3f424/4]=3800*8;
    assert(valid() && used==3800);
    assert(!rmgxr_tooie_task(nullptr,mem.size()*4,&used));
    assert(!rmgxr_tooie_task(r,mem.size()*4,nullptr));
    for(unsigned bytes:{0U,0x7bcd7U,0x16838fU})
        assert(!rmgxr_tooie_task(r,bytes,&used));
    auto reject=[&](uint32_t addr,uint32_t invalid){
        auto &field=r[addr/4];
        const auto saved=field;
        field=invalid;
        assert(!valid()&&used==3800);
        field=saved;
    };
    reject(0x3f3f0,2); // audio
    reject(0x3f420,b+8);
    for(unsigned v:{0U,1U,3801U*8U,0xffffffffU}) reject(0x3f424,v);
    reject(0x7bcd0,0xfffffffcU);
    reject(0x7bcd0,4);
    reject(0x7bcd4,b-16);
    reject(a-0x8000000cU,b);
    reject(b-0x8000000cU,b);
    puts("Tooie graphics OSTask PASS");
}
