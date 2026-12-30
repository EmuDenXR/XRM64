#include <cassert>
#include <cstdio>
#include <vector>
#include "../../Source/3rdParty/mupen64plus-core/src/main/RmgXrKazooie.h"

static constexpr unsigned size = 4 * 1024 * 1024;
static std::vector<uint32_t> ram(size/4);
static size_t slot(uint32_t addr) { return (addr-0x80000000U)/4; }
static unsigned invalidations;
static void invalidate(void *,uint32_t addr,size_t bytes) {
    assert((addr&3)==0 && slot(addr)<ram.size() && bytes==4);
    ++invalidations;
}

static rmgxr_cull_profile check_window(rmgxr_cull_profile p) {
    // Synthetic words. Exercise the same locations and instructions without
    // embedding the game's code or needing a saved state.
    const size_t start=slot(p.window_address);
    for(size_t i=0;i<p.window_words;++i)ram[start+i]=uint32_t(0xcafe0000U+i);
    for(size_t i=0;i<p.patch_count;++i){
        const auto &w=p.patches[i];
        const auto ix=slot(w.address);
        assert(ix>=start && ix-start<p.window_words);
        // Only the bounded cell test, model draw radius, static fade and
        // sprite and marker thresholds. Never rewrite the gameplay queries.
        assert(i==0 || p.patches[i-1].address < w.address);
        static constexpr unsigned stores[]={0x80302dd0,0x80302e1c,0x80302e9c,0x80302ecc,
            0x80302f14,0x80302f50,0x80302fc8,0x80302fd8,0x80302fec};
        assert((i<9 && w.address==stores[i] && w.replacement==0 && (w.original>>16 & 0xffe0)==0xafa0) ||
               w.address==0x8024d9ecU || w.address==0x8024da64U ||
               (w.address>=0x8024daa4U && w.address<=0x8024db20U) ||
               w.address==0x8032d224U || w.address==0x8032d230U ||
               w.address==0x8030a2f0U || w.address==0x8030a2fcU ||
               (w.address>=0x803441ccU && w.address<=0x80344288U) ||
               w.address==0x8030300cU || w.address==0x80303014U ||
               w.address==0x8030301cU || w.address==0x8030302cU ||
               w.address==0x80339488U || w.address==0x80339490U ||
               w.address==0x80339494U || w.address==0x803394acU ||
               w.address==0x803394d4U || w.address==0x803394dcU ||
               w.address==0x80339508U || w.address==0x80339514U);
        ram[ix]=w.original;
    }
    p.fingerprint=2166136261U;
    for(size_t i=0;i<p.window_words;++i)p.fingerprint=(p.fingerprint^ram[start+i])*16777619U;
    const auto original=ram;
    const auto apply=[&](bool on){return rmgxr_cull_apply(&p,ram.data(),size,p.rom_md5,on,invalidate,nullptr);};
    invalidations=0;
    assert(banjo_window_ready(&p,ram.data(),size)>0);
    assert(banjo_window_ready(&p,ram.data(),(start+p.window_words)*4-1)==RMGXR_CULL_MEMORY_REFUSED);
    assert(apply(true)==RMGXR_CULL_APPLIED && invalidations==p.patch_count);
    assert(banjo_window_ready(&p,ram.data(),size)==RMGXR_CULL_ACTIVE);
    assert(apply(true)==RMGXR_CULL_ACTIVE && invalidations==p.patch_count);
    ram[start]^=1;
    assert(banjo_window_ready(&p,ram.data(),size)==RMGXR_CULL_SIGNATURE_REFUSED);
    assert(apply(false)==RMGXR_CULL_SIGNATURE_REFUSED && invalidations==p.patch_count);
    ram[start]^=1;
    assert(apply(false)==RMGXR_CULL_RESTORED && invalidations==2*p.patch_count);
    assert(ram==original);
    return p;
}

int main(){
    assert(rmgxr_kazooie_tick(ram.data(),size,RMGXR_KAZOOIE_US_MD5,1,invalidate,nullptr)==RMGXR_CULL_IDLE);
    assert(rmgxr_kazooie_tick(ram.data(),size,"Banjo-Tooie",1,invalidate,nullptr)==RMGXR_CULL_ROM_REFUSED);
    assert(!invalidations);
    auto cell=check_window(bk_prop_cubes), model=check_window(bk_model_margin);
    auto trees=check_window(bk_static_range), sprites=check_window(bk_static_sprites);
    auto marker=check_window(bk_marker_range), traversal=check_window(bk_prop_traversal);
    const rmgxr_cull_profile *list[]={&cell,&model,&trees,&sprites,&marker,&traversal};
    const auto group=[&](bool on){
        return banjo_apply_group(list,6,ram.data(),size,RMGXR_KAZOOIE_US_MD5,on,invalidate,nullptr);
    };
    const auto original=ram;
    // Logo, concert, recording, repeated intro and a skip into play.
    assert(!rmgxr_bk_opening_map(nullptr,size));
    for(unsigned scene:{0u,0x1fu,0x1eu,0x02u,0x1eu,0x1fu,0x01u,0x20u,0x11fu}){
        ram[0x3835d4/4]=scene;
        assert(!rmgxr_bk_opening_map(ram.data(),0x3835d7));
        const unsigned expected=scene==0x1f || scene==0x1e ? scene : 0;
        assert(rmgxr_bk_opening_map(ram.data(),0x3835d8)==expected);
        assert(rmgxr_bk_opening_map(ram.data(),size)==expected);
    }
    ram[0x3835d4/4]=original[0x3835d4/4];
    for(auto* profile:list)for(int tier:{2,3,4,5}){
        rmgxr_cull_patch patch[13]{};
        bk_tier_words(profile,patch,tier);
        auto tuned=*profile;
        tuned.patches=patch;
        assert(rmgxr_cull_apply(&tuned,ram.data(),size,tuned.rom_md5,1,invalidate,nullptr)==RMGXR_CULL_APPLIED);
        assert(bk_restore_prior(profile,ram.data(),size,tuned.rom_md5,invalidate,nullptr)==RMGXR_CULL_RESTORED);
        assert(ram==original);
    }
    invalidations=0;
    assert(group(false)==RMGXR_CULL_IDLE && !invalidations);
    assert(group(true)==RMGXR_CULL_APPLIED && invalidations==41);
    assert(group(true)==RMGXR_CULL_ACTIVE && invalidations==41);
    assert(group(false)==RMGXR_CULL_RESTORED && ram==original && invalidations==82);
    for(size_t i=0;i<cell.patch_count;++i)ram[slot(cell.patches[i].address)]=cell.patches[i].replacement;
    ram[slot(0x8024d9ec)]=0x3c014bb0;
    ram[slot(0x8024daa4)]=0x3c014502;
    ram[slot(0x8024dac0)]=ram[slot(0x8024db20)]=0x252afde4;
    ram[slot(0x8024daec)]=0x25cffde4;
    ram[slot(model.patches[4].address)]=0x3c0143c0;
    assert(bk_restore_prior(&cell,ram.data(),size,cell.rom_md5,invalidate,nullptr)==RMGXR_CULL_RESTORED);
    assert(bk_restore_prior(&model,ram.data(),size,model.rom_md5,invalidate,nullptr)==RMGXR_CULL_RESTORED);
    assert(ram==original);
    // A state from the 6144-unit build must not block either switch.
    assert(group(true)==RMGXR_CULL_APPLIED);
    ram[slot(0x8024d9ec)]=0x3c014c20;
    ram[slot(0x8024daa4)]=0x3c014584;
    ram[slot(0x8024dac0)]=ram[slot(0x8024db20)]=0x252af9b4;
    ram[slot(0x8024daec)]=0x25cff9b4;
    ram[slot(0x80339488)]=0x3c1945c0;
    ram[slot(0x803394d4)]=0x3c014510;
    ram[slot(0x8030300c)]=0x2458fffa;
    ram[slot(0x80303014)]=0x29e10007;
    ram[slot(0x8030301c)]=0x244a0006;
    ram[slot(0x8030302c)]=0x29210007;
    ram[slot(0x8030a2f0)]=ram[slot(0x8032d224)]=0x3c0145c0;
    ram[slot(0x80344248)]=0x3c0a45c0;
    for(auto *profile:list)
        assert(bk_restore_prior(profile,ram.data(),size,cell.rom_md5,invalidate,nullptr)==RMGXR_CULL_RESTORED);
    assert(ram==original);
    assert(group(true)==RMGXR_CULL_APPLIED);
    assert(ram[slot(0x80339488)]==0x3c194610 && ram[slot(0x8032d224)]==0x3c014610);
    assert(ram[slot(0x8030300c)]==0x2458fff6 && ram[slot(0x8030301c)]==0x244a000a);
    assert(group(false)==RMGXR_CULL_RESTORED && ram==original);
    // A partial save has the margin but neither new distance
    // word. Both enabling the complete set and restoring off must work.
    for(size_t i=2;i<cell.patch_count;++i)ram[slot(cell.patches[i].address)]=cell.patches[i].replacement;
    for(size_t i=0;i<model.patch_count;++i)ram[slot(model.patches[i].address)]=model.patches[i].replacement;
    const auto legacy=ram;
    assert(group(true)==RMGXR_CULL_APPLIED && group(true)==RMGXR_CULL_ACTIVE);
    assert(group(false)==RMGXR_CULL_RESTORED && ram==original);
    ram=legacy;
    assert(group(false)==RMGXR_CULL_RESTORED && ram==original);
    // Unknown sprite code blocks the entire extension. Earlier recognized
    // windows are restored without overwriting the unrelated modification.
    ram=legacy;
    auto foreign=slot(sprites.window_address);
    ram[foreign]^=1;
    assert(group(true)==RMGXR_CULL_SIGNATURE_REFUSED);
    ram[foreign]^=1;
    assert(ram==original);
    invalidations=0;
    assert(rmgxr_kazooie_tick(ram.data(),size,RMGXR_KAZOOIE_US_MD5,1,invalidate,nullptr)==RMGXR_CULL_SIGNATURE_REFUSED);
    assert(!invalidations);
    std::puts("BK draw margins PASS: address scope, identity, signatures, invalidation, rollback");
}
