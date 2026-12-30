#pragma once
#include <cstdint>
#include <cstring>

namespace rmgxr::texture {
// Repeated material changes can load the same bytes into different TMEM
// addresses. A few unaligned words select one slot, never prove identity.
// Always check the complete byte span AND seed before returning its CRC.
class TileCache {
    using Key = std::uint64_t;
    struct Slot {
        unsigned length = 0;
        Key seed, result;
        unsigned char data[4096];
    };
    Slot slots[64];
    static Key word(const unsigned char* p) {
        Key v;
        std::memcpy(&v,p,sizeof v);
        return v;
    }
public:
    static bool Accepts(unsigned n) { return n >= 128 && n <= 4096; }
    template<class Calculate>
    Key Read(Key seed,const void* ptr,unsigned n,Calculate calculate) {
        if (!Accepts(n)) return calculate(seed,ptr,n);
        const auto* p=static_cast<const unsigned char*>(ptr);
        const Key tag=word(p)+3*word(p+n/3)+5*word(p+2*n/3)+7*word(p+n-8)+n+seed;
        auto& slot=slots[(tag*0x9e3779b97f4a7c15ULL)>>58];
        if (slot.length==n && slot.seed==seed && !std::memcmp(slot.data,p,n))
            return slot.result;
        const auto result=calculate(seed,ptr,n);
        std::memcpy(slot.data,p,n);
        slot.seed=seed;
        slot.result=result;
        slot.length=n;
        return result;
    }
};
}
