#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrBanjoFps.h"
#include <cassert>
#include <cstdio>
#include <vector>

namespace {
constexpr unsigned bytes=0x400000, first=0x29f7f0, second=0x2b1bb0;
unsigned invalidations;
void invalidate(void*,uint32_t pc,size_t n){
    assert(pc>=0x80000000U && !(pc&3) && n && !(n&3) && pc+n<=0x80400000U);
    ++invalidations;
}

void library(uint32_t *r,unsigned base,bool active){
    r[0x87b00/4]=0x08000000+(base+16)/4;
    r[0x87b04/4]=0x20080010;
    r[(base+0x48)/4]=0x80000000U+base+0x2044;
    r[(base+0x2044)/4]=0x27bdff98;
    r[(base+0x2058)/4]=0x8c8e01e4;
    for(auto w:bt_widget_calls) r[(base+w.offset)/4]=active?w.active:w.original;
}
}
int main(){
    std::vector<uint32_t> r(bytes/4);
    const uint32_t signature[]={0x3c018008,0x03e00008,0xac24913c,0x3c028008,0x03e00008,0x8c42913c};
    memcpy(r.data()+0x15178/4,signature,sizeof(signature));
    r[0x127630/4]=3;
    r[0x132dc0/4]=0x200af;
    r[0x128a10/4]=0xff000d52;
    r[0x7913c/4]=2;
    r[0x12c760/4]=bk_seconds(1);
    r[0x12c764/4]=1;
    for(unsigned site:bt_wait_poll) r[site/4]=bt_wait_get;
    r[0x15220/4]=0x0058c823;
    r[0x15260/4]=0x004a5823;
    r[0x2dffc/4]=0x03e00008;
    r[0x2e000/4]=0x27bd0048;
    r[0x2e070/4]=0x3c0e8004;
    r[0xc0284/4]=0x3c0e8013;
    r[0xc02a4/4]=0x0c021f9e;
    r[0xc02c8/4]=r[0xc02ec/4]=0x0c021ec0;
    r[BT_TEXT_CALL/4]=0x0c0300a1;
    library(r.data(),first,false);
    const auto original=r;
    rmgxr_banjo_rate rate{};
    rate.game=BANJO_RATE_TOOIE;
    rate.bt_scenes=1;
    auto tick=[&](int mode=60){
        banjo_rate_tick(&rate,r.data(),bytes,mode,0,invalidate,nullptr);
        assert(!rate.demo);
    };
    assert(!bt_text_module(nullptr,bytes));
    assert(!bt_text_scene(r.data(),bytes-1));
    tick();
    assert(rate.text.module==first && !rate.owns_wait && r[0x7913c/4]==2);
    for(auto at:bt_wait_poll) assert(r[at/4]==bt_wait_one);
    auto jump=[](uint32_t word){return (word&0x3ffffff)*4;};
    assert(jump(r[BT_TEXT_CALL/4])==BT_TEXT_CODE);
    uint32_t *code=r.data()+BT_TEXT_CODE/4;
    assert(code[0]==0x3c098003 && code[1]==0x8d28e03c && code[2]==0x11000003);
    assert(code[3]==0xad20e03c && jump(code[4])==0xc0284 && code[6]==0x03e00008);
    assert(code[8]==0x3c018003 && code[9]==0x03e00008 && code[10]==0xc420e040);
    for(auto w:bt_widget_calls) assert(jump(r[(first+w.offset)/4])==BT_TEXT_CODE+32);
    assert(code[12]==bk_seconds(2) && r[0x12c760/4]==bk_seconds(1) && r[0x12c764/4]==1);
    auto& gate=r[BT_TEXT_GATE/4];
    assert(!gate && invalidations);
    invalidations=0;
    for(unsigned vi=2;vi<=120;++vi){
        tick();
        assert(gate==unsigned(!(vi&1)));
        gate=0; // branch delay slot consumes the tick
    }
    tick();tick();tick();
    assert(gate==1 && !invalidations); // a late update still gets its tick
    std::vector<char> save(bytes+2,'Q');
    memcpy(save.data()+1,r.data(),bytes);
    bt_text_restore(&rate.text,save.data()+1,bytes,nullptr,nullptr);
    assert(!memcmp(save.data()+1,original.data(),bytes) && save.front()=='Q' && save.back()=='Q');
    assert(gate && rate.text.module==first);
    rate.bt_scenes=0;
    tick();
    assert(!rate.text.module && r==original);
    rate.bt_scenes=1;
    for(unsigned off:{0x127630U,0x127640U,0x87b00U,0x87b04U,first+0x48,first+0x2094,0x15204U,
                      0x2e000U,0x2e010U,0x2e03cU,0x2e040U,0xc04b0U,0xc04b4U,0xc02ecU}){
        r[off/4]^=2;
        invalidations=0;
        tick();
        assert(!rate.text.module && !invalidations);
        r[off/4]^=2;
        assert(r==original);
    }
    for(unsigned room:{0x2018bU,0x20158U,0x200a1U,0x200acU,0x100afU,0x20000U}){
        r[0x132dc0/4]=room;tick();
        assert(!rate.text.module);
    }
    r=original;
    tick();
    r[0x7913c/4]=1;
    tick();
    assert(!rate.text.module && r[0x7913c/4]==1);
    r[0x7913c/4]=2;
    assert(r==original);
    tick();
    r[(first+0x5d4)/4]=0x12345678;
    tick();
    assert(!rate.text.module && r[(first+0x5d4)/4]==0x12345678);
    r[(first+0x5d4)/4]=original[(first+0x5d4)/4];
    assert(r==original);
    // The heap may move the entire widget module before the next VI or save.
    tick();
    library(r.data(),second,true);
    auto moved=r;
    library(moved.data(),second,false);
    for(unsigned i=0;i<0x140000/4;i++) moved[i]=original[i];
    moved[0x87b00/4]=r[0x87b00/4];
    auto snapshot=r;
    bt_text_restore(&rate.text,snapshot.data(),bytes,nullptr,nullptr);
    assert(snapshot==moved);
    tick();
    assert(rate.text.module==second);
    tick(0);
    assert(!rate.text.module && r==moved);
    std::puts("BT fixed 60 dialogue gate, native clock, relocation, live toggle and snapshot rollback PASS");
}
