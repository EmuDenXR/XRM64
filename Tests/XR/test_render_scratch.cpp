#include "../../Source/3rdParty/mupen64plus-video-GLideN64/src/RMGXRSoftwareScratch.h"
#include <cassert>
#include <cstdint>
#include <iostream>

int main()
{
    using Pool = rmgxr::software_scratch::Pool<std::uint32_t, int>;
    Pool pool;
    std::vector<int> localClip;
    {
        Pool::Lease outer(pool, true);
        assert(outer.Shared());
        outer.DrawVertices().assign(64, 123);
        auto &clip = outer.ClipVertices(localClip, 8);
        clip[0] = 4;
        {
            Pool::Lease nested(pool, true);
            assert(!nested.Shared());
            nested.DrawVertices().assign(256, 321);
            nested.ClipVertices(localClip, 4)[0] = 8;
        }
        assert(outer.DrawVertices().size() == 64 && outer.DrawVertices().front() == 123);
        assert(clip.size() == 8 && clip.front() == 4);
        assert(outer.ClipVertices(localClip, 8).front() == 0);
    }
    assert(pool.DrawCapacity() >= 64 && pool.ClipCapacity() >= 8);
    {
        Pool::Lease next(pool, true);
        assert(next.Shared() && next.DrawVertices().empty());
        next.DrawVertices().resize(Pool::MaxDrawBytes / sizeof(std::uint32_t) + 1);
        next.ClipVertices(localClip, Pool::MaxClipBytes / sizeof(int) + 1);
    }
    assert(pool.DrawCapacity() == 0 && pool.ClipCapacity() == 0);
    Pool::Lease disabled(pool, false);
    assert(!disabled.Shared());
    std::cout << "Render scratch PASS: reuse, nested draws, zero initialization and storage caps\n";
}
