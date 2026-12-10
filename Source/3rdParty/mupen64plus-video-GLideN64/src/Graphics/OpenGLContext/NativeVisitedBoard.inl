#include "NativeVisitedBoardGpu.inl"
struct VisitedPending {std::uint64_t key=0;std::array<float,4> pixels{};};
inline std::vector<VisitedPending> gVisitedPending;
inline ::rmgxr::visited_board::Registry gVisitedRegistry;
inline std::uint64_t gVisitedSerial=0,gVisitedFinalized=0;
inline bool gVisitedOverflow=false;
inline int gVisitedCurrent=-1;
inline std::array<float,4>gVisitedScissor{};
inline void ResetVisitedBoard(){DestroyVisitedGpu();gVisitedCurrent=-1;gVisitedPending.clear();gVisitedRegistry.Reset();gVisitedSerial=gVisitedFinalized=0;gVisitedOverflow=false;}
template<class Params>inline void ObserveVisitedRect(const Params&p){
    gVisitedCurrent=-1;
    if(!::rmgxr::visited_board::Enabled()||::rmgxr::telephoto::RuntimeFocus()<=0||!DirectEnabled()||
       !p.texrect||!p.rmgxrBackdrop||p.rmgxrCopyPass||p.rmgxrCpuPresentation||!p.vertices||p.verticesCount!=4||
       overlay::gSharedPhase.world||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||gDP.colorImage.width!=VI.width||
       gDP.colorImage.address==gDP.depthImageAddress)return;
    if(!EnsureTargets()||!gNativeCamera||!gExternalTargets)return;
    const auto*texture=textureCache().current[0];
    if(!texture||!texture->crc||texture->frameBufferTexture!=CachedTexture::fbNone)return;
    if(gVisitedSerial!=gDirectSerial){gVisitedPending.clear();gVisitedOverflow=false;gVisitedSerial=gDirectSerial;}
    if(gVisitedPending.size()>=128){gVisitedOverflow=true;return;}
    const bool second=p.combiner&&p.combiner->usesTile(1);
    const auto*texture1=second?textureCache().current[1]:nullptr;
    if(second&&(!texture1||!texture1->crc||texture1->frameBufferTexture!=CachedTexture::fbNone))return;
    VisitedPending tile;tile.pixels={1e9f,1e9f,-1e9f,-1e9f};
    std::uint64_t key=1469598103934665603ULL;
    const auto add=[&](const void*data,unsigned size){auto*b=static_cast<const unsigned char*>(data);for(unsigned i=0;i<size;++i){key^=b[i];key*=1099511628211ULL;}};
    for(float value:{gDP.primColor.r,gDP.primColor.g,gDP.primColor.b,gDP.primColor.a,gDP.envColor.r,gDP.envColor.g,gDP.envColor.b,gDP.envColor.a})add(&value,sizeof(value));
    add(&texture->crc,sizeof(texture->crc));if(second)add(&texture1->crc,sizeof(texture1->crc));add(&gDP.combine.mux,sizeof(gDP.combine.mux));add(&gDP.otherMode._u64,sizeof(gDP.otherMode._u64));
    for(unsigned i=0;i<4;++i){const auto&v=p.vertices[i];
        for(float n:{v.x,v.y,v.s0,v.t0})if(!std::isfinite(n)||std::abs(n)>100000)return;
        tile.pixels[0]=std::min(tile.pixels[0],v.x);tile.pixels[1]=std::min(tile.pixels[1],v.y);tile.pixels[2]=std::max(tile.pixels[2],v.x);tile.pixels[3]=std::max(tile.pixels[3],v.y);
        const int s=int(std::lround(v.s0*4096)),t=int(std::lround(v.t0*4096));add(&s,sizeof(s));add(&t,sizeof(t));
        if(second){if(!std::isfinite(v.s1)||!std::isfinite(v.t1)||std::abs(v.s1)>100000||std::abs(v.t1)>100000)return;
            const int s1=int(std::lround(v.s1*4096)),t1=int(std::lround(v.t1*4096));add(&s1,sizeof(s1));add(&t1,sizeof(t1));}
    }
    const auto original=tile.pixels;
    tile.pixels[0]=std::max(tile.pixels[0],gDP.scissor.ulx);tile.pixels[1]=std::max(tile.pixels[1],gDP.scissor.uly);
    tile.pixels[2]=std::min(tile.pixels[2],gDP.scissor.lrx);tile.pixels[3]=std::min(tile.pixels[3],gDP.scissor.lry);
    if(original[2]<=original[0]||original[3]<=original[1]||tile.pixels[2]-tile.pixels[0]<1||tile.pixels[3]-tile.pixels[1]<1)return;
    for(unsigned i=0;i<4;++i){const unsigned axis=i&1;const float extent=original[2+axis]-original[axis];const int fraction=int(std::lround((tile.pixels[i]-original[axis])/extent*4096));add(&fraction,sizeof(fraction));}
    tile.key=key;gVisitedCurrent=int(gVisitedPending.size());gVisitedPending.push_back(tile);
    gVisitedScissor={gDP.scissor.ulx,gDP.scissor.uly,gDP.scissor.lrx,gDP.scissor.lry};
}
struct VisitedRectScope {
    template<class Params>explicit VisitedRectScope(const Params&p){ObserveVisitedRect(p);}
    ~VisitedRectScope(){gVisitedCurrent=-1;}
};
template<class Draw>inline void CaptureVisitedBackdrop(GLint program,Draw&&draw,bool ndc){
    if(ndc||gVisitedCurrent<0||gVisitedSerial!=gDirectSerial||!::rmgxr::visited_board::Enabled())return;
    const auto pending=gVisitedPending[unsigned(gVisitedCurrent)];gVisitedCurrent=-1;
    // Live source callback, once now if its content has not already been baked.
    const bool captured=CaptureVisitedImage(program,draw,pending.key,pending.pixels);
    static unsigned notes=0;static std::uint64_t logged=0;
    if(notes++<8||(gDirectSerial%60==0&&logged!=gDirectSerial)){logged=gDirectSerial;
        LOG(LOG_MINIMAL,"0.94D VISITED-CAPTURE accepted=%u reason=%s blend=%x/%x images=%u bytes=%u captures=%u",unsigned(captured),gVisitedCaptureReason,unsigned(gVisitedProbeSrc),unsigned(gVisitedProbeDst),unsigned(gVisitedImages.size()),unsigned(VisitedBytes()),gVisitedCaptures);
    }
}
inline void FinalizeVisitedBoard(){
    if(!::rmgxr::visited_board::Enabled()||gVisitedFinalized==gDirectSerial)return;
    gVisitedFinalized=gDirectSerial;
    if(gVisitedSerial!=gDirectSerial){
        gVisitedRegistry.Reset();PruneVisitedImages();
        static unsigned missing=0;if(missing++<6)LOG(LOG_MINIMAL,"0.94D VISITED-BOARD no eligible live tiles for this source frame");return;
    }
    camera::Matrix inverse,raster,surface;
    if(!camera_policy::Inverse(&gSP.matrix.projection[0][0],inverse)||!::rmgxr::telephoto::framing.Get(inverse,raster)){gVisitedRegistry.Reset();PruneVisitedImages(gDirectSerial);return;}
    ::rmgxr::telephoto::Plan fit;
    if(!::rmgxr::telephoto::Make(raster,::rmgxr::telephoto::RuntimeFocus(),fit)||!::rmgxr::telephoto::ground.Get(inverse,fit,surface,&raster)){gVisitedRegistry.Reset();PruneVisitedImages(gDirectSerial);return;}
    std::vector<::rmgxr::visited_board::Tile>tiles;tiles.reserve(gVisitedPending.size());
    for(const auto&pending:gVisitedPending){::rmgxr::visited_board::Tile tile;tile.key=pending.key;if(::rmgxr::visited_board::Place(pending.pixels,VI.width,VI.height,surface,tile))tiles.push_back(tile);}
    const auto result=gVisitedRegistry.Observe(SharedRomKey(),gDirectSerial,tiles,gVisitedOverflow);
    if(result.reset||result.overflow)PruneVisitedImages(gDirectSerial);
    const unsigned rendered=result.stable?RenderVisitedImages(gVisitedRegistry.Entries(),raster,fit,gVisitedScissor):0;
    static unsigned notes=0;static bool last=false;
    if(notes++<12||gDirectSerial%60==0||last!=result.stable){
        LOG(LOG_MINIMAL,"0.94D VISITED-BOARD frame=%llu live=%u matches=%u ambiguous=%u drift=%.6f kept=%u stable=%u reset=%u overflow=%u rendered=%u images=%u bytes=%u; owned history outside live scissor",static_cast<unsigned long long>(gDirectSerial),unsigned(tiles.size()),result.matches,result.ambiguous,result.drift,result.kept,unsigned(result.stable),unsigned(result.reset),unsigned(result.overflow),rendered,unsigned(gVisitedImages.size()),unsigned(VisitedBytes()));
    }last=result.stable;
}
