#pragma once
#include "RMGXRFrameEnvironment.h"
#include "RMGXRNativeCameraMath.h"
#include "RMGXRViewPlaneEvidence.h"
#include <cstdlib>

namespace rmgxr::telephoto {
// Diagnostic calibration, in source clip-W units. No game/ROM lookup and no
// inferred scenery. Ordinary launchers leave this opt-in unset.
inline float RuntimeFocus() {
    static const float value=[] {
        const char* p=std::getenv("RMG_XR_EXPERIMENTAL_TELEPHOTO_FOCUS");
        if(!p)return 0.f;
        char* end=nullptr;const float n=std::strtof(p,&end);
        return end!=p&&*end=='\0'&&std::isfinite(n)&&n>0&&n<=1000000?n:0.f;
    }();
    return value;
}
struct Plan {float focus=0,shift=0,shiftX=0,shiftY=0;camera::Matrix plane{};};
// Explicit measured-surface trial: no game ID and no guessed cutscene depth.
inline bool SceneSurfaceEnabled(){const char*p=::rmgxr::frame_environment::Get(::rmgxr::frame_environment::Key::SCENE_SURFACE);return p&&p[0]=='1';}
inline bool PerspectiveSurfaceLens(const camera::Matrix&inverse){
 for(float v:inverse)if(!std::isfinite(v))return false;
 for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,10U})if(inverse[i]!=0)return false;
 if(std::abs(inverse[14]+1)>.00001f||inverse[0]<=0||inverse[5]<=0)return false;
 const float fx=1/inverse[0],fy=1/inverse[5];
 if(fx<.1f||fy<.1f||fx>256||fy>256||fy/fx<.5f||fy/fx>2)return false;
 const float nearW=inverse[15]-inverse[11],farW=inverse[15]+inverse[11];
 return nearW>farW&&farW>0;
}

inline bool ViewportInverse(const float*scale,const float*translate,float width,float height,camera::Matrix&out){
    out={};
    if(!scale||!translate||!std::isfinite(width)||!std::isfinite(height)||width<=0||height<=0)return false;
    for(unsigned i=0;i<2;++i)if(!std::isfinite(scale[i])||!std::isfinite(translate[i])||scale[i]<=0)return false;
    if(scale[0]>width*8||scale[1]>height*8||std::abs(translate[0])>width*16||std::abs(translate[1])>height*16)return false;
    out[0]=width/(2*scale[0]);out[5]=height/(2*scale[1]);out[10]=out[15]=1;
    out[12]=(width*.5f-translate[0])/scale[0];out[13]=(translate[1]-height*.5f)/scale[1];
    return true;
}
struct FramingCache {
    camera::Matrix source{},raster{};bool valid=false;
    void Reset(){*this={};}
    void Observe(const camera::Matrix&game,const camera::Matrix&screen){source=game;raster=screen;valid=true;}
    bool Get(const camera::Matrix&game,camera::Matrix&out)const{
        if(!valid)return false;for(unsigned i=0;i<16;++i)if(std::abs(game[i]-source[i])>1e-7f)return false;
        out=raster;return true;
    }
};
inline FramingCache framing;
inline bool Make(const camera::Matrix&inverse,float focus,Plan&out) {
    out={};if(!std::isfinite(focus)||focus<=0)return false;
    for(float v:inverse)if(!std::isfinite(v))return false;
    // Canonical, unit-W perspective only. Normal lenses, orthographic HUDs,
    // camera-baked/reflected/sheared projections retain existing transforms.
    for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,10U})if(inverse[i]!=0)return false;
    if(std::abs(inverse[14]+1)>.00001f||inverse[0]<=0||inverse[5]<=0)return false;
    const float fx=1/inverse[0],fy=1/inverse[5];
    if(fx<8||fx>256||fy<8||fy>256||fy/fx<.75f||fy/fx>2)return false;
    const float nw=inverse[15]-inverse[11],fw=inverse[15]+inverse[11];
    if(nw<=0||fw<=0)return false;
    const float nearDistance=1/nw,farDistance=1/fw;
    if(nearDistance<128||focus<nearDistance||focus>farDistance)return false;
    out.focus=focus;out.shift=focus*(1-inverse[0]);
    out.shiftX=-focus*inverse[12];out.shiftY=-focus*inverse[13];
    out.plane[0]=focus*inverse[0];out.plane[5]=focus*inverse[5];
    out.plane[12]=focus*inverse[12];out.plane[13]=focus*inverse[13];
    out.plane[14]=-focus;out.plane[15]=1;
    if(!std::isfinite(out.shift)||!std::isfinite(out.shiftX)||!std::isfinite(out.shiftY))return false;
    for(float v:out.plane)if(!std::isfinite(v))return false;
    return true;
}
// A narrow scene can use a different clip-W range than the board calibration.
// Learn ONE shared focus from actual vertices, never one shift per object.
template<class Params>inline float FocusSample(const Params&p){
 const unsigned count=p.elements?p.elementsCount:p.verticesCount;
 if(!p.vertices||count<3||!p.verticesCount||count>65536||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return 0;
 std::array<float,16>depth{};unsigned used=0;
 for(unsigned i=0;i<std::min(count,16U);++i){const unsigned at=i*(count-1)/(std::min(count,16U)-1);
  const unsigned index=!p.elements?at:unsigned(p.elementsType)==0x1401U?static_cast<const std::uint8_t*>(p.elements)[at]:static_cast<const std::uint16_t*>(p.elements)[at];
  if(index>=p.verticesCount)return 0;const auto&v=p.vertices[index];
  if(v.modify||!std::isfinite(v.w)||v.w<=0)return 0;depth[used++]=v.w;
 }
 std::sort(depth.begin(),depth.begin()+used);return depth[used/2];
}
class DepthFocusTracker {
 camera::Matrix workLens{},knownLens{};std::array<float,128>values{};unsigned count=0,stable=0,misses=0;float focus=0;bool ready=false;
 static bool Same(const camera::Matrix&a,const camera::Matrix&b){for(unsigned i=0;i<16;++i)if(std::abs(a[i]-b[i])>1e-7f)return false;return true;}
public:
 void Reset(){*this={};}
 void Observe(const camera::Matrix&lens,float depth){
  Plan check;if(!SceneSurfaceEnabled()||!Make(lens,depth,check))return;
  if(!count)workLens=lens;if(!Same(workLens,lens)||count==values.size())return;values[count++]=depth;
 }
 void EndFrame(bool source=true){
  if(!source)return;
  if(count>=8){std::sort(values.begin(),values.begin()+count);const float next=values[count/2];
   const bool consistent=Same(workLens,knownLens)&&focus>0&&std::abs(next-focus)<=focus*.25f;
   stable=consistent?std::min(stable+1,3U):1;ready=stable>=2;misses=0;
   // Ignore tiny animation-driven changes instead of adding camera vibration.
   if(!consistent||std::abs(next-focus)>focus*.02f)focus=next;knownLens=workLens;
  }else if(++misses>3){ready=false;stable=0;focus=0;}
  count=0;
 }
 bool Get(const camera::Matrix&lens,float&out)const{if(!ready||!Same(lens,knownLens))return false;out=focus;return true;}
 float DiagnosticFocus()const{return ready?focus:0;}
};
inline DepthFocusTracker sceneFocus;
inline bool CameraPlan(const camera::Matrix&sourceLens,const camera::Matrix&rasterLens,Plan&out){
 if(Make(rasterLens,RuntimeFocus(),out))return true;
 float focus=0;return SceneSurfaceEnabled()&&sceneFocus.Get(sourceLens,focus)&&Make(rasterLens,focus,out);
}
inline camera::Matrix ShiftView(const camera::Matrix&eye,const Plan&p) {
    auto out=eye;
    for(unsigned row=0;row<4;++row)out[12+row]+=eye[row]*p.shiftX+eye[4+row]*p.shiftY+eye[8+row]*p.shift;
    return out;
}
inline camera::Matrix Background(const camera::Matrix&eye,const Plan&p) {
    return camera::Multiply(ShiftView(eye,p),p.plane);
}
// Exact ray/plane intersection in homogeneous coordinates. Original UVs and
// relative actor XYZ remain intact; only the source artwork is placed on a
// measured surface instead of a guessed front-facing plane.
inline bool Surface(const camera::Matrix&inverse,const Plan&fit,
                    const inspector::ViewPlaneEvidence&e,camera::Matrix&out){
    if(!e.valid||!std::isfinite(e.distance))return false;
    out={};
    for(unsigned col:{0U,1U,3U}){
        const unsigned at=col*4;
        for(unsigned r=0;r<3;++r){if(!std::isfinite(e.normal[r]))return false;
            out[at+r]=float(e.distance*inverse[at+r]);
            out[at+3]-=float(e.normal[r]*inverse[at+r]);}
    }
    if(out[15]<0)for(auto&v:out)v=-v;
    for(float u:{-1.f,1.f})for(float v:{-1.f,1.f}){
        const float w=out[3]*u+out[7]*v+out[15];
        const float z=out[2]*u+out[6]*v+out[14];
        if(!std::isfinite(w)||!std::isfinite(z)||w<.00001f||
           z/w+fit.shift>=-fit.focus*.001f)return false;
    }
    for(float v:out)if(!std::isfinite(v))return false;
    return true;
}
class SurfaceTracker {
    struct Bucket {
        inspector::ViewPlaneEvidence plane{};
        std::array<double,3> lo{},hi{};unsigned count=0;
    };
    std::array<Bucket,16> buckets{};
    camera::Matrix workLens{},knownLens{};
    inspector::ViewPlaneEvidence known{};
    unsigned stable=0,misses=0;bool working=false,ready=false;
    static bool Same(const camera::Matrix&a,const camera::Matrix&b){
        for(unsigned i=0;i<16;++i)if(std::abs(a[i]-b[i])>1e-7f)return false;return true;
    }
public:
    void Reset(){*this={};}
    void Observe(const camera::Matrix&lens,const inspector::ViewPlaneEvidence&e){
        Plan fit;
        const bool telephoto=Make(lens,RuntimeFocus(),fit);
        const bool scene=!telephoto&&SceneSurfaceEnabled()&&PerspectiveSurfaceLens(lens);
        if((!telephoto&&!scene)||!e.valid||e.span<1||e.maxError>std::max(.001,e.span*.0001)||
           (telephoto&&std::abs(e.normal[1])<.25)||std::abs(e.normal[2])<.1)return;
        if(!working){workLens=lens;working=true;}
        if(!Same(workLens,lens))return;
        for(auto&b:buckets){
            bool same=b.count&&std::abs(b.plane.distance-e.distance)<.25;
            for(unsigned i=0;i<3;++i)same&=std::abs(b.plane.normal[i]-e.normal[i])<.001;
            if(b.count&&!same)continue;
            if(!b.count){b.plane=e;b.lo=b.hi=e.center;}
            for(unsigned i=0;i<3;++i){b.lo[i]=std::min(b.lo[i],e.center[i]);b.hi[i]=std::max(b.hi[i],e.center[i]);}
            b.plane.span=std::max(b.plane.span,e.span);++b.count;return;
        }
    }
    void EndFrame(bool sourceDraws=true){
        if(!sourceDraws)return; // Duplicate/empty presentation does not age game-frame evidence.
        const Bucket*best=nullptr;
        for(const auto&b:buckets)if(!best||b.count>best->count)best=&b;
        double spread2=0;if(best)for(unsigned i=0;i<3;++i)spread2+=(best->hi[i]-best->lo[i])*(best->hi[i]-best->lo[i]);
        if(best&&best->count>=8&&spread2>4*best->plane.span*best->plane.span){
            stable=Same(knownLens,workLens)?std::min(stable+1,3U):1;
            known=best->plane;knownLens=workLens;ready=stable>=2;misses=0;
        }else if(++misses>3){ready=false;stable=0;known={};}
        buckets={};working=false;
    }
    unsigned SamplesForDiagnostics()const{unsigned count=0;for(const auto&b:buckets)count+=b.count;return count;}
    bool ReadyForDiagnostics()const{return ready;}
    const char*Reason(const camera::Matrix&lens,const Plan&fit,const camera::Matrix&rasterLens)const{
        if(!ready)return "surface-not-ready";if(!Same(lens,knownLens))return "surface-lens-mismatch";
        camera::Matrix ignored;return Surface(rasterLens,fit,known,ignored)?"surface-valid":"ray-plane-domain-rejected";
    }
    bool Get(const camera::Matrix&lens,const Plan&fit,camera::Matrix&out,const camera::Matrix*rasterLens=nullptr)const{
        return ready&&Same(lens,knownLens)&&Surface(rasterLens?*rasterLens:lens,fit,known,out);
    }
};
inline SurfaceTracker ground;
// Opt-in numeric trace only: no graphics calls, retained images or mode changes.
inline bool TraceEnabled(){static const bool enabled=[] {const char*p=std::getenv("RMG_XR_TELEPHOTO_TRACE");return p&&p[0]=='1';}();return enabled&&RuntimeFocus()>0;}
struct FrameDiagnostics {
    unsigned backgrounds=0,fitted=0,grounded=0,front=0,unfitted=0,framingMiss=0;
    unsigned cameraFit=0,cameraNoFit=0,nativeOk=0,nativeFailed=0,hudRoutes=0;
    const char*nativeReason="none";
    float minScale=1e9f,maxScale=-1e9f,minCentre=1e9f,maxCentre=-1e9f;
    float minShift=1e9f,maxShift=-1e9f,minZ=1e9f,maxZ=-1e9f;
    const char*reason="none";
    void Camera(bool fit,float scale,float centre){
        if(!TraceEnabled())return;cameraFit+=fit;cameraNoFit+=!fit;
        if(std::isfinite(scale)){minScale=std::min(minScale,scale);maxScale=std::max(maxScale,scale);}
        if(std::isfinite(centre)){minCentre=std::min(minCentre,centre);maxCentre=std::max(maxCentre,centre);}
    }
    void Backdrop(bool fit,bool onGround,bool framed,const Plan&p,const char*why){
        if(!TraceEnabled())return;++backgrounds;fitted+=fit;grounded+=onGround;front+=fit&&!onGround;unfitted+=!fit;framingMiss+=!framed;
        if(fit){minShift=std::min(minShift,p.shift);maxShift=std::max(maxShift,p.shift);
            if(std::abs(p.plane[15])>1e-8f){const float z=p.plane[14]/p.plane[15];minZ=std::min(minZ,z);maxZ=std::max(maxZ,z);}}
        if(fit&&!onGround)reason=why;
    }
    unsigned Signature()const{return (grounded?1U:0U)|(front?2U:0U)|(unfitted?4U:0U)|(cameraFit?8U:0U)|(cameraNoFit?16U:0U)|(framingMiss?32U:0U);}
};
inline FrameDiagnostics diagnostics;

}
