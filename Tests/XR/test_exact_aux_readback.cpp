#include "RMGXRReadbackPolicy.h"
#include <cassert>
#include <iostream>
using namespace rmgxr::readback;
int main() {
    assert(SoftwareDepthCopyTexture(true,true,CopyCycle,0,2));
    assert(!SoftwareDepthCopyTexture(false,true,CopyCycle,0,2));
    assert(!SoftwareDepthCopyTexture(true,false,CopyCycle,0,2));
    assert(!SoftwareDepthCopyTexture(true,true,0,0,2));
    assert(!SoftwareDepthCopyTexture(true,true,CopyCycle,1,2));
    assert(!SoftwareDepthCopyTexture(true,true,CopyCycle,0,3));
    // Every stored 16-bit value survives the framebuffer's RGBA8 expansion.
    for (unsigned bits = 0; bits < 65536; ++bits) {
        auto expand = [](unsigned x) { return (x << 3) | (x >> 2); };
        assert(PackRGBA16(expand(bits >> 11), expand((bits >> 6) & 31),
                          expand((bits >> 1) & 31), (bits & 1) * 255) == bits);
    }
    unsigned mask = Observe(0, FillCycle);
    assert(!ExactAuxiliaryCopy(true, mask));
    mask = Observe(mask, CopyCycle);
    assert(ExactAuxiliaryCopy(true, mask));
    assert(!ExactAuxiliaryCopy(false, mask));
    assert(!ExactAuxiliaryCopy(true, Observe(mask, 0)));
    assert(!ExactAuxiliaryCopy(true, Observe(mask, 1)));
    assert(!ExactAuxiliaryCopy(true, Observe(mask, 4)));
    assert(!ExactAuxiliaryCopy(true, 0));
    // Representative depth sentinel changed by +4 in a color conversion pass.
    assert(PackRGBA16(255, 255, 247, 0) == 0xfffc);
    assert(PackRGBA16(255, 255, 251, 0) != 0xfffc);
    std::cout << "Exact auxiliary readback PASS: all65536 packed values, COPY/FILL admission, mixed/unknown/main denial\n";
}
