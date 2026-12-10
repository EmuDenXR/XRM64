// XRMG64 Quest: native same-tick stereo, with retained screen-only fallback.
#include <jni.h>
#include <android_native_app_glue.h>
#include <android/log.h>
#include <android/asset_manager.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#define XR_USE_PLATFORM_ANDROID
#define XR_USE_GRAPHICS_API_OPENGL_ES
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#define M64P_CORE_PROTOTYPES
#define M64P_CONFIG_PROTOTYPES
#include "m64p_frontend.h"
#include "m64p_config.h"
#include "m64p_plugin.h"
#include <dlfcn.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <vector>
#include <string>
#include <stdexcept>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include "NativeCameraProjection.hpp"
#include "RMGXRDirectEyeAPI.h"

#define LOG(...) __android_log_print(ANDROID_LOG_INFO,"XRMG64Quest",__VA_ARGS__)
static void check(XrResult r,const char* op){if(XR_FAILED(r)){LOG("FAIL %s: %d",op,r);throw std::runtime_error(op);}}
#define XR(call) check(call,#call)
static void mc(m64p_error e,const char* op){if(e!=M64ERR_SUCCESS){LOG("CORE FAIL %s: %d",op,e);throw std::runtime_error(op);}}
static android_app* app;
static bool resumed=false,running=false,focused=false,quitting=false,executing=false;
static XrInstance instance=XR_NULL_HANDLE;
static XrSession session=XR_NULL_HANDLE;
static XrSpace space=XR_NULL_HANDLE;
static XrSwapchain swapchain=XR_NULL_HANDLE;
static XrActionSet actionSet=XR_NULL_HANDLE;
static XrAction stick,buttonA,buttonB,buttonStart,trigger,grip,cstick,buttonCapture;
static std::vector<XrSwapchainImageOpenGLESKHR> images;
static EGLDisplay display=EGL_NO_DISPLAY;
static EGLContext context=EGL_NO_CONTEXT;
static EGLSurface surface=EGL_NO_SURFACE;
static GLuint gameFbo=0,gameColor=0,gameDepth=0,xrFbo=0;
static int gameWidth=640,gameHeight=480;
static void(*setButtons)(unsigned)=nullptr;
static std::vector<void*> plugins;
static unsigned long frames=0;
#include "QuestCapture.inl"
static void command(android_app*,int32_t cmd){
 if(cmd==APP_CMD_RESUME)resumed=true;
 if(cmd==APP_CMD_PAUSE){resumed=false;focused=false;if(setButtons)setButtons(0);}
 if(cmd==APP_CMD_DESTROY)quitting=true;
}
static void pump(){
 int events;android_poll_source* source;
 while(ALooper_pollOnce(0,nullptr,&events,reinterpret_cast<void**>(&source))>=0){if(source)source->process(app,source);}
 if(app->destroyRequested)quitting=true;
 if(instance){
  XrEventDataBuffer event{XR_TYPE_EVENT_DATA_BUFFER};
  while(xrPollEvent(instance,&event)==XR_SUCCESS){
   if(event.type==XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED){
    auto* s=reinterpret_cast<XrEventDataSessionStateChanged*>(&event);
    LOG("XR session state %d",s->state);focused=s->state==XR_SESSION_STATE_FOCUSED;
    if(s->state==XR_SESSION_STATE_READY&&!running){XrSessionBeginInfo b{XR_TYPE_SESSION_BEGIN_INFO};b.primaryViewConfigurationType=XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;XR(xrBeginSession(session,&b));running=true;}
    if(s->state==XR_SESSION_STATE_STOPPING&&running){XR(xrEndSession(session));running=false;}
    if(s->state==XR_SESSION_STATE_EXITING||s->state==XR_SESSION_STATE_LOSS_PENDING)quitting=true;
    if(!focused&&setButtons)setButtons(0);
   }
   if(event.type==XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING)quitting=true;
   event={XR_TYPE_EVENT_DATA_BUFFER};
  }
 }
 if(quitting&&executing)CoreDoCommand(M64CMD_STOP,0,nullptr);
}
static XrPath path(const char* s){XrPath p;XR(xrStringToPath(instance,s,&p));return p;}
static XrAction action(const char* name,XrActionType type){XrActionCreateInfo c{XR_TYPE_ACTION_CREATE_INFO};c.actionType=type;strncpy(c.actionName,name,sizeof(c.actionName)-1);strncpy(c.localizedActionName,name,sizeof(c.localizedActionName)-1);XrAction a;XR(xrCreateAction(actionSet,&c,&a));return a;}
static void inputInit(){
 XrActionSetCreateInfo c{XR_TYPE_ACTION_SET_CREATE_INFO};strcpy(c.actionSetName,"n64");strcpy(c.localizedActionSetName,"Nintendo 64 controls");XR(xrCreateActionSet(instance,&c,&actionSet));
 stick=action("move",XR_ACTION_TYPE_VECTOR2F_INPUT);cstick=action("camera",XR_ACTION_TYPE_VECTOR2F_INPUT);
 buttonA=action("a",XR_ACTION_TYPE_BOOLEAN_INPUT);buttonB=action("b",XR_ACTION_TYPE_BOOLEAN_INPUT);buttonStart=action("start",XR_ACTION_TYPE_BOOLEAN_INPUT);
 trigger=action("z",XR_ACTION_TYPE_FLOAT_INPUT);grip=action("r",XR_ACTION_TYPE_FLOAT_INPUT);
 buttonCapture=action("capture",XR_ACTION_TYPE_BOOLEAN_INPUT);
 XrActionSuggestedBinding binds[]={
  {stick,path("/user/hand/left/input/thumbstick")},{cstick,path("/user/hand/right/input/thumbstick")},
  {buttonA,path("/user/hand/right/input/a/click")},{buttonB,path("/user/hand/right/input/b/click")},
  {buttonStart,path("/user/hand/left/input/menu/click")},{trigger,path("/user/hand/left/input/trigger/value")},{grip,path("/user/hand/right/input/squeeze/value")},{buttonCapture,path("/user/hand/left/input/y/click")}};
 XrInteractionProfileSuggestedBinding s{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};s.interactionProfile=path("/interaction_profiles/oculus/touch_controller");s.countSuggestedBindings=sizeof(binds)/sizeof(binds[0]);s.suggestedBindings=binds;XR(xrSuggestInteractionProfileBindings(instance,&s));
 XrSessionActionSetsAttachInfo a{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO};a.countActionSets=1;a.actionSets=&actionSet;XR(xrAttachSessionActionSets(session,&a));
}
static bool boolean(XrAction a){XrActionStateGetInfo g{XR_TYPE_ACTION_STATE_GET_INFO};g.action=a;XrActionStateBoolean s{XR_TYPE_ACTION_STATE_BOOLEAN};XR(xrGetActionStateBoolean(session,&g,&s));return s.isActive&&s.currentState;}
static float scalar(XrAction a){XrActionStateGetInfo g{XR_TYPE_ACTION_STATE_GET_INFO};g.action=a;XrActionStateFloat s{XR_TYPE_ACTION_STATE_FLOAT};XR(xrGetActionStateFloat(session,&g,&s));return s.isActive?s.currentState:0;}
static XrVector2f vector(XrAction a){XrActionStateGetInfo g{XR_TYPE_ACTION_STATE_GET_INFO};g.action=a;XrActionStateVector2f s{XR_TYPE_ACTION_STATE_VECTOR2F};XR(xrGetActionStateVector2f(session,&g,&s));return s.isActive?s.currentState:XrVector2f{};}
static void input(){
 if(!setButtons)return;
 if(!focused||!resumed){setButtons(0);return;}
 XrActiveActionSet active{actionSet,XR_NULL_PATH};XrActionsSyncInfo s{XR_TYPE_ACTIONS_SYNC_INFO};s.countActiveActionSets=1;s.activeActionSets=&active;XR(xrSyncActions(session,&s));
 static bool previousCapture=false;bool pressed=boolean(buttonCapture);if(pressed&&!previousCapture)requestCapture();previousCapture=pressed;
 BUTTONS b{};auto v=vector(stick),c=vector(cstick);
 b.X_AXIS=std::clamp(int(v.x*80),-80,80);b.Y_AXIS=std::clamp(int(v.y*80),-80,80);
 b.A_BUTTON=boolean(buttonA);b.B_BUTTON=boolean(buttonB);b.START_BUTTON=boolean(buttonStart);b.Z_TRIG=scalar(trigger)>.5f;b.R_TRIG=scalar(grip)>.5f;
 b.L_CBUTTON=c.x<-.5f;b.R_CBUTTON=c.x>.5f;b.D_CBUTTON=c.y<-.5f;b.U_CBUTTON=c.y>.5f;setButtons(b.Value);
}
#include "QuestStereo.inl"
static void graphics(){
 display=eglGetDisplay(EGL_DEFAULT_DISPLAY);if(!eglInitialize(display,nullptr,nullptr))throw std::runtime_error("eglInitialize");
 EGLint attrs[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_DEPTH_SIZE,24,EGL_NONE};
 EGLConfig config;EGLint count;eglChooseConfig(display,attrs,&config,1,&count);if(count!=1)throw std::runtime_error("EGL config");
 EGLint ctx[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};context=eglCreateContext(display,config,EGL_NO_CONTEXT,ctx);
 EGLint pb[]={EGL_WIDTH,16,EGL_HEIGHT,16,EGL_NONE};surface=eglCreatePbufferSurface(display,config,pb);
 if(context==EGL_NO_CONTEXT||surface==EGL_NO_SURFACE||!eglMakeCurrent(display,surface,surface,context))throw std::runtime_error("EGL context");
 LOG("GLES %s",glGetString(GL_VERSION));
 PFN_xrInitializeLoaderKHR init=nullptr;XR(xrGetInstanceProcAddr(XR_NULL_HANDLE,"xrInitializeLoaderKHR",reinterpret_cast<PFN_xrVoidFunction*>(&init)));
 XrLoaderInitInfoAndroidKHR li{XR_TYPE_LOADER_INIT_INFO_ANDROID_KHR};li.applicationVM=app->activity->vm;li.applicationContext=app->activity->clazz;XR(init(reinterpret_cast<XrLoaderInitInfoBaseHeaderKHR*>(&li)));
 XrInstanceCreateInfoAndroidKHR ai{XR_TYPE_INSTANCE_CREATE_INFO_ANDROID_KHR};ai.applicationVM=app->activity->vm;ai.applicationActivity=app->activity->clazz;
 const char* extensions[]={XR_KHR_ANDROID_CREATE_INSTANCE_EXTENSION_NAME,XR_KHR_OPENGL_ES_ENABLE_EXTENSION_NAME};
 XrInstanceCreateInfo ci{XR_TYPE_INSTANCE_CREATE_INFO};ci.next=&ai;strcpy(ci.applicationInfo.applicationName,"XRMG64 Quest Alpha");ci.applicationInfo.applicationVersion=1;ci.applicationInfo.apiVersion=XR_MAKE_VERSION(1,0,0);ci.enabledExtensionCount=2;ci.enabledExtensionNames=extensions;XR(xrCreateInstance(&ci,&instance));
 XrSystemGetInfo si{XR_TYPE_SYSTEM_GET_INFO};si.formFactor=XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;XrSystemId sys;XR(xrGetSystem(instance,&si,&sys));
 PFN_xrGetOpenGLESGraphicsRequirementsKHR requirements;XR(xrGetInstanceProcAddr(instance,"xrGetOpenGLESGraphicsRequirementsKHR",reinterpret_cast<PFN_xrVoidFunction*>(&requirements)));XrGraphicsRequirementsOpenGLESKHR req{XR_TYPE_GRAPHICS_REQUIREMENTS_OPENGL_ES_KHR};XR(requirements(instance,sys,&req));
 XrGraphicsBindingOpenGLESAndroidKHR binding{XR_TYPE_GRAPHICS_BINDING_OPENGL_ES_ANDROID_KHR};binding.display=display;binding.config=config;binding.context=context;
 XrSessionCreateInfo sc{XR_TYPE_SESSION_CREATE_INFO};sc.next=&binding;sc.systemId=sys;XR(xrCreateSession(instance,&sc,&session));
 XrReferenceSpaceCreateInfo rc{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};rc.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_LOCAL;rc.poseInReferenceSpace.orientation.w=1;XR(xrCreateReferenceSpace(session,&rc,&space));
 uint32_t formatsCount=0;XR(xrEnumerateSwapchainFormats(session,0,&formatsCount,nullptr));std::vector<int64_t> formats(formatsCount);XR(xrEnumerateSwapchainFormats(session,formatsCount,&formatsCount,formats.data()));
 int64_t format=GL_RGBA8;if(std::find(formats.begin(),formats.end(),format)==formats.end())throw std::runtime_error("RGBA8 swapchain unsupported");
 XrSwapchainCreateInfo sw{XR_TYPE_SWAPCHAIN_CREATE_INFO};sw.usageFlags=XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT|XR_SWAPCHAIN_USAGE_SAMPLED_BIT;sw.format=format;sw.sampleCount=1;sw.width=640;sw.height=480;sw.faceCount=1;sw.arraySize=1;sw.mipCount=1;XR(xrCreateSwapchain(session,&sw,&swapchain));
 uint32_t n;XR(xrEnumerateSwapchainImages(swapchain,0,&n,nullptr));images.resize(n,{XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_ES_KHR});XR(xrEnumerateSwapchainImages(swapchain,n,&n,reinterpret_cast<XrSwapchainImageBaseHeader*>(images.data())));
 glGenFramebuffers(1,&xrFbo);if(nativeStereo)stereoCreate(sys,format);inputInit();LOG("OPENXR_READY %s",nativeStereo?"native-stereo 6DoF":"screen-only 640x480");
}
static void present(){
 if(nativeStereo){stereoPresent();return;}
 pump();while(!running&&!quitting){usleep(10000);pump();}if(quitting)return;
 input();XrFrameWaitInfo w{XR_TYPE_FRAME_WAIT_INFO};XrFrameState state{XR_TYPE_FRAME_STATE};XR(xrWaitFrame(session,&w,&state));XrFrameBeginInfo b{XR_TYPE_FRAME_BEGIN_INFO};XR(xrBeginFrame(session,&b));
 XrCompositionLayerQuad quad{XR_TYPE_COMPOSITION_LAYER_QUAD};const XrCompositionLayerBaseHeader* layer=nullptr;
 if(state.shouldRender){
  uint32_t index;XrSwapchainImageAcquireInfo a{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};XR(xrAcquireSwapchainImage(swapchain,&a,&index));XrSwapchainImageWaitInfo wait{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};wait.timeout=XR_INFINITE_DURATION;XR(xrWaitSwapchainImage(swapchain,&wait));
  GLint readFbo,drawFbo;GLboolean scissor=glIsEnabled(GL_SCISSOR_TEST);glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&readFbo);glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&drawFbo);
  glDisable(GL_SCISSOR_TEST);glBindFramebuffer(GL_READ_FRAMEBUFFER,gameFbo);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,xrFbo);glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,images[index].image,0);
  if(glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)throw std::runtime_error("XR framebuffer incomplete");
  glBlitFramebuffer(0,0,gameWidth,gameHeight,0,0,640,480,GL_COLOR_BUFFER_BIT,GL_LINEAR);
  glBindFramebuffer(GL_READ_FRAMEBUFFER,readFbo);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,drawFbo);if(scissor)glEnable(GL_SCISSOR_TEST);glFlush();
  XrSwapchainImageReleaseInfo r{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};XR(xrReleaseSwapchainImage(swapchain,&r));
  quad.space=space;quad.eyeVisibility=XR_EYE_VISIBILITY_BOTH;quad.subImage.swapchain=swapchain;quad.subImage.imageRect.extent={640,480};quad.pose.orientation.w=1;quad.pose.position={0,0,-2};quad.size={2.0f,1.5f};layer=reinterpret_cast<const XrCompositionLayerBaseHeader*>(&quad);
 }
 XrFrameEndInfo e{XR_TYPE_FRAME_END_INFO};e.displayTime=state.predictedDisplayTime;e.environmentBlendMode=XR_ENVIRONMENT_BLEND_MODE_OPAQUE;e.layerCount=layer?1:0;e.layers=layer?&layer:nullptr;XR(xrEndFrame(session,&e));
 if(++frames%120==0)LOG("PRESENT frames=%lu emulating=%d",frames,executing);
}
static m64p_error ok(){return M64ERR_SUCCESS;}
static m64p_error initMode(m64p_render_mode m){return m==M64P_RENDER_OPENGL?M64ERR_SUCCESS:M64ERR_UNSUPPORTED;}
static m64p_error modes(m64p_2d_size*s,int*n){if(*n>0)s[0]={640,480};*n=1;return M64ERR_SUCCESS;}
static m64p_error rates(m64p_2d_size,int*r,int*n){if(*n>0)r[0]=60;*n=1;return M64ERR_SUCCESS;}
static m64p_error mode(int width,int height,int,int,int){
 if(width<1||height<1||width>4096||height>4096)return M64ERR_INPUT_INVALID;
 gameWidth=width;gameHeight=height;
 if(!gameFbo)glGenFramebuffers(1,&gameFbo);if(!gameColor)glGenTextures(1,&gameColor);if(!gameDepth)glGenRenderbuffers(1,&gameDepth);
 glBindTexture(GL_TEXTURE_2D,gameColor);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glBindRenderbuffer(GL_RENDERBUFFER,gameDepth);glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH24_STENCIL8,width,height);glBindFramebuffer(GL_FRAMEBUFFER,gameFbo);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,gameColor,0);glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,gameDepth);
 return glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE?M64ERR_SUCCESS:M64ERR_SYSTEM_FAIL;
}
static m64p_error modeRate(int w,int h,int,int bits,int m,int flags){return mode(w,h,bits,m,flags);}
static m64p_function proc(const char*s){auto p=eglGetProcAddress(s);if(!p)p=reinterpret_cast<__eglMustCastToProperFunctionPointerType>(dlsym(RTLD_DEFAULT,s));return reinterpret_cast<m64p_function>(p);}
static m64p_error attr(m64p_GLattr,int){return M64ERR_SUCCESS;}
static m64p_error getAttr(m64p_GLattr a,int*v){*v=0;switch(a){case M64P_GL_CONTEXT_PROFILE_MASK:*v=M64P_GL_CONTEXT_PROFILE_ES;break;case M64P_GL_CONTEXT_MAJOR_VERSION:*v=3;break;case M64P_GL_BUFFER_SIZE:*v=32;break;case M64P_GL_DEPTH_SIZE:*v=24;break;case M64P_GL_DOUBLEBUFFER:*v=1;break;default:break;}return M64ERR_SUCCESS;}
static m64p_error swap(){try{present();return M64ERR_SUCCESS;}catch(const std::exception&e){LOG("PRESENT_ERROR %s",e.what());quitting=true;CoreDoCommand(M64CMD_STOP,0,nullptr);return M64ERR_SYSTEM_FAIL;}}
static m64p_error caption(const char*){return M64ERR_SUCCESS;}
static m64p_error resize(int w,int h){return mode(w,h,32,0,0);}
static uint32_t defaultFbo(){return gameFbo;}
static m64p_error vkSurface(void**,void*){return M64ERR_UNSUPPORTED;}
static m64p_error vkExtensions(const char**[],uint32_t*){return M64ERR_UNSUPPORTED;}
static void debug(void*,int level,const char* message){__android_log_print(level<=1?ANDROID_LOG_ERROR:ANDROID_LOG_INFO,"XRMG64Core","%s",message);}
static void asset(const char* name,const std::string&dest){AAsset*a=AAssetManager_open(app->activity->assetManager,name,AASSET_MODE_BUFFER);if(!a)throw std::runtime_error(name);std::ofstream f(dest,std::ios::binary);f.write(static_cast<const char*>(AAsset_getBuffer(a)),AAsset_getLength(a));AAsset_close(a);}
static void configInt(const char* section,const char* name,int value){m64p_handle h;mc(ConfigOpenSection(section,&h),section);mc(ConfigSetParameter(h,name,M64TYPE_INT,&value),name);}
static void configBool(const char* section,const char* name,bool value){m64p_handle h;int v=value;mc(ConfigOpenSection(section,&h),section);mc(ConfigSetParameter(h,name,M64TYPE_BOOL,&v),name);}
static void emulate(){
 const std::string dir=app->activity->internalDataPath;
 for(const char* key:{"RMG_XR_NATIVE_SBS_PROBE","RMG_XR_DIRECT_EYES","RMG_XR_NATIVE_CAMERA","RMG_XR_NATIVE_HUD","RMG_XR_SHARED_2D","RMG_XR_GENERIC_PROJECTION","RMG_XR_NATIVE_BILLBOARDS","RMG_XR_NATIVE_UNCLIPPED","RMG_XR_NATIVE_WORLD_ONLY"})setenv(key,nativeStereo?"1":"0",1);
 setenv("RMG_XR_LEGACY_2D","0",1);setenv("RMG_XR_NATIVE_STEREO_STRENGTH","0.0",1);setenv("RMG_XR_NATIVE_VISIBLE_FRACTION","0.50",1);setenv("RMG_XR_UNITS_PER_METER","100",1);
 setenv("RMG_XR_EXPERIMENTAL_PROJECTIVE_SKY",nativeStereo?"1":"0",1);
 asset("mupen64plus.ini",dir+"/mupen64plus.ini");asset("GLideN64.custom.ini",dir+"/GLideN64.custom.ini");
 std::ifstream rom(dir+"/roms/sm64.z64",std::ios::binary|std::ios::ate);
 if(!rom){LOG("ROM_MISSING expected %s/roms/sm64.z64 (not bundled)",dir.c_str());return;}
 auto length=rom.tellg();if(length<4096||length>64*1024*1024)throw std::runtime_error("ROM size invalid");std::vector<char> data(static_cast<size_t>(length));rom.seekg(0);rom.read(data.data(),data.size());
 mc(CoreStartup(0x020001,dir.c_str(),dir.c_str(),nullptr,debug,nullptr,nullptr),"CoreStartup");
 mc(ConfigOverrideUserPaths((dir+"/userdata/").c_str(),(dir+"/cache/").c_str()),"Private data/cache paths");
 m64p_video_extension_functions ve{17,ok,ok,modes,rates,mode,modeRate,proc,attr,getAttr,swap,caption,ok,resize,defaultFbo,initMode,vkSurface,vkExtensions};mc(CoreOverrideVidExt(&ve),"CoreOverrideVidExt");
 mc(CoreDoCommand(M64CMD_ROM_OPEN,data.size(),data.data()),"ROM_OPEN");
 configInt("Core","R4300Emulator",2);configBool("Core","EnableDebugger",false);
 const struct{const char* lib;m64p_plugin_type type;} list[]={{"libmupen64plus-video-GLideN64.so",M64PLUGIN_GFX},{"libxrmg64-audio.so",M64PLUGIN_AUDIO},{"libxrmg64-input.so",M64PLUGIN_INPUT},{"libmupen64plus-rsp-hle.so",M64PLUGIN_RSP}};
 void* core=dlopen("libmupen64plus-core.so",RTLD_NOW|RTLD_GLOBAL);if(!core)throw std::runtime_error(dlerror());
 for(auto p:list){void*h=dlopen(p.lib,RTLD_NOW|RTLD_LOCAL);if(!h)throw std::runtime_error(dlerror());auto startup=reinterpret_cast<m64p_error(*)(m64p_dynlib_handle,void*,ptr_DebugCallback)>(dlsym(h,"PluginStartup"));if(!startup)throw std::runtime_error("PluginStartup missing");mc(startup(core,nullptr,debug),p.lib);mc(CoreAttachPlugin(p.type,h),"AttachPlugin");plugins.push_back(h);if(p.type==M64PLUGIN_INPUT)setButtons=reinterpret_cast<void(*)(unsigned)>(dlsym(h,"QuestSetButtons"));}
 if(nativeStereo){
  setBridge=reinterpret_cast<RMGXRSetDirectEyeBridge>(dlsym(plugins[0],"RMGXR_NativeStereo_SetDirectEyeBridge"));getStats=reinterpret_cast<RMGXRGetDirectEyeStats>(dlsym(plugins[0],"RMGXR_NativeStereo_GetDirectEyeStats"));getMenu=reinterpret_cast<int(*)()>(dlsym(plugins[0],"RMGXR_NativeStereo_GetMenuPresentation"));
  if(!setBridge||!getStats||!getMenu||!setBridge(RMGXR_DIRECT_EYE_ABI,nullptr,stereoBegin))throw std::runtime_error("Native eye bridge ABI missing");LOG("DIRECT_BRIDGE same-tick eyes native-camera=1 ABI=%x",RMGXR_DIRECT_EYE_ABI);
  captureBegin=reinterpret_cast<void(*)(const char*)>(dlsym(plugins[0],"RMGXRQuestCaptureBegin"));captureEnd=reinterpret_cast<void(*)()>(dlsym(plugins[0],"RMGXRQuestCaptureEnd"));capturePolicy=reinterpret_cast<int(*)(int*)>(dlsym(plugins[0],"RMGXRQuestPolicy"));
 }
 configInt("Video-General","ScreenWidth",640);configInt("Video-General","ScreenHeight",480);configBool("Video-General","Fullscreen",false);
 configBool("Video-GLideN64","ThreadedVideo",false);configInt("Video-GLideN64","MultiSampling",0);configInt("Video-GLideN64","UseNativeResolutionFactor",1);configInt("Video-GLideN64","BufferSwapMode",0);
 // External eye targets do not carry the source framebuffer's N64 destination
 // coverage. Use GLideN64's conventional blend path on GLES, keeping shader
 // combiners/lighting and the PC policy unchanged. Recompile, retain cache files.
 configBool("Video-GLideN64","EnableLegacyBlending",nativeStereo);
 configBool("Video-GLideN64","EnableShadersStorage",false);
 LOG("GLES_BLEND native=%d conventional=%d raw-HUD-alpha=1",nativeStereo,nativeStereo);
 LOG("SM64_EXECUTE arm64 dynarec / GLES %s",nativeStereo?"native 6DoF stereo":"screen-only");executing=true;mc(CoreDoCommand(M64CMD_EXECUTE,0,nullptr),"EXECUTE");executing=false;setButtons=nullptr;
 if(setBridge)setBridge(RMGXR_DIRECT_EYE_ABI,nullptr,nullptr);setBridge=nullptr;getStats=nullptr;getMenu=nullptr;
 for(auto p:list)CoreDetachPlugin(p.type);for(void*h:plugins){auto shutdown=reinterpret_cast<m64p_error(*)()>(dlsym(h,"PluginShutdown"));if(shutdown)shutdown();dlclose(h);}plugins.clear();dlclose(core);CoreDoCommand(M64CMD_ROM_CLOSE,0,nullptr);CoreShutdown();LOG("SM64_STOPPED");
}
extern "C" void android_main(android_app* state){
 app_dummy();app=state;app->onAppCmd=command;
 JNIEnv* env=nullptr;app->activity->vm->AttachCurrentThread(&env,nullptr);
 auto clazz=env->GetObjectClass(app->activity->clazz);auto getIntent=env->GetMethodID(clazz,"getIntent","()Landroid/content/Intent;");auto intent=env->CallObjectMethod(app->activity->clazz,getIntent);auto intentClass=env->GetObjectClass(intent);auto getExtra=env->GetMethodID(intentClass,"getBooleanExtra","(Ljava/lang/String;Z)Z");auto key=env->NewStringUTF("screen_only");nativeStereo=!env->CallBooleanMethod(intent,getExtra,key,JNI_FALSE);env->DeleteLocalRef(key);env->DeleteLocalRef(intentClass);env->DeleteLocalRef(intent);env->DeleteLocalRef(clazz);
 try{
  while((!app->window||!resumed)&&!quitting){pump();usleep(10000);}if(!quitting){graphics();mc(mode(640,480,32,0,0),"Initial screen");glClearColor(.03f,.08f,.12f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);while(!running&&!quitting){pump();usleep(10000);}if(!quitting)emulate();while(!quitting)present();}
 }catch(const std::exception&e){LOG("FATAL: %s",e.what());}
 if(setButtons)setButtons(0);
 if(nativeStereo)stereoDestroy();
 if(swapchain)xrDestroySwapchain(swapchain);if(space)xrDestroySpace(space);if(session)xrDestroySession(session);if(actionSet)xrDestroyActionSet(actionSet);if(instance)xrDestroyInstance(instance);
 if(display!=EGL_NO_DISPLAY){eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);if(context!=EGL_NO_CONTEXT)eglDestroyContext(display,context);if(surface!=EGL_NO_SURFACE)eglDestroySurface(display,surface);eglTerminate(display);}
 ANativeActivity_finish(app->activity);app->activity->vm->DetachCurrentThread();
}
