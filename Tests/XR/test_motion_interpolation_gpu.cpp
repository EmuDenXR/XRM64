#include <QGuiApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <array>
#include <cassert>
#include <cmath>
#include <cstring>
#include <iostream>
#include <type_traits>
#include <vector>
#include "MotionGPU.hpp"
#include "MotionProjection.hpp"

namespace {
constexpr int W=512,H=320;
using Pixel=std::array<unsigned char,4>;
using Image=std::vector<Pixel>;

// Observe only MotionGPU's submissions, excluding framebuffer readback.
PFNGLDISPATCHCOMPUTEPROC dispatchCompute=nullptr;
PFNGLMEMORYBARRIERPROC memoryBarrier=nullptr;
int searches=0,refinements=0,warps=0,barriers=0;
void APIENTRY countDispatch(GLuint x,GLuint y,GLuint z){
    assert(z==2);
    if(x==1 && y==1)++searches;
    else if(x==16 && y==2)++refinements;
    else{
        assert(x==(W+7)/8 && y==(H+7)/8);
        ++warps;
    }
    dispatchCompute(x,y,z);
}
void APIENTRY countBarrier(GLbitfield flags){
    ++barriers;
    memoryBarrier(flags);
}

// Independent pinhole renderer, with opposite lens offsets for the eyes.
// Express pan in pixels of the selected real frame, as timewarp will.
Image panorama(double yaw,double pan,int eye) {
    Image result(W*H);
    const double c=std::cos(yaw),s=std::sin(yaw),l=eye?-.35:-.41;
    auto wave=[](double t){return static_cast<unsigned char>(128+98*std::sin(t));};
    for(int y=0;y<H;++y)for(int x=0;x<W;++x){
        const double u=l+.76*(x+.5-pan)/W,v=-.26+.48*(y+.5)/H;
        const double z=c+s*u;
        const double a=((c*u-s)/z-l)*W/.76,b=(v/z+.26)*H/.48;
        result[y*W+x]={wave(.22*a+.11*b),wave(.17*a-.18*b),wave(.35*a+.09*b),255};
    }
    return result;
}

// The user is looking straight ahead while the game camera rotates.
// A wide lens moves the edges much further than the image centre.
Image gameTurn(double yaw,int eye){
    Image result(W*H);
    const double c=std::cos(yaw),s=std::sin(yaw),l=eye?-.92:-1.08;
    auto wave=[](double t){return static_cast<unsigned char>(128+98*std::sin(t));};
    for(int y=0;y<H;++y)for(int x=0;x<W;++x){
        const double u=l+2.*(x+.5)/W,v=-.625+1.25*(y+.5)/H,z=c+s*u;
        const double a=((c*u-s)/z-l)*W/2.,b=(v/z+.625)*H/1.25;
        result[y*W+x]={wave(.22*a+.11*b),wave(.17*a-.18*b),wave(.35*a+.09*b),255};
    }
    return result;
}

Image approach(double amount){
    Image result(W*H);
    auto wave=[](double t){return static_cast<unsigned char>(125+99*std::cos(t));};
    for(int y=0;y<H;++y)for(int x=0;x<W;++x){
        const double u=(x+.5-W*.5-2*amount)/(1+6*amount/(W*.5));
        const double v=(y+.5-H*.5+amount)/(1+6*amount/(W*.5));
        result[y*W+x]={wave(.22*u+.11*v),wave(.17*u-.18*v),wave(.35*u+.09*v),255};
    }
    return result;
}

// A translated textured rectangle over a stationary background. The ideal
// halfway image comes from the same analytic scene, independently of GL.
Image scene(int shift) {
    Image frame(W*H);
    for(int y=0;y<H;++y)for(int x=0;x<W;++x){
        const int u=x-shift;
        auto& pixel=frame[y*W+x];
        pixel={static_cast<unsigned char>(20+x%64),34,68,255};
        if(u>=144 && u<368 && y>=80 && y<240){
            auto wave=[](double t){return static_cast<unsigned char>(140+95*std::sin(t));};
            pixel={wave(.22*u+.11*y),wave(.17*u-.18*y),wave(.35*u+.09*y),255};
        }
    }
    return frame;
}

void checkMovement(const Image& mid,const Image& a,const Image& b,int direction) {
    const auto truth=scene(direction*4);
    long long error=0,first=0,last=0,blend=0;
    for(int y=0;y<H;++y)for(int x=0;x<W;++x){
        const int i=y*W+x;
        assert(mid[i][3]==255);
        // Outside the moving object and the motion search neighborhood.
        if(x<64 || x>=448 || y<16 || y>=304)assert(mid[i]==truth[i]);
        // The central area has valid correspondences in both images.
        if(x<184 || x>=328 || y<120 || y>=200)continue;
        for(int c=0;c<3;++c){
            const int target=truth[i][c];
            error+=std::abs(mid[i][c]-target);
            first+=std::abs(a[i][c]-target);
            last+=std::abs(b[i][c]-target);
            blend+=std::abs((a[i][c]+b[i][c])/2-target);
        }
    }
    std::cout<<"dx="<<direction*8<<" absolute error motion="<<error
             <<" old="<<first<<" new="<<last<<" blend="<<blend<<std::endl;
    assert(first>0 && last>0 && blend>0);
    assert(error*2<first && error*2<last && error<blend);
}
}

int main(int argc,char** argv){
    QGuiApplication app(argc,argv);
    QSurfaceFormat format;
    format.setVersion(4,3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    QOffscreenSurface surface;
    surface.setFormat(format);
    surface.create();
    QOpenGLContext ctx;
    ctx.setFormat(format);
    assert(ctx.create() && ctx.makeCurrent(&surface));
    auto* gl=ctx.extraFunctions();
    gl->initializeOpenGLFunctions();
    std::cout<<"GL_RENDERER="<<gl->glGetString(GL_RENDERER)<<std::endl;
    auto copy=reinterpret_cast<PFNGLCOPYIMAGESUBDATAPROC>(ctx.getProcAddress("glCopyImageSubData"));
    assert(copy);
    rmgxr::async_xr::MotionGPU gpu;
    gpu.Load([&](auto& fn,const char* symbol){
        using Proc=std::remove_reference_t<decltype(fn)>;
        fn=reinterpret_cast<Proc>(ctx.getProcAddress(symbol));
        if(!fn)return false;
        if constexpr(std::is_same_v<Proc,PFNGLDISPATCHCOMPUTEPROC>){
            if(!std::strcmp(symbol,"glDispatchCompute")){dispatchCompute=fn;fn=countDispatch;}
        }
        if constexpr(std::is_same_v<Proc,PFNGLMEMORYBARRIERPROC>){
            if(!std::strcmp(symbol,"glMemoryBarrier")){memoryBarrier=fn;fn=countBarrier;}
        }
        return true;
    });
    assert(!gpu.Init(GL_RGBA8,0,0));
    assert(gpu.Init(GL_RGBA8,W,H));
    GLuint input[2],fbo;
    gl->glGenTextures(2,input);
    gl->glGenFramebuffers(1,&fbo);
    gl->glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    auto capture=[&](const Image& left,const Image& right,GLenum format=GL_RGBA8){
        gl->glActiveTexture(GL_TEXTURE0);
        for(int i:{0,1}){
            gl->glBindTexture(GL_TEXTURE_2D,input[i]);
            gl->glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
            gl->glTexImage2D(GL_TEXTURE_2D,0,format,W,H,0,GL_RGBA,GL_UNSIGNED_BYTE,
                             (i?right:left).data());
        }
        assert(gpu.Capture(input,copy));
    };
    auto read=[&](const GLuint* textures,int eye){
        assert(textures && textures[eye]);
        gl->glMemoryBarrier(GL_FRAMEBUFFER_BARRIER_BIT);
        gl->glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,textures[eye],0);
        assert(gl->glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
        Image output(W*H);
        gl->glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,output.data());
        assert(gl->glGetError()==GL_NO_ERROR);
        return output;
    };

    const auto stationary=scene(0),left=scene(-8),right=scene(8);
    capture(stationary,stationary);
    capture(left,right);
    assert(read(gpu.Render(0),0)==stationary && read(gpu.Render(1),1)==right);
    assert(!searches && !refinements && !warps && !barriers);
    auto* mid=gpu.Render(.5f);
    assert(searches==1 && refinements==1 && warps==1 && barriers==3);
    checkMovement(read(mid,0),stationary,left,-1);
    checkMovement(read(mid,1),stationary,right,1);
    // Reuse each eye's motion field at another fraction without recapturing.
    auto* quarter=gpu.Render(.25f);
    assert(searches==1 && refinements==1 && warps==2 && barriers==4);
    for(int eye=0;eye<2;++eye){
        auto expected=scene(eye?2:-2),actual=read(quarter,eye);
        int error=0;
        for(int y=120;y<200;++y)for(int x=184;x<328;++x)
            for(int c=0;c<3;++c)error+=std::abs(expected[y*W+x][c]-actual[y*W+x][c]);
        assert(error<144*80*3);
    }
    assert(read(gpu.Latest(),0)==left && read(gpu.Latest(),1)==right);
    // The sparse search bounds extend over stationary scenery, including
    // the first rows above the moving patch. Test both sides of the switch.
    int disturbed=0;
    for(float phase:{.25f,.49f,.5f,.51f,.75f}){
        auto* output=gpu.Render(phase);
        for(int eye=0;eye<2;++eye){
            auto frame=read(output,eye);
            for(int y=64;y<80;++y)for(int x=150;x<360;++x)
                if(frame[y*W+x]!=stationary[y*W+x])++disturbed;
        }
    }
    std::cout<<"stationary differences="<<disturbed<<std::endl;
    assert(disturbed==0);
    // A few levels of noise must not pull the stationary border along
    // with the object. Keep the nearer real sample, including its noise.
    auto noisy=left;
    for(int y=64;y<80;++y)for(int x=128;x<384;++x)noisy[y*W+x][1]+=2;
    capture(stationary,stationary);capture(noisy,noisy);
    int noiseMoved=0;
    for(float t:{.25f,.49f,.5f,.75f}){
        const auto* output=gpu.Render(t);
        for(int eye=0;eye<2;++eye){
            auto pixels=read(output,eye);
            const auto& original=t<.5f?stationary:noisy;
            for(int y=64;y<80;++y)for(int x=150;x<360;++x)
                noiseMoved+=pixels[y*W+x]!=original[y*W+x];
            if(t==.5f)checkMovement(pixels,stationary,noisy,-1);
        }
    }
    std::cout<<"Noisy background differences="<<noiseMoved<<std::endl;
    // A nearby moving subject has a slightly different horizontal speed
    // per eye. Check both sides of the source switch, not just t == .5.
    capture(stationary,stationary);
    capture(scene(8),scene(10));
    long long disparityError=0;
    for(float t:{.4999f,.5001f}){
        const auto* output=gpu.Render(t);
        for(int eye=0;eye<2;++eye){
            const auto actual=read(output,eye),truth=scene(4+eye);
            for(int y=120;y<200;++y)for(int x=184;x<328;++x)
                for(int c=0;c<3;++c)
                    disparityError+=std::abs(actual[y*W+x][c]-truth[y*W+x][c]);
        }
    }
    std::cout<<"Stereo midpoint disparity error="<<disparityError<<std::endl;
    assert(disparityError<4LL*144*80*3);
    // Only one eye has a fit. Neither eye may use a stale row or warp alone.
    for(int i:{0,1}){
        capture(stationary,stationary);
        capture(i?stationary:left,i?right:stationary);
        auto* rejected=gpu.Render(.5f);
        assert(read(rejected,0)==(i?stationary:left));
        assert(read(rejected,1)==(i?right:stationary));
    }
    // Opposing motion in the same view is not a camera pan. In particular,
    // do not synthesize hundreds of independent little waves on the ground.
    auto divided=left;
    for(int y=H/2;y<H;++y)for(int x=0;x<W;++x)divided[y*W+x]=right[y*W+x];
    capture(stationary,stationary);
    capture(divided,right);
    for(float fraction:{.125f,.25f,.375f,.625f,.75f,.875f}){
        auto* rejected=gpu.Render(fraction);
        assert(read(rejected,0)==(fraction<.5f?stationary:divided));
        assert(read(rejected,1)==(fraction<.5f?stationary:right));
    }
    capture(left,right);
    capture(left,right);
    assert(read(gpu.Render(.5f),0)==left && read(gpu.Render(.5f),1)==right);

    // A dominant shift can win a global vote despite a smaller object
    // moving the other way. Even a conflict in just one eye matters.
    auto requirePair=[&](const Image& a0,const Image& a1,const Image& b0,const Image& b1){
        capture(a0,a1);capture(b0,b1);
        int wrong=0;
        for(float t:{.25f,.49f,.5f,.75f}){
            const auto* output=gpu.Render(t);
            wrong+=read(output,0)!=(t<.5f?a0:b0);
            wrong+=read(output,1)!=(t<.5f?a1:b1);
        }
        return wrong;
    };
    auto minority=left;
    for(int y=204;y<240;++y)for(int x=0;x<W;++x)minority[y*W+x]=right[y*W+x];
    const int mixed=requirePair(stationary,stationary,minority,left);
    // Opposite full-field pans are incompatible, unlike the bounded
    // horizontal disparity exercised at the start of this test.
    const int opposed=requirePair(panorama(0,0,0),panorama(0,0,1),
                                  panorama(0,6,0),panorama(0,-6,1));
    // Two similarly moving regions on opposite sides of the screen
    // cannot be one stereo object. Their padded bounds are disjoint.
    auto west=stationary,east=stationary;
    for(int y=80;y<240;++y)for(int x=0;x<W;++x){
        if(x<216)west[y*W+x]=left[y*W+x];
        if(x>=296)east[y*W+x]=left[y*W+x];
    }
    const int disjoint=requirePair(stationary,stationary,west,east);
    std::cout<<"Incorrect eye frames with competing shifts="<<mixed
             <<" opposite pans="<<opposed<<" disjoint="<<disjoint<<std::endl;
    capture(left,right);
    Image cut(W*H,Pixel{255,0,255,255});
    Image transparent=right;
    for(auto& pixel:transparent)pixel[3]=0;
    capture(cut,transparent);
    auto* early=gpu.Render(.25f);
    assert(read(early,0)==left && read(early,1)==right);
    auto* late=gpu.Render(.75f);
    assert(read(late,0)==cut && read(late,1)==transparent);

    // Exercise both small turns and poses almost two degrees apart
    // (about 22 pixels at this resolution) at both asymmetric FOVs.
    // The compositor already applies that rotation at both endpoints.
    using namespace rmgxr::async_xr;
    XrPosef before{{0,0,0,1},{0,0,0}},after=before;
    MotionGPU::EyeRotations rotation;
    int dragged=0;
    for(double yaw:{-.0118,.0118,-.034,.034}){
        after.orientation={0,float(std::sin(yaw/2)),0,float(std::cos(yaw/2))};
        for(int i=0;i<2;++i){
            const float l=i?-.35f:-.41f;
            const XrFovf f{std::atan(l),std::atan(l+.76f),std::atan(.22f),std::atan(-.26f)};
            assert(MotionRotation(before,after,f,rotation[i]));
        }
        for(int pan:{0,6}){
            const Image a[]={panorama(0,0,0),panorama(0,0,1)};
            const Image b[]={panorama(yaw,pan,0),panorama(yaw,pan,1)};
            capture(a[0],a[1]);capture(b[0],b[1]);
            for(float t:{.25f,.49f,.5f,.51f,.75f}){
                const auto* output=gpu.Render(t,&rotation);
                for(int i=0;i<2;++i){
                    const auto pixels=read(output,i);
                    if(!pan){
                        assert(pixels==(t<.5f?a[i]:b[i]));
                        continue;
                    }
                    const auto reference=panorama(t<.5f?0:yaw,t*pan,i);
                    long long error=0;
                    for(int y=16;y<H-16;++y)for(int x=16;x<W-16;++x)
                        for(int k=0;k<3;++k)
                            error+=std::abs(pixels[y*W+x][k]-reference[y*W+x][k]);
                    assert(error<2LL*(W-32)*(H-32)*3);
                }
            }
        }
        // Only the foreground translates. With head rotation the world
        // behind it is stationary in ray space, not at identical UVs.
        const Image a[]={panorama(0,0,0),panorama(0,0,1)};
        Image b[]={panorama(yaw,0,0),panorama(yaw,0,1)};
        for(int i=0;i<2;++i){
            const auto patch=panorama(yaw,6,i);
            for(int y=80;y<240;++y)for(int x=144;x<368;++x)b[i][y*W+x]=patch[y*W+x];
        }
        capture(a[0],a[1]);capture(b[0],b[1]);
        for(float t:{.25f,.49f,.5f,.75f}){
            const auto* output=gpu.Render(t,&rotation);
            for(int i=0;i<2;++i){
                const auto actual=read(output,i);
                const auto& real=t<.5f?a[i]:b[i];
                const auto reference=panorama(t<.5f?0:yaw,t*6,i);
                int error=0;
                for(int y=68;y<76;++y)for(int x=168;x<344;++x)
                    dragged+=actual[y*W+x]!=real[y*W+x];
                for(int y=120;y<200;++y)for(int x=184;x<328;++x)
                    for(int k=0;k<3;++k)
                        error+=std::abs(actual[y*W+x][k]-reference[y*W+x][k]);
                assert(error<2*144*80*3);
            }
        }
    }
    std::cout<<"Dragged background with head rotation="<<dragged<<std::endl;
    assert(!dragged && !noiseMoved && !mixed && !opposed && !disjoint);
    std::cout<<"Head rotation and independent scene pan PASS"<<std::endl;
    for(int i=0;i<2;++i){
        const float l=i?-.92f:-1.08f;
        const XrFovf f{std::atan(l),std::atan(l+2.f),std::atan(.625f),std::atan(-.625f)};
        assert(MotionRotation(before,before,f,rotation[i]));
    }
    for(double turn:{-.024,.024,.009,.011,.012,-.013,.013,.015,.019,.029,.035,.041}){
        const Image a[]={gameTurn(0,0),gameTurn(0,1)};
        const Image b[]={gameTurn(turn,0),gameTurn(turn,1)};
        capture(a[0],a[1]);capture(b[0],b[1]);
        long long error=0,held=0;
        for(float t:{.25f,.49f,.5f,.75f}){
            const auto* output=gpu.Render(t,&rotation);
            for(int eye=0;eye<2;++eye){
                const auto pixels=read(output,eye),truth=gameTurn(turn*t,eye);
                const auto& real=t<.5f?a[eye]:b[eye];
                for(int y=16;y<H-16;++y)for(int x=16;x<W-16;++x)
                    for(int k=0;k<3;++k){
                        error+=std::abs(pixels[y*W+x][k]-truth[y*W+x][k]);
                        held+=std::abs(real[y*W+x][k]-truth[y*W+x][k]);
                    }
            }
        }
        std::cout<<"Game camera yaw "<<turn<<" error="<<error<<" held="<<held<<std::endl;
        assert(held>0 && error*5<held);
    }
    // A small subject moves across a fixed camera. Sample several
    // offsets relative to the sparse grid, including the switching point.
    auto subject=[](int offset){
        auto frame=scene(0);
        const auto moving=scene(offset);
        for(int y=125;y<185;++y)for(int x=188+offset;x<224+offset;++x)
            frame[y*W+x]=moving[y*W+x];
        return frame;
    };
    int missed=0;
    for(int x=0;x<32;x+=4){
        const auto a=subject(x),b=subject(x+8),truth=subject(x+4);
        capture(a,a);capture(b,b);
        const auto* output=gpu.Render(.5f,&rotation);
        for(int eye=0;eye<2;++eye){
            const auto pixels=read(output,eye);
            int error=0;
            for(int y=128;y<182;++y)for(int u=200+x;u<220+x;++u){
                for(int k=0;k<3;++k)error+=std::abs(pixels[y*W+u][k]-truth[y*W+u][k]);
                assert(pixels[y*W+u+80]==a[y*W+u+80]);
            }
            if(error>3*54*20*2)++missed;
        }
    }
    std::cout<<"Missed small subject samples="<<missed<<std::endl;
    assert(!missed);
    // Moving forward expands both edges away from the centre. A single
    // translation cannot produce a correct intermediate image here.
    const auto start=approach(0),forward=approach(1),reverse=approach(-1);
    for(int direction:{-1,1}){
        const auto& end=direction>0?forward:reverse;
        capture(start,start);capture(end,end);
        for(float t:{.25f,.49f,.5f,.51f,.75f}){
            const auto* output=gpu.Render(t);
            const auto expected=approach(t*direction);
            for(int eye=0;eye<2;++eye){
                const auto actual=read(output,eye);
                long long error=0;
                for(int y=16;y<H-16;++y)for(int x=16;x<W-16;++x)
                    for(int k=0;k<3;++k)
                        error+=std::abs(actual[y*W+x][k]-expected[y*W+x][k]);
                assert(error<2LL*(W-32)*(H-32)*3);
            }
        }
    }
    // Moving forward past scenery at two distances. A narrow far strip
    // moves more slowly than the foreground, in the same direction.
    // The near plane should still progress through the midpoint.
    for(int direction:{-1,1}){
        const auto far=approach(.55*direction),half=approach(.5*direction);
        auto end=approach(direction);
        for(int y=40;y<112;++y)for(int x=32;x<144;++x)end[y*W+x]=far[y*W+x];
        capture(start,start);capture(end,end);
        const auto* output=gpu.Render(.5f,&rotation);
        for(int eye=0;eye<2;++eye){
            const auto actual=read(output,eye);
            long long error=0,held=0;
            for(int y=16;y<H-16;++y)for(int x=W/2;x<W-16;++x)
                for(int c=0;c<3;++c){
                    error+=std::abs(actual[y*W+x][c]-half[y*W+x][c]);
                    held+=std::abs(end[y*W+x][c]-half[y*W+x][c]);
                }
            std::cout<<"Multi-depth zoom error="<<error<<" held="<<held<<std::endl;
            assert(held>0 && error*5<held);
        }
        // Fixed head, moving camera. The source texture changes at t=.5.
        // A single zoom makes the distant strip jump back at this point,
        // even if the near plane passes the average error check above.
        const auto* beforeSwitch=gpu.Render(.4999f,&rotation);
        const Image early[]={read(beforeSwitch,0),read(beforeSwitch,1)};
        const auto* afterSwitch=gpu.Render(.5001f,&rotation);
        for(int eye=0;eye<2;++eye){
            const auto late=read(afterSwitch,eye);
            long long jump=0,travel=0;
            for(int y=60;y<92;++y)for(int x=50;x<108;++x)
                for(int c=0;c<3;++c){
                    jump+=std::abs(early[eye][y*W+x][c]-late[y*W+x][c]);
                    travel+=std::abs(start[y*W+x][c]-end[y*W+x][c]);
                }
            std::cout<<"Far strip jump="<<jump<<" travel="<<travel<<std::endl;
            assert(travel>0 && jump*5<travel);
        }
        // Simulate a patch that only the left eye sees. Its local residual
        // must not tug the right eye away from the uniform near plane.
        capture(start,start);capture(end,direction>0?forward:reverse);
        const auto unaffected=read(gpu.Render(.5f,&rotation),1);
        long long drift=0;
        for(int y=60;y<92;++y)for(int x=50;x<108;++x)
            for(int c=0;c<3;++c)
                drift+=std::abs(unaffected[y*W+x][c]-half[y*W+x][c]);
        std::cout<<"Stereo occlusion drift="<<drift<<std::endl;
        assert(drift<2LL*32*58*3);
    }
    capture(start,start);capture(forward,reverse);
    auto* conflict=gpu.Render(.49f);
    assert(read(conflict,0)==start && read(conflict,1)==start);
    conflict=gpu.Render(.5f);
    assert(read(conflict,0)==forward && read(conflict,1)==reverse);
    std::cout<<"Forward motion and conflicting stereo zoom PASS"<<std::endl;
    gpu.Clear();

    // Exercise both branches of the sRGB transfer function and unchanged alpha.
    assert(gpu.Init(GL_SRGB8_ALPHA8,W,H));
    Image ramp(W*H);
    for(int i=0;i<W*H;++i)
        ramp[i]={static_cast<unsigned char>(i%256),static_cast<unsigned char>(i/W%256),0,193};
    capture(ramp,ramp,GL_SRGB8_ALPHA8);
    capture(ramp,ramp,GL_SRGB8_ALPHA8);
    auto srgb=read(gpu.Render(.5f),0);
    for(int i=0;i<W*H;++i)for(int channel=0;channel<4;++channel)
        assert(std::abs(srgb[i][channel]-ramp[i][channel])<=(channel==3?0:1));
    gpu.Clear();
    gl->glDeleteFramebuffers(1,&fbo);
    gl->glDeleteTextures(2,input);
    assert(gl->glGetError()==GL_NO_ERROR);
    std::cout<<"Motion interpolation GPU PASS: opposite motion, static areas, cuts, alpha changes and sRGB\n";
}
