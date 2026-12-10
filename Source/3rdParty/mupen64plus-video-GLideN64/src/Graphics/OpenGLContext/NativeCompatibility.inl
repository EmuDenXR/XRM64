inline uint64_t gCompatibilityDraws=0,gCompatibilityNative=0,gCompatibilityFrames=0;
inline bool gCompatibilityScreen=true;
inline unsigned gCompatibilitySamples=0;
inline unsigned gCompatibilityNativeStreak=0;
inline const char*gCompatibilityReject=nullptr;
inline camera::Matrix gCompatibilityRejectedProjection{};
inline void ResetCompatibility(){gCompatibilityDraws=gCompatibilityNative=gCompatibilityFrames=0;gCompatibilityScreen=true;gCompatibilitySamples=gCompatibilityNativeStreak=0;gCompatibilityReject=nullptr;}
inline bool GenericCompatibility(){return false;}
inline void ReportCompatibilityProfile(){ static bool logged=false;if(!logged){LOG(LOG_MINIMAL,"RMG XR 0.90A shared rendering; legacy game rendering profiles removed");logged=true;} }
inline void CompatibilityAttempt(bool copy,unsigned route){ReportCompatibilityProfile();if(!copy&&route!=2)++gCompatibilityDraws;}
inline void CompatibilityNative(){++gCompatibilityNative;}
inline void CompatibilityRejected(const char*reason){if(::rmgxr::telephoto::TraceEnabled())::rmgxr::telephoto::diagnostics.nativeReason=reason;if(!gCompatibilityReject){gCompatibilityReject=reason;std::copy(&gSP.matrix.projection[0][0],&gSP.matrix.projection[0][0]+16,gCompatibilityRejectedProjection.begin());}}
inline void PublishCompatibility(){
    if(!GenericCompatibility()){gCompatibilityDraws=gCompatibilityNative=0;return;}
    // No new game draw: retain the mode of the previous complete game frame.
    if(gCompatibilityDraws){
        if(gCompatibilityNative){if(gCompatibilityNativeStreak<8)++gCompatibilityNativeStreak;if(gCompatibilityNativeStreak>=8)gCompatibilityScreen=false;}
        else{gCompatibilityNativeStreak=0;gCompatibilityScreen=true;}
    }else if(gDP.changed&CHANGED_CPU_FB_WRITE){gCompatibilityNativeStreak=0;gCompatibilityScreen=true;}
    ++gCompatibilityFrames;
    if(gCompatibilitySamples<6||(gCompatibilityFrames%120==0)){
        ++gCompatibilitySamples;
        const float*p=gCompatibilityReject?gCompatibilityRejectedProjection.data():&gSP.matrix.projection[0][0];
        const char*reason=gCompatibilityNative?"native-perspective":gCompatibilityReject?gCompatibilityReject:"screen-space-or-vertex-path";
        LOG(LOG_MINIMAL,"0.18A XR-COMPAT frame=%llu mode=%s draws=%llu native=%llu reason=%s ucode=%u LLE=%u depth=%d CRC=%08x/%08x P=[%.6g %.6g %.6g %.6g; %.6g %.6g %.6g %.6g; %.6g %.6g %.6g %.6g; %.6g %.6g %.6g %.6g]",
            static_cast<unsigned long long>(gCompatibilityFrames),gCompatibilityScreen?"COMPAT-SCREEN":"NATIVE-6DOF",static_cast<unsigned long long>(gCompatibilityDraws),static_cast<unsigned long long>(gCompatibilityNative),reason,GBI.getMicrocodeType(),unsigned(RSP.LLE),int(config.effectiveN64DepthCompare()),HEADER?sky::Word(HEADER,0x10):0,HEADER?sky::Word(HEADER,0x14):0,
            p[0],p[4],p[8],p[12],p[1],p[5],p[9],p[13],p[2],p[6],p[10],p[14],p[3],p[7],p[11],p[15]);
    }
    gCompatibilityDraws=gCompatibilityNative=0;gCompatibilityReject=nullptr;
}
