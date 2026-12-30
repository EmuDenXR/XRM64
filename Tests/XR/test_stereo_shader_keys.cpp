#include "../../Source/3rdParty/mupen64plus-video-GLideN64/src/Graphics/OpenGLContext/GLSL/RMGXRShaderKeys.h"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <sstream>

int main()
{
    using List = std::vector<std::uint64_t>;
    List keys;
    auto parse = [&](const std::string& input) {
        std::istringstream file(input);
        return rmgxr::ReadStereoShaderKeys(file, 5, keys);
    };
    assert(parse("0x00000005\r\n0x00000002\r\n0x38309661552eff7f\r\n0x3ffffffffffe793c\r\n"));
    assert((keys == List{0x38309661552eff7fULL, 0x3ffffffffffe793cULL}));
    const List original = keys;
    for (const char* bad : {"", "4 1 2", "6 1 2", "5 0", "5 2 3", "5 2 1 1", "5 2 2 1",
                           "5 1 1 x", "5 1 4000000000000000", "5 1 1234567890123456789",
                           "5 1 -1", "5 1 0x", "5 1 1 2", "5 ffffffff"})
    {
        assert(!parse(bad));
        assert(keys == original);
    }
    std::ostringstream list;
    for (unsigned i = 0; i < 128; ++i)
        list << ' ' << std::hex << i;
    assert(parse("5 80" + list.str()));
    assert(keys.size() == 128 && keys.front() == 0 && keys.back() == 127);
    assert(!parse("5 81" + list.str() + " 80"));
    std::cout << "Stereo shader keys PASS\n";
}
