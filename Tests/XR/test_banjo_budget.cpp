#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrBanjoBudget.h"
#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrTooie.h"
#include <cassert>
#include <vector>
#include <cstdio>
static unsigned writes;
static void invalidate(void*,uint32_t,size_t){ ++writes; }
int main()
{
    for (unsigned limit : {3700U,3800U}) {
        rmgxr_banjo_budget b{};
        auto allow=[&](unsigned used){return rmgxr_banjo_allow(&b,used,limit);};
        for(int i=0;i<45;++i) assert(!allow(0));
        assert(allow(limit/2));
        assert(allow(limit*7/10-1));
        assert(!allow(limit*7/10));
        for(int i=0;i<89;++i) assert(!allow(limit/3));
        assert(!allow(limit/2+1));
        for(int i=0;i<89;++i) assert(!allow(limit/3));
        assert(allow(limit/3));
        for(int i=0;i<11;++i) assert(allow(0));
        assert(!allow(0));
        assert(!allow(limit+1));
    }
    rmgxr_bk_load scene{};
    for(int i=0;i<11;++i)assert(rmgxr_bk_range(&scene,1,784,930,1)==1);
    assert(rmgxr_bk_range(&scene,1,784,930,1)==3);
    for(int i=0;i<4;++i)assert(rmgxr_bk_range(&scene,1,784,1810,1)==3);
    assert(rmgxr_bk_range(&scene,1,784,1810,1)==2);
    assert(!rmgxr_bk_range(&scene,1,784,2600,0));
    assert(rmgxr_bk_range(&scene,1,784,340,1)==2);
    assert(rmgxr_bk_range(&scene,2,1904,400,1)==2);
    assert(rmgxr_bk_range(&scene,7,2448,400,1)==2);
    scene={};
    assert(rmgxr_bk_fixed(&scene,1,784,1900,1)==3);
    assert(rmgxr_bk_fixed(&scene,2,1904,1900,1)==1);
    assert(!rmgxr_bk_fixed(&scene,2,1904,2590,0));
    assert(rmgxr_bk_fixed(&scene,2,1904,400,1)==2);
    for(unsigned map:{7U,27U,69U}){
        assert(rmgxr_bk_fixed(&scene,map,700,80,1)==2);
        assert(rmgxr_bk_range(&scene,map,700,80,1)==2);
    }
    auto p=rmgxr_tooie_horizontal;
    std::vector<uint32_t> ram(0x400000/4);
    auto tick=[&](const char* md5){return rmgxr_tooie_tick(ram.data(),ram.size()*4,md5,1,invalidate,nullptr);};
    assert(tick("B29599651A13F681C9923D69354BF4A3")==RMGXR_CULL_ROM_REFUSED);
    assert(tick(p.rom_md5)==RMGXR_CULL_IDLE);
    assert(p.patch_count==1);
    size_t target=(p.patches[0].address-0x80000000U)/4;
    ram[target]=p.patches[0].original;
    assert(tick(p.rom_md5)==RMGXR_CULL_SIGNATURE_REFUSED && writes==0);
    p.fingerprint=2166136261U;
    for(size_t i=0;i<p.window_words;++i)
        p.fingerprint=(p.fingerprint^ram[(p.window_address-0x80000000U)/4+i])*16777619U;
    auto apply=[&](int on){return rmgxr_cull_apply(&p,ram.data(),ram.size()*4,p.rom_md5,on,invalidate,nullptr);};
    assert(apply(1)==RMGXR_CULL_APPLIED && ram[target]==p.patches[0].replacement);
    assert(apply(1)==RMGXR_CULL_ACTIVE && writes==1);
    assert(apply(0)==RMGXR_CULL_RESTORED && ram[target]==p.patches[0].original && writes==2);
    auto planes=rmgxr_tooie_camera;
    assert(planes.patch_count==3 && planes.window_words==62);
    assert(planes.patches[0].address==0x800ca1fcU);
    assert(planes.patches[1].address==0x800ca248U);
    assert(planes.patches[2].address==0x800ca28cU);
    assert(planes.patches[0].replacement==0x3c0642a8U);
    assert(planes.patches[1].replacement==0x3c06429cU);
    assert(planes.patches[2].replacement==planes.patches[0].replacement);
    // Synthetic camera functions. Check independent side rebuilds, the
    // vertical plane and fail-closed behavior across the shared window.
    const auto base=(planes.window_address-0x80000000U)/4;
    for(size_t i=0;i<planes.patch_count;++i)
        ram[(planes.patches[i].address-0x80000000U)/4]=planes.patches[i].original;
    planes.fingerprint=2166136261U;
    for(size_t i=0;i<planes.window_words;++i)
        planes.fingerprint=(planes.fingerprint^ram[base+i])*16777619U;
    auto set=[&](bool on){return rmgxr_cull_apply(&planes,ram.data(),ram.size()*4,
        planes.rom_md5,on,invalidate,nullptr);};
    const auto baseline=ram;
    writes=0;
    ram[base+61]^=1;
    assert(set(true)==RMGXR_CULL_SIGNATURE_REFUSED && !writes);
    ram[base+61]^=1;
    assert(set(true)==RMGXR_CULL_APPLIED && writes==3);
    assert(set(true)==RMGXR_CULL_ACTIVE && writes==3);
    assert(ram[target]==baseline[target]);
    assert(set(false)==RMGXR_CULL_RESTORED && writes==6 && ram==baseline);
    rmgxr_tooie_load load{};
    for(int i=0;i<5;++i)assert(rmgxr_tooie_range(&load,1600)==1);
    assert(rmgxr_tooie_range(&load,0)==1);
    assert(rmgxr_tooie_range(&load,1600)==2);
    for(int i=0;i<50;++i)assert(rmgxr_tooie_range(&load,1000)==2);
    for(int i=0;i<35;++i)assert(rmgxr_tooie_range(&load,700)==2);
    assert(rmgxr_tooie_range(&load,700)==1);
    for(int i=0;i<11;++i)assert(rmgxr_tooie_range(&load,2080)!=3);
    assert(rmgxr_tooie_range(&load,2080)==3);
    for(int i=0;i<100;++i)assert(rmgxr_tooie_range(&load,1430)==3);
    for(int i=0;i<35;++i)assert(rmgxr_tooie_range(&load,930)==3);
    assert(rmgxr_tooie_range(&load,930)==2);
    auto selectPlanes=[&](int mode){return rmgxr_tooie_select(&planes,ram.data(),ram.size()*4,
        planes.rom_md5,mode,invalidate,nullptr);};
    assert(selectPlanes(1)==RMGXR_CULL_APPLIED);
    assert(selectPlanes(2)==RMGXR_CULL_APPLIED);
    const auto compact=ram;
    assert(compact[0xca1fc/4]==0x3c064280U && compact[0xca248/4]==0x3c064280U);
    assert(selectPlanes(2)==RMGXR_CULL_ACTIVE && ram==compact);
    ram[base+61]^=1;
    assert(selectPlanes(1)==RMGXR_CULL_SIGNATURE_REFUSED);
    ram[base+61]^=1;
    assert(ram==compact);
    assert(selectPlanes(1)==RMGXR_CULL_APPLIED);
    assert(selectPlanes(0)==RMGXR_CULL_RESTORED && ram==baseline);
    ram=compact;
    assert(selectPlanes(0)==RMGXR_CULL_RESTORED && ram==baseline);
    for(int mode=0;mode<=2;++mode){
        for(const auto &old:rmgxr_tooie_old_planes)ram[(old.address-0x80000000U)/4]=old.replacement;
        assert(selectPlanes(mode)==(mode?RMGXR_CULL_APPLIED:RMGXR_CULL_RESTORED));
        if(mode)assert(selectPlanes(0)==RMGXR_CULL_RESTORED);
        assert(ram==baseline);
    }
    // Independent synthetic signatures for all four draw windows.
    auto boxes=rmgxr_tooie_boxes, traversal=rmgxr_tooie_traversal, distance=rmgxr_tooie_distance, model=rmgxr_tooie_model;
    const rmgxr_cull_profile *windows[]={&boxes,&traversal,&distance,&model};
    for(auto *p:{&boxes,&traversal,&distance,&model}){
        size_t start=(p->window_address-0x80000000U)/4;
        for(size_t i=0;i<p->patch_count;i++){
            const auto &w=p->patches[i];
            assert(i==0 || p->patches[i-1].address<w.address);
            ram[(w.address-0x80000000U)/4]=w.original;
        }
        p->fingerprint=2166136261U;
        for(size_t i=0;i<p->window_words;++i)p->fingerprint=(p->fingerprint^ram[start+i])*16777619U;
    }
    const auto stock=ram;
    const auto group=[&](bool on){return banjo_apply_group(windows,4,ram.data(),ram.size()*4,
        planes.rom_md5,on,invalidate,nullptr);};
    writes=0;
    ram[0xe42c8/4]^=1;
    assert(group(true)==RMGXR_CULL_SIGNATURE_REFUSED && !writes);
    ram[0xe42c8/4]^=1;
    assert(group(true)==RMGXR_CULL_APPLIED && writes==34);
    assert(group(true)==RMGXR_CULL_ACTIVE && writes==34);
    assert(ram[0xe42c0/4]==0x3c013fc0U && ram[0xcaa48/4]==0x3c014618U);
    assert(group(false)==RMGXR_CULL_RESTORED && writes==68 && ram==stock);
    assert(group(false)==RMGXR_CULL_IDLE);
    ram[0xde68c/4]^=1;
    assert(group(true)==RMGXR_CULL_SIGNATURE_REFUSED && writes==68);
    ram[0xde68c/4]^=1;
    assert(group(true)==RMGXR_CULL_APPLIED && ram[0xde6a8/4]==0x3c0944c8U);
    auto revert=[&](const rmgxr_cull_profile &window, uint32_t word){
        return rmgxr_tooie_revert_variant(&window,ram.data(),ram.size()*4,
            planes.rom_md5,word,invalidate,nullptr);
    };
    ram[0xe42c0/4]=0x3c013f98U;
    ram[0xcaa48/4]=0x3c01459cU;
    ram[0xe42c8/4]^=1;
    assert(revert(distance,0x3c013f98U)==RMGXR_CULL_SIGNATURE_REFUSED);
    assert(ram[0xe42c0/4]==0x3c013f98U);
    ram[0xe42c8/4]^=1;
    assert(revert(distance,0x3c013f98U)==RMGXR_CULL_RESTORED);
    assert(revert(boxes,0x3c01459cU)==RMGXR_CULL_RESTORED);
    assert(group(true)==RMGXR_CULL_APPLIED);
    ram[0xe42c0/4]=0x3c013f9cU;
    assert(revert(distance,0x3c013f9cU)==RMGXR_CULL_RESTORED);
    assert(group(false)==RMGXR_CULL_RESTORED && ram==stock);
    std::puts("Banjo budgets and Tooie camera planes rollback PASS");
}
