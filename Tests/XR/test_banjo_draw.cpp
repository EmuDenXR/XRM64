#include "../../Source/3rdParty/mupen64plus-video-GLideN64/src/RMGXRBanjoDraw.h"
#include "../../Source/3rdParty/mupen64plus-video-GLideN64/src/RMGXRTileCache.h"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace rmgxr::stereo_draw;

static std::vector<unsigned> binds;
static void bind(unsigned id) { binds.push_back(id); }

int main() {
    _putenv_s("RMG_XR_DIRECT_EYES","0");
    _putenv_s("RMG_XR_NATIVE_CAMERA","0");
    _putenv_s("RMG_XR_SINGLE_PASS","");
    _putenv_s("RMG_XR_DRAW_REUSE","");
    _putenv_s("RMG_XR_MATRIX_REUSE","");
    _putenv_s("RMG_XR_STATE_CACHE","");
    _putenv_s("RMG_XR_TOOIE_STATE_CACHE","");
    assert(!Enabled("DONKEY KONG 64") && !Enabled("Banjo") && !Enabled(nullptr));
    assert(Enabled("Banjo-Kazooie") && Enabled("BANJO TOOIE"));
    {
        Task t("Banjo-Kazooie");
        assert(state.active && !state.targets && !state.pending);
        state.targets = true;
        unsigned order[2]{};
        for (unsigned primitive=1; primitive<=32; ++primitive) {
            const bool reverse = state.Reuse(11);
            for (unsigned pass=0; pass<2; ++pass) {
                unsigned eye = reverse ? 1-pass : pass;
                if (!state.Select(10+eye)) bind(10+eye);
                assert(binds.back() == 10+eye);
                assert(++order[eye] == primitive);
            }
            state.Defer(5,binds.back(),bind);
        }
        assert(binds.size()==33 && order[0]==32 && order[1]==32);
        state.Flush(); state.Flush();
        assert(binds.size()==34 && binds.back()==5);
        state.Defer(9,10,bind); state.Boundary();
        assert(binds.back()==9 && !state.targets && !state.pending);
        state.Defer(0,10,bind);
        assert(!state.Select(22)); // unrelated eye overrides pending restore
        state.Flush();
        assert(binds.back()==9);
        state.Defer(0,22,bind);
        { Task other("PAPER MARIO"); assert(!state.active && binds.back()==0); }
        assert(state.active);
        state.Defer(7,11,bind);
    }
    assert(!state.active && !state.pending && binds.back()==7);
    // A VI can expose the current draw before the desktop swap. Deferred
    // copies must complete once, after restoring the source binding.
    {
        Task t("BANJO TOOIE");
        state.Defer(12,15,bind);
        state.resolve=[] {
            assert(!state.pending && !state.resolve && binds.back()==12);
            bind(99);
        };
    }
    assert(binds.back()==99 && !state.resolve);
    const auto after=binds.size();
    state.Boundary();
    assert(binds.size()==after);
    assert(LayeredPolicy(nullptr,"1","1"));
    assert(!LayeredPolicy(nullptr,"0","1") && !LayeredPolicy(nullptr,"1",nullptr));
    assert(!LayeredPolicy("0","1","1") && LayeredPolicy("1",nullptr,nullptr));
    int queries=0;
    auto read=[&] { ++queries; return 0; };
    auto& gl=state.gl;
    {
        Task task("BANJO TOOIE");
        gl.Begin();
        assert(gl.Read(gl.draw,read)==0 && gl.Read(gl.draw,read)==0 && queries==1);
        gl.draw=13;
        state.Defer(27,13,bind);
        assert(gl.Read(gl.draw,read)==13 && state.source==27 && queries==1);
        int viewport[4]{};
        auto queryVp=[&](int* v){ ++queries; v[0]=4; v[1]=1; v[2]=640; v[3]=480; };
        gl.View(viewport,queryVp);
        gl.Viewport(0,0,2688,2880);
        gl.View(viewport,queryVp);
        assert(queries==2 && viewport[0]==0 && viewport[2]==2688 && viewport[3]==2880);
        gl.Viewport(0,0,-1,1);
        gl.View(viewport,queryVp);
        assert(queries==3 && viewport[0]==4 && viewport[2]==640);
        gl.End();
        assert(gl.Read(gl.draw,read)==0 && queries==4);
        gl.Begin();
        assert(gl.Read(gl.draw,read)==0 && queries==5);
    }
    assert(!gl.tracking && binds.back()==27);
    _putenv_s("RMG_XR_TOOIE_LAYERED","1");
    unsigned char header[24]{};
    const std::uint32_t title[]={0xc2e9aa9a,0x475d70aa};
    std::memcpy(header+16,title,sizeof(title));
    assert(!LayeredRequested(nullptr) && LayeredRequested(header));
    {
        Task tooie("BANJO TOOIE",header);
        assert(state.checkEyesFirst);
        { Task next("PAPER MARIO"); assert(!state.checkEyesFirst); }
        assert(state.checkEyesFirst);
    }
    assert(!state.checkEyesFirst);
    header[23]^=1;
    assert(!LayeredRequested(header));
    // No ROM match: ordinary Native VR is sufficient. The Tooie variable
    // deliberately remains set to prove it does not control other games.
    _putenv_s("RMG_XR_DIRECT_EYES","1");
    assert(!LayeredRequested(header));
    _putenv_s("RMG_XR_NATIVE_CAMERA","1");
    {
        Task game("PAPER MARIO",header);
        assert(state.active && state.checkEyesFirst && state.matrices && state.cacheBindings);
        state.hudTarget=true;
        { Task threaded("PAPER MARIO",header,true);
          assert(!state.active && !state.checkEyesFirst && !state.matrices);
          assert(!state.cacheBindings && !state.hudTarget); }
        assert(state.active && state.checkEyesFirst && state.matrices && state.cacheBindings);
        assert(!state.hudTarget);
    }
    assert(!state.cacheBindings);
    _putenv_s("RMG_XR_STATE_CACHE","0");
    { Task game("PAPER MARIO",header); assert(!state.cacheBindings && state.active); }
    _putenv_s("RMG_XR_STATE_CACHE","");
    assert(!state.active && !state.checkEyesFirst && !state.matrices);
    _putenv_s("RMG_XR_SINGLE_PASS","0");
    { Task game("ZELDA",header);
      assert(state.active && !state.checkEyesFirst && state.matrices); }
    _putenv_s("RMG_XR_DRAW_REUSE","0");
    { Task game("ZELDA",header);
      assert(!state.active && !state.checkEyesFirst && state.matrices); }
    _putenv_s("RMG_XR_MATRIX_REUSE","0");
    { Task game("ZELDA",header);
      assert(!state.active && !state.checkEyesFirst && !state.matrices); }
    _putenv_s("RMG_XR_DRAW_REUSE","1");
    _putenv_s("RMG_XR_SINGLE_PASS","");
    _putenv_s("RMG_XR_TOOIE_LAYERED","0");
    assert(LayeredRequested(header));
    std::memcpy(header+16,title,sizeof(title));
    assert(!LayeredRequested(header));
    _putenv_s("RMG_XR_TOOIE_STATE_CACHE","0");
    { Task game("BANJO TOOIE",header); assert(!state.cacheBindings); }
    auto& policy=rmgxr::frame_environment::Local();
    policy.Activate();
    { Task game("BANJO TOOIE",header); assert(!state.cacheBindings); }
    _putenv_s("RMG_XR_TOOIE_STATE_CACHE","1");
    { Task game("BANJO TOOIE",header); assert(!state.cacheBindings); }
    policy.NextFrame();
    { Task game("BANJO TOOIE",header); assert(state.cacheBindings); }
    policy.Reset();
    {
        static rmgxr::texture::TileCache tiles;
        unsigned calls=0;
        auto compute=[&](std::uint64_t seed,const void*,unsigned){return ++calls+seed;};
        unsigned char bytes[4100]{};
        auto crc=[&](unsigned n, unsigned seed=0){return tiles.Read(seed,bytes+1,n,compute);};
        assert(crc(4096)==1 && crc(4096)==1);
        bytes[2117]=1; // same slot and sample words, different interior
        assert(crc(4096)==2 && crc(4096)==2);
        assert(crc(4096,5)==8 && crc(4096,5)==8);
        assert(crc(4095)==4 && crc(4095)==4);
        assert(crc(127)==5 && crc(127)==6);
        assert(crc(4097)==7 && crc(4097)==8);
        assert(crc(128)==9 && crc(128)==9);
    }
    Demand demand;
    assert(!demand.Next(false));
    for(unsigned i=1;i<Demand::threshold;++i)demand.Mesh();
    assert(!demand.Next(false));
    for(unsigned i=0;i<Demand::threshold;++i)demand.Mesh();
    assert(!demand.Next(false)); // ignore a lone burst
    assert(!demand.Next(false));
    for(unsigned i=0;i<2*Demand::threshold;++i)demand.Mesh();
    assert(demand.Next(false));
    assert(demand.Next(false));
    for(unsigned i=1;i<Demand::sparseLimit-1;++i)assert(demand.Next(false));
    assert(!demand.Next(false));
    for(unsigned frame=0;frame<4;++frame){
        for(unsigned i=0;i<40;++i)demand.Mesh();
        assert(!demand.Next(false,2688,2880));
    }
    for(unsigned frame=0;frame<2;++frame){
        for(unsigned i=0;i<100;++i)demand.Mesh();
        assert(demand.Next(false,2688,2880)==(frame==1));
    }
    // A single heavier frame interrupts the sparse-frame countdown.
    for(unsigned i=0;i<Demand::sparseLimit-1;++i)assert(demand.Next(false,2688,2880));
    for(unsigned i=0;i<40;++i)demand.Mesh();
    assert(demand.Next(false,2688,2880) && demand.Next(false,2688,2880));
    demand={};
    assert(!demand.ready && demand.Next(true));
    for(unsigned frame=0;frame<2;++frame){
        for(unsigned i=0;i<30;++i)demand.Mesh();
        demand.mixedScene=true;
        assert(demand.Next(false,2688,2880)==(frame==1));
        assert(!demand.mixedScene);
    }
    std::puts("Native stereo eligibility, draw order and target lifetimes PASS");
}
