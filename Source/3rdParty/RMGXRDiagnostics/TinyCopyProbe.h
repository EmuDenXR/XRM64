#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Opt-in cross-renderer CPU-visible COPY diagnostics. No extra GPU readback,
// emulated memory writes, draw retention, image dumps or game-specific rules.
namespace rmgxr::diagnostics {
struct TinyCopySummary {
    unsigned copies=0, unique=0, pairs=0, minChanged=64, maxChanged=0;
    unsigned changedAtLeastHalf=0, invalid=0, dropped=0;
};
class TinyCopyProbe {
    std::array<std::uint32_t,64> addresses{};
    unsigned count=0, overflow=0, publications=0;
public:
    static const char* LogPath() {
        static const char* path=std::getenv("RMG_XR_TINY_COPY_PROBE_LOG");
        return path && path[0] ? path : nullptr;
    }
    void Record(std::uint32_t address, unsigned width, unsigned size,
                float x0,float y0,float x1,float y1) {
        if(width!=8 || size!=2 || x0!=0 || y0!=0 || x1!=8 || y1!=8) return;
        if(std::find(addresses.begin(),addresses.begin()+count,address)!=addresses.begin()+count) return;
        if(count==addresses.size()) {++overflow;return;}
        addresses[count++]=address;
    }
    TinyCopySummary Sample(const std::uint8_t* ram,std::size_t bytes) const {
        TinyCopySummary result;result.dropped=overflow;
        std::array<std::uint16_t,64> previous{},pixels{};
        std::array<std::uint64_t,64> hashes{};
        bool havePrevious=false;
        for(unsigned k=0;k<count;++k) {
            const auto base=addresses[k];
            if(!ram || (base&3) || std::uint64_t(base)+128>bytes) {++result.invalid;havePrevious=false;continue;}
            std::uint64_t hash=14695981039346656037ull;
            unsigned changed=0;
            for(unsigned i=0;i<64;++i) {
                std::memcpy(&pixels[i],ram+base+((i^1u)*2u),2);
                hash=(hash^pixels[i])*1099511628211ull;
                if(havePrevious && previous[i]!=pixels[i]) ++changed;
            }
            if(std::find(hashes.begin(),hashes.begin()+result.unique,hash)==hashes.begin()+result.unique)
                hashes[result.unique++]=hash;
            if(havePrevious) {
                ++result.pairs;result.minChanged=std::min(result.minChanged,changed);
                result.maxChanged=std::max(result.maxChanged,changed);
                result.changedAtLeastHalf+=changed>=32;
            }
            previous=pixels;havePrevious=true;++result.copies;
        }
        if(!result.pairs) result.minChanged=0;
        return result;
    }
    void Publish(const char* backend,const std::uint8_t* ram,std::size_t bytes) {
        const char* path=LogPath();
        if(path && count) {
            const auto s=Sample(ram,bytes);
            ++publications;
            if(publications<=20 || publications%120==0) {
                if(auto* f=std::fopen(path,"ab")) {
                    std::fprintf(f,"1.00G TINY-COPY backend=%s publication=%u copies=%u unique=%u pairs=%u changed-min=%u changed-max=%u half-or-more=%u invalid=%u dropped=%u\n",
                        backend,publications,s.copies,s.unique,s.pairs,s.minChanged,s.maxChanged,s.changedAtLeastHalf,s.invalid,s.dropped);
                    std::fclose(f);
                }
            }
        }
        count=overflow=0;
    }
};
inline TinyCopyProbe tinyCopyProbe;
}
