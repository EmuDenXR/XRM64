#include "RMGXRTooieReadback.h"
#include <array>
#include <cassert>
#include <vector>
#include <iostream>

using namespace rmgxr::tooie_readback;
int main() {
    std::array<std::uint32_t,8> header{};
    header[4]=0xc2e9aa9a; header[5]=0x475d70aa;
    assert(Title(reinterpret_cast<const std::uint8_t*>(header.data())));
    header[5]++;
    assert(!Title(reinterpret_cast<const std::uint8_t*>(header.data())));
    std::vector<std::uint32_t> ram(0x400000/4);
    const std::uint32_t code[]={0x3c018008,0x03e00008,0xac24913c,0x3c028008,0x03e00008,0x8c42913c};
    std::memcpy(&ram[0x15178/4],code,sizeof(code));
    const auto* data=reinterpret_cast<const std::uint8_t*>(ram.data());
    ram[0x132dc0/4]=0x200af;
    ram[0x128a10/4]=0xffff;
    ram[0x7913c/4]=1;
    ram[0x135490/4]=0x80001000;
    ram[0x10a0/4]=0x80002000;
    ram[0x2028/4]=0x10000;
    auto active=[&]{return Eligible(data,0x3fffff,3916928,304,228,2);};
    assert(active() && Eligible(data,0x3fffff,4055616,304,228,2));
    assert(!Eligible(data,0x3fffff,3847488,304,228,1));
    assert(!Eligible(data,0x3fffff,3916928,304,220,2));
    assert(!Eligible(data,0x3ffff,3916928,304,228,2));
    for (unsigned offset : {0x15178,0x132dc0,0x127640,0x128a10,0x7913c,0x135490,0x10a0,0x2028}) {
        auto& value=ram[offset/4];
        const auto save=value;
        value=offset==0x128a10 ? 0 : 0xffffffff;
        assert(!active());
        value=save;
    }
    ram[0x1354dc/4]=8;
    assert(!active());
    const Request first{3916928,29}, next{3916928,31};
    assert(!first.follows({}) && next.follows(first));
    assert(!next.follows(next) && !next.follows({4055616,29}) && !next.follows({3916928,27}));
    {
        const AutomaticCopy outer;
        request=first;
        { const AutomaticCopy nested; assert(!request.address); }
        assert(request.address==first.address && request.frame==first.frame);
    }
    assert(!request.address);
    std::cout<<"Tooie readback title, surface, player and frame controls passed\n";
}
