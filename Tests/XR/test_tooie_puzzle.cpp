#include "RMGXRTooiePuzzle.h"
#include "RMGXRCameraProjectionFactor.h"
#include <cassert>
#include <iostream>
#include <vector>
using namespace rmgxr;

int main() {
    // Projection slot from the cursor draw in the BT US puzzle room.
    const camera::Matrix projection{
        .149647802f,.113464653f,.0351620913f,.0334472656f,
        .0544888414f,.0578118451f,-.0876806527f,-.083404541f,
        .094986029f,-.211941823f,-.00509304926f,-.00484466553f,
        37.7858276f,11.0177002f,110.412323f,153.809998f};
    camera::Matrix original;
    assert(camera::InverseCameraProjection(projection.data(),original,true));
    assert(std::abs(original[14]+11.1121f)<.001f);
    std::vector<std::uint8_t> ram(0x400000);
    auto put=[&](unsigned off,std::uint32_t v){std::memcpy(ram.data()+off,&v,4);};
    put(0x127630,5);
    put(0x127760,0x01000000); // active Jiggywiggy demo
    constexpr auto game=tooie_puzzle::UsRom;
    const unsigned last=unsigned(ram.size()-1);
    // In challenge order, including the super-special challenge in the
    // temple itself. Do not treat ordinary visits to these maps as puzzles.
    constexpr unsigned rooms[]{0xc5,0xd8,0xe1,0xf4,0x114,0x107,0x129,0x13a,0x15d,0x160,0x151};
    for (unsigned map : rooms) {
        put(0x132dc0,0x20000|map);
        put(0x127764,map);
        auto probe=original;
        assert(tooie_puzzle::NormalizeHand(game,ram.data(),last,probe));
        assert(std::abs(probe[14]+2.f)<.00001f);
        probe=original;
        put(0x127630,3);
        assert(!tooie_puzzle::NormalizeHand(game,ram.data(),last,probe));
        put(0x127630,5);
        for (unsigned other : {0U,0x10000U,0x02000000U}) {
            put(0x127760,other);
            assert(!tooie_puzzle::NormalizeHand(game,ram.data(),last,probe));
        }
        put(0x127760,0x01000000);
        put(0x127764,map+1);
        assert(!tooie_puzzle::NormalizeHand(game,ram.data(),last,probe));
        assert(probe==original);
    }
    put(0x132dc0,0x200c5);
    put(0x127764,0xc5);
    auto hand=original;
    assert(tooie_puzzle::NormalizeHand(game,ram.data(),last,hand));
    assert(std::abs(hand[14]+2.f)<.00001f);
    assert(hand[11]==original[11] && hand[15]==original[15]);
    for (int row=0;row<2;++row)
        assert(std::abs(hand[row*5]/hand[14]-original[row*5]/original[14])<1e-6f);
    auto already=hand;
    assert(!tooie_puzzle::NormalizeHand(game,ram.data(),last,already) && already==hand);

    // Both eye poses retain their XY and W. Depth order within the hand survives.
    for (float ipd : {-3.2f,3.2f}) {
        camera::Matrix eye{};
        eye[0]=1.04f; eye[5]=1.f; eye[10]=-1.00002f; eye[11]=-1;
        eye[12]=ipd; eye[14]=-2;
        const auto before=camera::Multiply(eye,hand);
        auto after=before;
        tooie_puzzle::Foreground(after);
        for (unsigned i=0;i<16;++i) if (i%4!=2) assert(before[i]==after[i]);
        auto depth=[&](float z,float w) {
            return (after[10]*z+after[14]*w)/(after[11]*z+after[15]*w);
        };
        const float nearZ=depth(102.36441f,146.154572f),farZ=depth(106.391808f,149.985565f);
        assert(-1.f<nearZ && nearZ<farZ && farZ<0);
    }
    auto untouched=original;
    assert(!tooie_puzzle::NormalizeHand(game+1,ram.data(),last,untouched));
    assert(!tooie_puzzle::NormalizeHand(game,nullptr,last,untouched));
    assert(!tooie_puzzle::NormalizeHand(game,ram.data(),0x132dc2,untouched));
    put(0x127630,3);
    assert(!tooie_puzzle::NormalizeHand(game,ram.data(),last,untouched));
    put(0x127630,5); put(0x132dc0,0x200af);
    assert(!tooie_puzzle::NormalizeHand(game,ram.data(),last,untouched));
    assert(untouched==original);
    std::cout<<"Tooie puzzle cursor: 11 challenges, stereo scale, depth order and scene guards PASS\n";
}
