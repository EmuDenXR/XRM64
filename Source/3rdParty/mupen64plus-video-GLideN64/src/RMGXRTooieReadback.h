#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace rmgxr::tooie_readback {
// Developer opt-in. A buffered CPU colour copy lags by one use of the
// same surface. Never change GLideN64's saved setting or the eye images.
inline bool Enabled() {
    static const bool on=[] {
        const auto* value=std::getenv("RMG_XR_TOOIE_BUFFERED_COLOR");
        return value && !std::strcmp(value,"1");
    }();
    return on;
}
inline std::uint32_t Word(const std::uint8_t* mem, unsigned offset) {
    std::uint32_t value;
    std::memcpy(&value,mem+offset,sizeof(value));
    return value;
}
inline bool Title(const std::uint8_t* header) {
    return header && Word(header,16)==0xc2e9aa9aU && Word(header,20)==0x475d70aaU;
}
// Only the two complete 304x228 RGBA5551 main images observed in the
// US Spiral Mountain trace. Excludes the 8-bit mask and chunk reads.
inline bool Eligible(const std::uint8_t* ram,unsigned last,unsigned address,
                     unsigned width,unsigned height,unsigned size) {
    if (!ram || last<0x3fffff || width!=304 || height!=228 || size!=2 ||
        (address!=3916928 && address!=4055616)) return false;
    constexpr std::uint32_t waitCode[]={0x3c018008,0x03e00008,0xac24913c,
                                       0x3c028008,0x03e00008,0x8c42913c};
    if (Word(ram,0x132dc0)!=0x200af || Word(ram,0x127640) ||
        (Word(ram,0x128a10)&0xffff)!=0xffff || Word(ram,0x7913c)!=1 ||
        std::memcmp(ram+0x15178,waitCode,sizeof(waitCode))) return false;
    const auto slot=Word(ram,0x1354dc);
    if (slot>=8) return false;
    const auto player=Word(ram,0x135490+4*slot)-0x80000000U;
    if ((player&3) || player>last-0xa3) return false;
    const auto state=Word(ram,player+0xa0)-0x80000000U;
    return !(state&3) && state<=last-0x2b && ((Word(ram,state+0x28)>>16)&255)==1;
}
struct Request {
    unsigned address=0, frame=0;
    bool follows(Request previous) const {
        // A colour surface is normally reused every other swap.
        return address && address==previous.address && frame-previous.frame==2;
    }
};
inline thread_local Request request;
struct AutomaticCopy {
    Request saved = request;
    AutomaticCopy() { request = {}; }
    AutomaticCopy(const AutomaticCopy&) = delete;
    AutomaticCopy& operator=(const AutomaticCopy&) = delete;
    ~AutomaticCopy() { request = saved; }
};
} // namespace rmgxr::tooie_readback
