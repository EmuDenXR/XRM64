#pragma once
// Included after the desktop OpenGL, Qt and OpenXR headers.
#include "AsyncWglContext.hpp"
#include "XRFrameExchange.hpp"
#include "XRClockReport.hpp"
#include "MotionCadence.hpp"
#include "MotionGPU.hpp"
#include "MotionProjection.hpp"
#include "../../RMG-Core/VRFixes.hpp"
#include <cstdlib>
#include <atomic>
#include <condition_variable>
#include <thread>

namespace rmgxr::async_xr {

struct Layers {
    bool world=false,hud=false,panel=false,reusePanel=false;
    bool interpolate=false;
    int motionRequest=-2;
    XrSpace space=XR_NULL_HANDLE;
    std::array<XrCompositionLayerProjectionView,2> eyes{};
    XrCompositionLayerQuad ui{XR_TYPE_COMPOSITION_LAYER_QUAD};
    XrCompositionLayerQuad editor{XR_TYPE_COMPOSITION_LAYER_QUAD};
};

// The emulation thread owns draw FBOs and metadata. Only the second context
// owns OpenXR frame order and swapchain image access while the session runs.
// No runtime texture name, pointer into a stack frame, or Qt context crosses
// from the emulation thread into a queued frame.
class Presenter {
public:
    using Mailbox=Exchange<Layers>;
    enum : int { World=Mailbox::World, Hud=Mailbox::Hud, Panel=Mailbox::Panel };
    using Images=std::vector<XrSwapchainImageOpenGLKHR>;
    SharedContext context;
    ClockReport clock;
    bool Enabled()const{return context.Rc()!=nullptr;}
    struct Binding {
        SharedContext& ctx;
        bool bound=false;
        explicit Binding(SharedContext& c):ctx(c),bound(c.Rc()&&c.Bind()){}
        bool Good()const{return !ctx.Rc()||bound;}
        bool Restore(){if(!bound)return true;if(!ctx.Restore())return false;bound=false;return true;}
        ~Binding(){Restore();}
    };
private:
    struct Destination {
        XrSwapchain chain=XR_NULL_HANDLE;
        const Images* images=nullptr;
        GLsizei width=0,height=0;
    };
    struct Slot {
        GLuint texture[2]{};
        GLsync ready=nullptr,consumed=nullptr;
        double timestamp=0;
    };
    struct Plane {
        Destination dest[2]{};
        Slot buffer[Mailbox::Count]{};
        int writing=-1;
        std::uint64_t displayed=0;
    };
    Plane planes[Mailbox::Planes]{};
    Mailbox box;
    GLenum format=GL_RGBA8;
    XrSession session=XR_NULL_HANDLE;
    XrEnvironmentBlendMode blend=XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
    std::atomic<bool> stopping{false};
    std::atomic<int> failure{0};
    std::thread worker;
    std::mutex timingMutex;
    std::condition_variable started;
    XrFrameState timing{XR_TYPE_FRAME_STATE};
    // Loaded once from the owner's ICD. The worker never uses Qt's
    // thread-local function dispatch or GL state from the producer.
    void (APIENTRY *copyImage)(GLuint,GLenum,GLint,GLint,GLint,GLint,
                               GLuint,GLenum,GLint,GLint,GLint,GLint,GLsizei,GLsizei,GLsizei)=nullptr;
    GLsync (APIENTRY *fence)(GLenum,GLbitfield)=nullptr;
    void (APIENTRY *waitSync)(GLsync,GLbitfield,GLuint64)=nullptr;
    void (APIENTRY *deleteSync)(GLsync)=nullptr;
    void (APIENTRY *flush)()=nullptr;
    void (APIENTRY *finish)()=nullptr;
    GLenum (APIENTRY *error)()=nullptr;
    void Fail(int reason){failure.store(reason);started.notify_all();}
    bool Check(XrResult result){if(XR_SUCCEEDED(result))return true;Fail(int(result));return false;}
    static unsigned Views(int p){return p==World?2u:1u;}
    void Discard(GLsync& value){if(value){deleteSync(value);value=nullptr;}}
    void Order(GLsync& value){
        if(value){waitSync(value,0,GL_TIMEOUT_IGNORED);Discard(value);}
    }
    bool Upload(const Destination& d,GLuint texture,GLsync* consumed) {
        if(!texture||!d.chain||!d.images){Fail(11);return false;}
        XrSwapchainImageAcquireInfo a{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
        uint32_t index=0;
        if(!Check(xrAcquireSwapchainImage(d.chain,&a,&index)))return false;
        XrSwapchainImageWaitInfo w{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
        // Permit shutdown even if the compositor stops returning images.
        // A timed-out acquire cannot be released. Retire that session instead.
        w.timeout=50000000; // 50 ms, not a frame pacing interval
        XrResult result;
        do {
            result=xrWaitSwapchainImage(d.chain,&w);
            if(result==XR_TIMEOUT_EXPIRED&&stopping.load()){Fail(15);return false;}
        } while(result==XR_TIMEOUT_EXPIRED);
        if(!Check(result))return false;
        bool valid=index<d.images->size();
        if(valid){
            // No color conversion: source and destination have the same
            // immutable format, including the MR chroma key and HUD alpha.
            copyImage(texture,GL_TEXTURE_2D,0,0,0,0,d.images->at(index).image,
                      GL_TEXTURE_2D,0,0,0,0,d.width,d.height,1);
            valid=error()==GL_NO_ERROR;
            // The last plane copy is our final read of this slot. Submit
            // the reuse fence with the flush already needed before release.
            if(consumed)*consumed=fence(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
            flush();
        }
        XrSwapchainImageReleaseInfo release{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
        if(!Check(xrReleaseSwapchainImage(d.chain,&release)))return false;
        if(!valid)Fail(12);
        return valid;
    }
    bool UploadPlane(int p,const Mailbox::Ref& ref) {
        auto& plane=planes[p];
        if(ref.slot<0){Fail(13);return false;}
        if(ref.serial==plane.displayed)return true;
        auto& slot=plane.buffer[ref.slot];
        // Isolate errors left by a runtime call in this same GL context.
        for(unsigned i=0;i<8 && error()!=GL_NO_ERROR;++i){}
        Order(slot.ready);
        // A live mode switch can re-read an already consumed mailbox slot.
        // This context's next fence also covers its previous reads.
        Discard(slot.consumed);
        bool ok=true;
        const auto views=Views(p);
        for(unsigned eye=0;eye<views&&ok;++eye)
            ok=Upload(plane.dest[eye],slot.texture[eye],eye+1==views?&slot.consumed:nullptr);
        if(!ok&&!slot.consumed){
            // An acquire/wait failure may leave only the first eye in flight.
            slot.consumed=fence(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
            flush();
        }
        if(!slot.consumed){finish();Fail(14);return false;}
        if(ok)plane.displayed=ref.serial;
        return ok;
    }
    using EyeViews=std::array<XrCompositionLayerProjectionView,2>;
    MotionCadence cadence;
    MotionGPU motion;
    MotionGPU::EyeRotations rotations{};
    bool motionCompatible=false,historyReady=false,pairReady=false;
    EyeViews prior{},current{},shown{};
    int rate=0,requestedRate=0;
    bool generated=false;
    static float Dot(const XrQuaternionf& a,const XrQuaternionf& b){
        return a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w;
    }
    static bool SameProjection(const EyeViews& a,const EyeViews& b){
        for(int i=0;i<2;++i)
            if(std::memcmp(&a[i].fov,&b[i].fov,sizeof(XrFovf)))return false;
        return true;
    }
    static bool Compatible(const EyeViews& a,const EyeViews& b){
        for(int i=0;i<2;++i){
            const auto& p=a[i].pose.position;const auto& q=b[i].pose.position;
            const float dx=p.x-q.x,dy=p.y-q.y,dz=p.z-q.z;
            // Rotation is compensated in ray space. Translation still
            // lacks per-pixel depth. Limit the warp to 2 degrees / 2 cm.
            if(!(dx*dx+dy*dy+dz*dz<.0004f) ||
               !(std::abs(Dot(a[i].pose.orientation,b[i].pose.orientation))>.9998477f))return false;
        }
        return true;
    }
    bool PresentWorld(const Mailbox::Snapshot& snap,double period,double now,
                      XrCompositionLayerProjection& world,bool& fresh,bool& held){
        const auto& ref=snap.ref[World];
        auto& plane=planes[World];
        auto original=[&](){
            historyReady=pairReady=false;
            shown=snap.layers.eyes;
            fresh=ref.serial!=plane.displayed;
            held=!fresh;
            return UploadPlane(World,ref);
        };
        if(!rate||!snap.layers.interpolate||ref.slot<0){
            cadence.Reset();return original();
        }
        auto& slot=plane.buffer[ref.slot];
        const bool changed=cadence.New(ref.serial);
        if(changed){prior=current;current=snap.layers.eyes;}
        auto action=cadence.Tick(rate,period,now,ref.serial,slot.timestamp,
                                 !changed || SameProjection(prior,current));
        // At native rate, present straight from the producer. Avoid two
        // full-size history copies and keep observing the source clock.
        if(!cadence.NeedsHistory())return original();
        if(changed){
            for(int i=0;i<8 && error()!=GL_NO_ERROR;++i){}
            const auto& d=plane.dest[0];
            if(d.width!=plane.dest[1].width||d.height!=plane.dest[1].height||
               !motion.Init(format,d.width,d.height)){
                motion.Clear();rate=0;return original();
            }
            Order(slot.ready);
            if(!motion.Capture(slot.texture,copyImage)){
                finish();motion.Clear();rate=0;return original();
            }
            // Capture was the last read of the producer's slot. History
            // textures are worker-owned and never read by the producer.
            Discard(slot.consumed);
            slot.consumed=fence(GL_SYNC_GPU_COMMANDS_COMPLETE,0);flush();
            if(!slot.consumed){finish();Fail(14);return false;}
            pairReady=historyReady;
            historyReady=true;
            motionCompatible=pairReady && Compatible(prior,current);
            for(int i=0;i<2 && motionCompatible;++i)
                motionCompatible=MotionRotation(prior[i].pose,current[i].pose,current[i].fov,rotations[i]);
        }
        // Re-seed after a bypass. Never read the pre-bypass eye images.
        if(!pairReady)action=MotionCadence::Action::Source;
        fresh=changed;
        const float t=action==MotionCadence::Action::Generated ? cadence.Fraction(motionCompatible) : 1.f;
        auto source=t==1 ? ref.serial : t==0 ? ref.serial-1 : 0;
        if(action==MotionCadence::Action::Hold || (source && source==plane.displayed)){
            world.views=shown.data();held=true;return true;
        }
        const GLuint* pair=motion.Latest();
        shown=current;
        if(action==MotionCadence::Action::Generated){
            pair=motion.Render(t,&rotations);
            if(pair){
                // MotionResolve always samples one real image, even on a
                // rejected fit. Submit that camera pose for timewarp. A
                // fractional pose makes unchanged fallback pixels oscillate.
                if(t<.5f)for(int i=0;i<2;++i)shown[i].pose=prior[i].pose;
                generated=t>0 && t<1;
            }else{
                pair=motion.Latest();rate=0;
                source=ref.serial;
            }
        }
        world.views=shown.data();
        if(!Upload(plane.dest[0],pair[0],nullptr)||!Upload(plane.dest[1],pair[1],nullptr))return false;
        plane.displayed=source;
        return true;
    }
    void Loop(){
        if(!context.Bind()){Fail(1);return;}
        while(!stopping.load()){
            XrFrameWaitInfo wait{XR_TYPE_FRAME_WAIT_INFO};
            XrFrameState state{XR_TYPE_FRAME_STATE};
            const auto t0=ClockReport::Now();
            const auto wr=xrWaitFrame(session,&wait,&state);
            if(!Check(wr)||wr==XR_SESSION_LOSS_PENDING){Fail(int(wr));break;}
            const auto t1=ClockReport::Now();
            XrFrameBeginInfo begin{XR_TYPE_FRAME_BEGIN_INFO};
            if(!Check(xrBeginFrame(session,&begin)))break;
            {
                std::lock_guard<std::mutex> guard(timingMutex);
                timing=state;
            }
            started.notify_all();
            const auto snapshot=box.Take();
            const auto& layer=snapshot.layers;
            // Only the presenting context may retire GL resources. Re-seed
            // with the current source on a live change (including Cancel).
            if(RMGVRFixes::DeveloperInterpolation && layer.motionRequest!=-2 && layer.motionRequest!=requestedRate){
                rate=requestedRate=layer.motionRequest;
                cadence.Reset();
                prior={};current={};shown={};
                if(!rate){
                    motion.Clear();
                    planes[World].displayed=0;
                }
            }
            XrCompositionLayerProjection world{XR_TYPE_COMPOSITION_LAYER_PROJECTION};
            world.space=layer.space;world.views=layer.eyes.data();world.viewCount=2;
            const XrCompositionLayerBaseHeader* list[3]{};
            unsigned n=0;
            bool fresh=false,held=false,hud=false;
            generated=false;
            if(!layer.world||!state.shouldRender)cadence.Reset();
            if(state.shouldRender&&!stopping.load()){
                if(layer.world){
                    if(PresentWorld(snapshot,double(state.predictedDisplayPeriod)/1e6,t1,world,fresh,held)){
                        list[n++]=reinterpret_cast<const XrCompositionLayerBaseHeader*>(&world);
                    }
                }
                if(layer.hud&&!failure.load()&&UploadPlane(Hud,snapshot.ref[Hud])){
                    list[n++]=reinterpret_cast<const XrCompositionLayerBaseHeader*>(&layer.ui);
                    hud=true;
                }
                if(layer.panel&&!failure.load()&&UploadPlane(Panel,snapshot.ref[Panel]))
                    list[n++]=reinterpret_cast<const XrCompositionLayerBaseHeader*>(&layer.editor);
            }
            box.Release();
            // Never display half a pair on a failed transfer. The descriptors
            // live in snapshot through xrEndFrame, including the original pose.
            if(failure.load()||stopping.load())n=0;
            XrFrameEndInfo end{XR_TYPE_FRAME_END_INFO};
            end.displayTime=state.predictedDisplayTime;end.environmentBlendMode=blend;
            end.layerCount=n;end.layers=n?list:nullptr;
            const auto t2=ClockReport::Now();
            if(!Check(xrEndFrame(session,&end)))break;
            clock.Submit(double(state.predictedDisplayPeriod)/1e6,t1-t0,
                         ClockReport::Now()-t2,t2-t1,fresh,held,!n,hud,generated,rate);
            if(failure.load())break;
        }
        finish();
        motion.Clear();
        context.Unbind();
    }
public:
    ~Presenter(){Stop();}
    bool Create(QOpenGLContext* gl,HDC dc,HGLRC rc){
        auto resolve=[&](auto& fn,const char* name){
            fn=reinterpret_cast<std::remove_reference_t<decltype(fn)>>(gl->getProcAddress(name));
            return fn!=nullptr;
        };
        motion.Load(resolve);
        return resolve(copyImage,"glCopyImageSubData") && resolve(fence,"glFenceSync")
            && resolve(waitSync,"glWaitSync") && resolve(deleteSync,"glDeleteSync")
            && resolve(flush,"glFlush") && resolve(finish,"glFinish")
            && resolve(error,"glGetError") && context.Create(dc,rc);
    }
    void SetDestination(int p,unsigned eye,XrSwapchain chain,const Images& images,int width,int height){
        planes[p].dest[eye]={chain,&images,width,height};
    }
    // Owner only. Allocate lazily, reattach an application texture to the
    // normal draw FBO. The GPU waits for old reads, never the emulator CPU.
    GLuint Target(QOpenGLExtraFunctions* gl,int p,unsigned eye=0,unsigned* index=nullptr){
        auto& plane=planes[p];
        if(plane.writing<0){
            plane.writing=box.Free(p);
            if(plane.writing<0){Fail(21);return 0;}
            auto& s=plane.buffer[plane.writing];
            Order(s.consumed);
            Discard(s.ready); // superseded before consumption, same writer
        }
        auto& tex=plane.buffer[plane.writing].texture[eye];
        if(!tex){
            const auto& d=plane.dest[eye];
            if(!d.chain||!d.width||!d.height){Fail(22);return 0;}
            GLint saved=0;
            gl->glGetIntegerv(GL_TEXTURE_BINDING_2D,&saved);
            gl->glGenTextures(1,&tex);
            gl->glBindTexture(GL_TEXTURE_2D,tex);
            gl->glTexStorage2D(GL_TEXTURE_2D,1,format,d.width,d.height);
            gl->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
            gl->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            gl->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
            gl->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
            gl->glBindTexture(GL_TEXTURE_2D,saved);
        }
        // Expose the slot only after ordering any outstanding reader.
        // A cached FBO never bypasses mailbox ownership or the reuse fence.
        if(index)*index=unsigned(plane.writing);
        return tex;
    }
    bool Publish(const Layers& layers,bool world,bool hud){
        const bool commit[]={world,hud,layers.panel&&!layers.reusePanel};
        std::array<int,Mailbox::Planes> updates{-1,-1,-1};
        for(int p=0;p<Mailbox::Planes;++p){
            auto& plane=planes[p];
            if(commit[p]){
                if(plane.writing<0){Fail(23);return false;}
                updates[p]=plane.writing;
                auto& s=plane.buffer[plane.writing];
                if(p==World)s.timestamp=ClockReport::Now();
                s.ready=fence(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
                if(!s.ready){Fail(24);return false;}
            }
            plane.writing=-1;
        }
        if(world||hud||commit[Panel])flush();
        const bool dropped=box.Publish(layers,updates);
        if(world)clock.Produce(dropped);
        return !failure.load();
    }
    int Failure()const{return failure.load();}
    bool Start(XrSession target,XrEnvironmentBlendMode mode,GLenum color){
        if(worker.joinable()||failure.load())return false;
        session=target;blend=mode;format=color;
        stopping=false;failure=0;timing={XR_TYPE_FRAME_STATE};
        // Only the current supported session can request generated frames.
        // Do not inherit an environment override from an older dev launcher.
        rate=requestedRate=0;
        cadence.Reset();current={};shown={};
        box.Reset();
        for(auto& p:planes){p.displayed=0;p.writing=-1;}
        try{worker=std::thread([this]{Loop();});}catch(...){Fail(2);return false;}
        return true;
    }
    bool Prediction(XrFrameState& state){
        std::unique_lock<std::mutex> guard(timingMutex);
        // A pose needs an initial runtime timestamp. This handshake is only
        // needed once, never when the runtime misses a subsequent deadline.
        if(!timing.predictedDisplayTime)
            started.wait_for(guard,std::chrono::seconds(2),[&]{return timing.predictedDisplayTime||failure.load();});
        state=timing;
        return state.predictedDisplayTime>0&&!failure.load();
    }
    void Stop(){
        stopping=true;
        if(worker.joinable())worker.join();
    }
    void Clear(QOpenGLExtraFunctions* gl){
        Stop();
        for(auto& plane:planes){
            for(auto& s:plane.buffer){
                Discard(s.ready);Discard(s.consumed);
                if(gl)gl->glDeleteTextures(2,s.texture);
            }
            plane=Plane{};
        }
        box.Reset();clock.Reset();failure=0;
    }
};
}
