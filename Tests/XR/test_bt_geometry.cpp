#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrBTGeometry.h"
#include <cassert>
#include <cstdio>
#include <vector>

namespace {
constexpr unsigned bytes=0x400000,pcA=0x159600,pcB=0x160cd0;
constexpr unsigned bankA=0x1683a0,bankB=0x17afb0;
constexpr uint32_t ci=0xff10012f,depth=0x137840,mask=0x3ab540;
constexpr uint32_t load=0xda380002,projection=0xda380007,dl=0xde000000;
struct Fixture {
    std::vector<uint32_t> ram=std::vector<uint32_t>(bytes/4);
    bt_geometry history{};
    bt_draw draw{};
    unsigned pc=0,bank=0,length=0;
    uint32_t& word(unsigned offset){return ram[offset/4];}
    uint32_t& cmd(unsigned i){return ram[pc/4+i];}
    uint32_t& x(unsigned slot){return word(bank+64*slot+24);}
    void setup(unsigned list,bool aux,int position){
        pc=list;
        bank=pc==pcA?bankA:bankB;
        word(0x3f3f0)=1;
        word(0x3f420)=0x80000000u+pc;
        word(0x7bcd0)=0x80000000u+pcA;
        word(0x7bcd4)=0x80000000u+pcB;
        word(pcA-12)=0x80000000u+pcB-16;
        word(pcB-12)=0x80000000u+pcB+3800*8;
        word(bankA-12)=0x80000000u+bankB-16;
        word(bankB-12)=0x80000000u+bankB+1200*64;
        word(0x132dc0)=0x2013a;
        word(0x78f80)=0x80000000u+BT_COLOR_A;
        word(0x78f84)=0x80000000u+BT_COLOR_B;
        word(0x78f60)=pc==pcA?0x10000:0;
        word(0x78f64)=0x10000;
        const uint32_t color=pc==pcA?BT_COLOR_A:BT_COLOR_B;
        // Sparse, out-of-order slots. Include both endpoints of the bank,
        // cached and physical pointers, and the same opcode for the Z clear.
        const uint32_t commands[]={
            dl,0x123340,ci,depth,ci,color,
            load,bank+1199*64,dl,0x234560,
            projection,bank+3*64,dl,0x238000,
            load,0x80000000u+bank,dl,0x234590,
            load,bank+71*64,0x01008010,0x238a00,
            0xff48012f,mask,ci,color,0xdf000000,0
        };
        length=sizeof(commands)-(aux?0:16);
        memcpy(&cmd(0),commands,length);
        cmd(length/4-2)=0xdf000000;
        cmd(length/4-1)=0;
        word(0x3f424)=length;
        for(unsigned slot:{0,3,4,71,1199}){
            uint32_t *m=&word(bank+64*slot);
            memset(m,0,64);
            m[0]=m[5]=0x10000;
            m[2]=m[7]=1;
            x(slot)=uint32_t(position)<<16;
        }
    }
    bool begin(int active=1){
        return bt_draw_begin(&history,&draw,ram.data(),bytes,pc,length,active);
    }
    void restore(const std::vector<uint32_t>& original){
        bt_draw_end(&history,&draw);
        assert(ram==original);
    }
    void reject(){
        auto original=ram;
        const auto saved=history;
        assert(!begin());
        assert(ram==original && !memcmp(&history,&saved,sizeof(saved)));
    }
};
}

int main(){
    Fixture f;
    for(bool aux:{false,true}){
        for(unsigned first:{pcA,pcB}){
            f.history={};
            f.setup(first,aux,-2);
            auto original=f.ram;
            assert(f.begin(0) && !f.draw.count && !f.history.pending);
            f.restore(original);
            f.word(0x78f60)^=0x10000;
            f.reject(); // idle history cannot authorize a replay

            f.setup(first==pcA?pcB:pcA,aux,6);
            original=f.ram;
            assert(f.begin() && f.draw.count==3 && f.history.pending);
            assert(f.draw.changed[0]==0 && f.draw.changed[1]==71 && f.draw.changed[2]==1199);
            for(unsigned slot:{0,71,1199})assert(f.x(slot)==2u<<16);
            assert(f.x(3)==6u<<16 && f.x(4)==6u<<16);
            f.restore(original);

            // Replay only the main colour images. Preserve all depth,
            // auxiliary and matrix data even during the second submission.
            f.word(0x78f60)^=0x10000;
            original=f.ram;
            auto expected=original;
            const uint32_t other=first==pcA?BT_COLOR_A:BT_COLOR_B;
            expected[f.pc/4+5]=other;
            if(aux)expected[f.pc/4+25]=other;
            assert(f.begin() && !f.draw.count && !f.history.pending);
            assert(f.draw.colors==(aux?2u:1u) && f.ram==expected);
            f.restore(original);
            f.reject(); // a third submission must not reuse the pending flip
        }
    }

    for(int mismatch=0;mismatch<4;++mismatch){
        f.history={};
        f.setup(pcA,true,4);
        if(mismatch!=0){
            auto original=f.ram;
            assert(f.begin() && !f.draw.count && f.history.pending);
            f.restore(original);
        }
        if(mismatch==1)f.word(0x132dc0)=0x20116;
        if(mismatch==2)f.setup(pcB,true,4);
        if(mismatch==3)f.setup(pcA,false,4);
        f.word(0x78f60)^=0x10000;
        f.reject(); // no history, changed room, wrong list, changed length
    }
    for(int change=0;change<9;++change){
        f.history={};
        f.setup(pcA,true,2);
        assert(f.begin());
        bt_draw_end(&f.history,&f.draw);
        f.setup(change==0?pcA:pcB,true,8);
        switch(change){
        case 1: f.word(0x132dc0)=0x20116;break; // room cut
        case 2: f.word(0x78f64)=0x20000;break; // ordinary two-VI wait
        case 3: f.cmd(9)^=8;break; // adjacent display-list target changed
        case 4: f.cmd(6)=0xda380000;break; // multiply instead of load
        case 5: f.cmd(6)=projection;break;
        case 6: f.cmd(7)=f.bank+4*64;break; // new slot
        case 7: f.cmd(10)=load; f.cmd(11)=f.cmd(7);break; // duplicate
        case 8: f.cmd(20)^=0x1000;break; // adjacent vertex opcode changed
        }
        const auto original=f.ram;
        assert(f.begin());
        if(change<=2)assert(!f.draw.count && f.ram==original);
        else {
            assert(f.draw.count==2 && f.x(0)==5u<<16);
            assert(f.x(1199)==(change==8?5u:8u)<<16);
            assert(f.x(71)==(change==8?8u:5u)<<16);
        }
        f.restore(original);
    }

    // The combined world camera is the sole projection exception. In
    // slot zero the measured Z/W columns both end in -0.5, followed by
    // the first model/view load. Geometry can stand still during a pan.
    auto camera=[&](unsigned pc,int position){
        f.setup(pc,true,0);
        f.cmd(6)=projection; f.cmd(7)=f.bank;
        f.cmd(8)=0xda380003; f.cmd(9)=f.bank+64;
        f.cmd(10)=dl; f.cmd(11)=0x234560;
        f.cmd(14)=projection; f.cmd(15)=f.bank+3*64;
        auto* m=&f.word(f.bank);
        memcpy(m+16,m,64);
        m[5]=0xffffffff; m[13]=0x80008000;
        m[7]=0;
        f.x(0)=uint32_t(position)<<16;
        memcpy(m+3*16,m,64);
        return m;
    };
    for(int test=0;test<9;++test){
        f.history={};
        camera(pcA,-4);
        auto original=f.ram;
        assert(f.begin() && f.draw.count==0);
        f.restore(original);
        auto* m=camera(pcB,8);
        switch(test){
        case 1: m[5]=m[13]=0; m[7]=1;break; // orthographic
        case 2: f.x(0)=317u<<16;break; // 321-unit teleport
        case 3: m[13]=0x90008000;break; // divergent Z and W
        case 4: m[13]=0x80408040;break; // W norm outside allowed range
        case 5: m[8]=0x10010000;break; // abrupt basis change
        case 6: f.cmd(8)=load;break; // absent camera signature
        case 7: f.cmd(9)=f.bank+4*64;break; // wrong adjacent slot
        case 8: f.cmd(14)=projection; f.cmd(15)=f.bank;break; // camera reload
        }
        original=f.ram;
        assert(f.begin());
        const bool moved=test==0 || test==8;
        assert(f.x(0)==(moved ? 2u<<16 : original[f.bank/4+6]));
        assert(f.x(3)==8u<<16);
        if(moved)assert(f.draw.count && f.draw.changed[0]==0);
        else assert(f.ram==original);
        f.restore(original);
    }

    f.history={};
    f.setup(pcA,true,0);
    assert(!bt_draw_begin(&f.history,&f.draw,nullptr,bytes,f.pc,f.length,1));
    assert(!bt_draw_begin(&f.history,&f.draw,f.ram.data(),bytes-1,f.pc,f.length,1));
    for(int bad=0;bad<24;++bad){
        f.setup(pcA,true,4);
        switch(bad){
        case 0: f.word(pcA-12)^=16;break;
        case 1: f.word(0x3f420)=0x80000000u+pcB;break;
        case 2: f.word(0x3f424)=f.length-=1;break;
        case 3: f.word(0x3f424)=f.length=3801*8;break;
        case 4: f.word(0x3f424)=f.length=8;break;
        case 5: f.cmd(1)^=8;break;
        case 6: f.cmd(26)=0;break;
        case 7: f.cmd(7)=f.bank-64;break;
        case 8: f.cmd(7)=f.bank+1200*64;break;
        case 9: f.cmd(7)+=8;break;
        case 10: f.cmd(6)|=8;break;
        case 11: f.cmd(6)=f.cmd(14)=f.cmd(18)=projection;break;
        case 12: f.cmd(15)=f.cmd(19)=f.cmd(7);break; // only duplicate slots
        case 13: f.word(0x78f60)=0x20000;break;
        case 14: f.word(0x78f84)^=64;break;
        case 15: f.cmd(25)=BT_COLOR_B;break;
        case 16: f.cmd(22)=0;break; // two colour writes without mask
        case 17: f.cmd(24)=0;break; // missing return from mask
        case 18: f.cmd(22)=ci; f.cmd(23)=BT_COLOR_A;break;
        case 19: f.cmd(3)=0;break;
        case 20: f.cmd(23)^=64;break;
        case 21: f.length-=8;break; // OSTask length mismatch
        case 22: f.word(bankA-12)^=16;break;
        case 23: f.word(bankB-12)^=16;break;
        }
        f.reject();
    }
    std::puts("BT geometry PASS: sparse matrices, task bounds, colour ownership and restore");
}
