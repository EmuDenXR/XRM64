#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrBKGeometry.h"
#include <array>
#include <cassert>
#include <cstdio>

namespace {
using Matrix=std::array<uint32_t,16>;
// N64 16.16 signed whole and fractional halves live in separate blocks.
Matrix pose(uint32_t whole,uint32_t fraction){
    Matrix m{};
    m[0]=m[5]=0x00010000;
    m[2]=m[7]=1;
    m[6]=whole;
    m[14]=fraction;
    return m;
}
}

int main(){
    const auto a=pose(0xfffd0001,0x8000c000); // -2.5, 1.75
    const auto b=pose(0x0000ffff,0x40008000); // 0.25, -0.5
    const auto half=pose(0xfffe0000,0xe000a000); // -1.125, 0.625
    Matrix out{};
    assert(bk_component(a.data(),12)==-163840 && bk_component(a.data(),13)==114688);
    assert(bk_half_pose(out.data(),a.data(),b.data()) && out==half);
    assert(bk_half_pose(out.data(),b.data(),a.data()) && out==half);
    for(int cut=0;cut<5;++cut){
        auto bad=b;
        if(cut==0)bad[6]=0x7fff0000; // teleport beyond INT32_MAX delta
        if(cut==1)bad[0]=0xffff0000; // reflected basis
        if(cut==2)bad[1]=1; // perspective
        if(cut==3)bad[7]=0; // invalid homogeneous coordinate
        if(cut==4)bad[8]=0x40010000; // basis delta just over 0.25
        out=half;
        assert(!bk_half_pose(out.data(),a.data(),bad.data()) && out==half);
    }
    std::puts("Shared fixed-point pose checks PASS");
}
