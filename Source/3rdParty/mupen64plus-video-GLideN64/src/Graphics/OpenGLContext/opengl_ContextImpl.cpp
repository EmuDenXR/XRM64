#include <algorithm>
#include <cstdlib>
#include <cstdint>
#include <assert.h>
#include <Log.h>
#include <Config.h>
#include <Graphics/Parameters.h>
#include "opengl_ContextImpl.h"
#include "RMGXRNativeStereoProbe.h"
#include "../../DisplayWindow.h"

#include "opengl_BufferedDrawer.h"
#include "opengl_UnbufferedDrawer.h"
#include "opengl_ColorBufferReaderWithPixelBuffer.h"
#include "opengl_ColorBufferReaderWithBufferStorage.h"
#ifdef OS_ANDROID
#include "opengl_ColorBufferReaderWithEGLImage.h"
#endif
#include "opengl_ColorBufferReaderWithReadPixels.h"
#include "opengl_Utils.h"
#include "GLSL/glsl_CombinerProgramBuilderAccurate.h"
#include "GLSL/glsl_CombinerProgramBuilderFast.h"
#include "GLSL/glsl_SpecialShadersFactory.h"
#include "GLSL/glsl_ShaderStorage.h"

#ifndef GL_EXT_texture_filter_anisotropic
#define GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT 0x84FF
#endif

#ifdef OS_ANDROID
#include <Graphics/OpenGLContext/GraphicBuffer/GraphicBufferWrapper.h>
#endif

using namespace opengl;

#if defined(OS_WINDOWS)
namespace rmgxr::source_depth_mask {
#include "NativeD24Sampling.inl"
}
#endif

#if defined(_WIN32)
#define RMGXR_NATIVE_RASTER_EXPORT extern "C" __declspec(dllexport)
#else
#define RMGXR_NATIVE_RASTER_EXPORT extern "C" __attribute__((visibility("default")))
#endif

RMGXR_NATIVE_RASTER_EXPORT int RMGXR_NativeStereo_GetRasterEyeFrame(
    std::uint32_t eye,
    std::uint32_t* framebuffer,
    std::uint32_t* colorTexture,
    std::uint32_t* depthTexture,
    std::uint32_t* width,
    std::uint32_t* height,
    std::uint64_t* frameSerial)
{
    rmgxr::native_stereo_probe::EyeFrame frame{};
    if (!rmgxr::native_stereo_probe::GetEyeFrame(eye, &frame))
        return 0;

    if (framebuffer != nullptr) *framebuffer = frame.framebuffer;
    if (colorTexture != nullptr) *colorTexture = frame.colorTexture;
    if (depthTexture != nullptr) *depthTexture = frame.depthTexture;
    if (width != nullptr) *width = frame.width;
    if (height != nullptr) *height = frame.height;
    if (frameSerial != nullptr) *frameSerial = frame.frameSerial;
    return 1;
}

bool RMGXR_NativeStereo_KeepSourceOnResize()
{
    using namespace rmgxr::native_stereo_probe;
    return gBeginDirectEye && gExternalTargets && gNativeCamera && DirectEnabled();
}

RMGXR_NATIVE_RASTER_EXPORT void RMGXR_NativeStereo_PublishRasterFrame(const FrameBuffer* presented)
{
    rmgxr::native_stereo_probe::PublishFrame(false,presented);
}

RMGXR_NATIVE_RASTER_EXPORT void RMGXR_NativeStereo_MarkRasterFrameConsumed(
    std::uint64_t frameSerial)
{
    rmgxr::native_stereo_probe::MarkFrameConsumed(frameSerial);
}

RMGXR_NATIVE_RASTER_EXPORT int RMGXR_NativeStereo_SetDirectEyeBridge(
    std::uint32_t version, void* user, RMGXRBeginDirectEye begin)
{
    using namespace rmgxr::native_stereo_probe;
    if (version != RMGXR_DIRECT_EYE_ABI) return 0;
    DestroyTargets();
    gDirectUser = user;
    gBeginDirectEye = begin;
    const char*native=std::getenv("RMG_XR_NATIVE_CAMERA"),*autoCost=std::getenv("RMG_XR_AUTO_FRAME_COST");
    rmgxr::perf::ConfigureAuto(begin&&native&&native[0]=='1'&&(!autoCost||autoCost[0]!='0')?
        +[](const std::string&line){LOG(LOG_MINIMAL,"%s",line.c_str());}:nullptr);
    return 1;
}
// Optional additive bridge; old hosts keep the baseline behavior/ABI.
RMGXR_NATIVE_RASTER_EXPORT void RMGXR_NativeStereo_SetSourceCompletionBridge(void*user,int(*complete)(void*)){
 using namespace rmgxr::native_stereo_probe;
 gSourceCompletionUser=user;gCompleteSourceFrame=complete;gSourceCompletion.Reset();gDeferSourcePresent=false;
}
RMGXR_NATIVE_RASTER_EXPORT int RMGXR_NativeStereo_ShouldDeferPresent(){return rmgxr::native_stereo_probe::gDeferSourcePresent?1:0;}
RMGXR_NATIVE_RASTER_EXPORT void RMGXR_NativeStereo_AbortSourceCompletion(){using namespace rmgxr::native_stereo_probe;gSourceCompletion.Reset();gDeferSourcePresent=false;}
RMGXR_NATIVE_RASTER_EXPORT int RMGXR_NativeStereo_GetDirectEyeStats(
    std::uint64_t* serial, std::uint64_t* pairs, std::uint64_t* hudDraws)
{
    using namespace rmgxr::native_stereo_probe;
    if (!serial || !pairs || !hudDraws) return 0;
    *serial = gDirectSerial; *pairs = gDirectPairs; *hudDraws=gDirectHudDraws;
    return 1;
}
// Called synchronously by the direct-eye owner before the frame's
// ApplySceneCameraPolicy. Query the guest, never the last rendered frame.
RMGXR_NATIVE_RASTER_EXPORT int RMGXR_NativeStereo_IsPaperBattle()
{
    using namespace rmgxr::native_stereo_probe;
    return SharedRomKey()==rmgxr::paper_dialogue::UsRom &&
        rmgxr::paper_dialogue::BattleScene({RDRAM,RDRAMSize+1U});
}
// Optional, synchronous and copied by value. Older hosts retain their
// normal room-space backdrop. Null disables the override (including battle).
RMGXR_NATIVE_RASTER_EXPORT void RMGXR_NativeStereo_SetPaperSkyAdjustment(const float* adjustment)
{
    using namespace rmgxr::native_stereo_probe;
    gPaperSkyAdjustment={};
    if(adjustment&&std::all_of(adjustment,adjustment+16,[](float v){return std::isfinite(v);}))
        std::copy_n(adjustment,16,gPaperSkyAdjustment.begin());
}
RMGXR_NATIVE_RASTER_EXPORT int RMGXR_NativeStereo_GetPaperSpeechAnchor(
    std::uint64_t serial,float* viewPosition,float* tailPosition)
{
    using namespace rmgxr::native_stereo_probe;
    if(!viewPosition||!tailPosition||SharedRomKey()!=rmgxr::paper_dialogue::UsRom)return 0;
    rmgxr::camera::Matrix lockedView{};
    if(!gSceneCameraLock.DialogueView(lockedView)){gPaperSpeaker={};return 0;}
    rmgxr::paper_dialogue::Position point{};
    rmgxr::paper_dialogue::Tail tail{};
    // Read the authoritative speaker even on a page with no drawable bubble.
    const rmgxr::paper_dialogue::Memory ram{RDRAM,RDRAMSize+1U};
    if(!gPaperSpeaker.Read(ram,point))return 0;
    const float sourceSpeakerX=ram.Half(gPaperSpeaker.printer+0x50a)/160.f-1.f;
    if(!gPaperDialogue.Anchor(serial,gDirectHudDraws,tail,sourceSpeakerX))return 0;
    for(unsigned r=0;r<3;++r)
        viewPosition[r]=lockedView[r]*point[0]+lockedView[4+r]*point[1]+
                        lockedView[8+r]*point[2]+lockedView[12+r];
    std::copy(tail.begin(),tail.end(),tailPosition);
    return 1;
}
RMGXR_NATIVE_RASTER_EXPORT void RMGXR_NativeStereo_ResetLockedInput(){rmgxr::native_stereo_probe::gSceneCameraLock.ResetInput();}
RMGXR_NATIVE_RASTER_EXPORT int RMGXR_NativeStereo_GetLockedInputFrame(float*c,float*r){return rmgxr::native_stereo_probe::gSceneCameraLock.InputFrame(c,r)?1:0;}
RMGXR_NATIVE_RASTER_EXPORT int RMGXR_NativeStereo_GetLockedInputYaw(float*out){if(!out)return 0;return rmgxr::native_stereo_probe::gSceneCameraLock.InputYaw(*out)?1:0;}
RMGXR_NATIVE_RASTER_EXPORT int RMGXR_NativeStereo_SetWindowPresentation(unsigned mode,float depth){return ::rmgxr::stereo_window::Set(mode,depth)?1:0;}
RMGXR_NATIVE_RASTER_EXPORT int RMGXR_NativeStereo_GetDesktopGameRect(int* rect)
{
    if (!rect)
        return 0;
    const auto& window = dwnd();
    const auto width = window.getWidth(), height = window.getHeight();
    const auto screenWidth = window.getScreenWidth(), screenHeight = window.getScreenHeight();
    if (!width || !height || width > screenWidth || height > screenHeight)
        return 0;
    rect[0] = static_cast<int>((screenWidth - width) / 2);
    rect[1] = static_cast<int>((screenHeight - height) / 2 + window.getHeightOffset());
    rect[2] = static_cast<int>(width);
    rect[3] = static_cast<int>(height);
    return 1;
}

RMGXR_NATIVE_RASTER_EXPORT int RMGXR_NativeStereo_GetMenuPresentation(){
    if(::rmgxr::stereo_window::Enabled())return 0;
    // Explicit diagnostic control only. Normal launchers never set this flag.
    // Isolate final source RGB copying from automatic menu classification.
    const char*control=std::getenv("RMG_XR_DIAGNOSTIC_FORCE_MENU");
    if(control&&control[0]=='1'&&control[1]=='\0'){
        static bool reported=false;if(!reported){reported=true;LOG(LOG_MINIMAL,"1.08J FULL-SOURCE-MENU-CONTROL enabled; diagnostic opaque source screen, automatic routing unchanged");}
        return 1;
    }
    using namespace rmgxr::native_stereo_probe;
    if(gPresentedPaperPause)return 1; // Ordinary opaque game menu, retaining the configured HUD pose.
    if(gPresentedResidentTitleCard)return RMGXR_MENU_PRESENTATION_OPAQUE_CARD; // Opaque card plus authored colour beyond the quad.
    if(gPresentedPaperStart)return RMGXR_MENU_PRESENTATION_START_SCREEN;
    return gPureRasterMenu?1:0;
}
RMGXR_NATIVE_RASTER_EXPORT int RMGXR_NativeStereo_GetSourceSurround(float*bounds){
    if(::rmgxr::stereo_window::Enabled())return 0;
    return rmgxr::native_stereo_probe::gSourceSurround.Get(bounds)?1:0;
}
// Called only after an explicit Inspector source-frame capture. Eye buffers
// are borrowed while still owned by the current frame; never EnsureTargets.
RMGXR_NATIVE_RASTER_EXPORT unsigned RMGXR_NativeStereo_CaptureComparison(const char*prefix){
 using namespace rmgxr::native_stereo_probe;
 if(!prefix||!*prefix)return 0;
 ArmMixedSkyAudit();ArmFrameImageBurst(prefix);
 GLint target=0,v[4]{};glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);glGetIntegerv(GL_VIEWPORT,v);
 unsigned result=DumpComparisonTarget(std::string(prefix)+"-flat",GLuint(target),unsigned(std::max(0,v[0]+v[2])),unsigned(std::max(0,v[1]+v[3])))?1U:0U;
 if(Enabled()&&gTargetsReady&&gFrameHasDraws){
  for(unsigned eye=0;eye<2;++eye)if(gEyeFramebuffers[gRenderBank][eye]&&DumpComparisonTarget(std::string(prefix)+(eye?"-right-eye":"-left-eye"),gEyeFramebuffers[gRenderBank][eye],kEyeWidth,kEyeHeight))result|=2U<<eye;
  if(gHudFramebuffer&&DumpComparisonTarget(std::string(prefix)+"-hud",gHudFramebuffer,gHudWidth,gHudHeight))result|=8U;
 }
 return result;
}
#undef RMGXR_NATIVE_RASTER_EXPORT

ContextImpl::ContextImpl()
	: m_clampMode(graphics::ClampMode::ClippingEnabled)
{

}

ContextImpl::~ContextImpl()
{
}

bool ContextImpl::init()
{
	m_clampMode = graphics::ClampMode::ClippingEnabled;
	m_glInfo.init();
#if defined(OS_WINDOWS)
	// Calibrate once per context before installing the GL state cache.
	rmgxr::native_stereo_probe::gD24Sampling = {};
	if (!m_glInfo.isGLESX && (m_glInfo.majorVersion * 10 + m_glInfo.minorVersion >= 33))
		rmgxr::native_stereo_probe::gD24Sampling = rmgxr::source_depth_mask::ProbeD24Sampling();
#endif

	if (m_glInfo.isGLES2) {
		// Correct buffer target parameters, since GLES2 knows only GL_FRAMEBUFFER
		graphics::bufferTarget::DRAW_FRAMEBUFFER = graphics::bufferTarget::FRAMEBUFFER;
		graphics::bufferTarget::READ_FRAMEBUFFER = graphics::bufferTarget::FRAMEBUFFER;
	}

	if (!m_cachedFunctions)
		m_cachedFunctions.reset(new CachedFunctions(m_glInfo));

	{
		TextureManipulationObjectFactory textureObjectsFactory(m_glInfo, *m_cachedFunctions.get());
		m_createTexture.reset(textureObjectsFactory.getCreate2DTexture());
		m_init2DTexture.reset(textureObjectsFactory.getInit2DTexture());
		m_update2DTexture.reset(textureObjectsFactory.getUpdate2DTexture());
		m_set2DTextureParameters.reset(textureObjectsFactory.getSet2DTextureParameters());
	}

	{
		BufferManipulationObjectFactory bufferObjectFactory(m_glInfo, *m_cachedFunctions.get());
		m_fbTexFormats.reset(bufferObjectFactory.getFramebufferTextureFormats());
		m_createFramebuffer.reset(bufferObjectFactory.getCreateFramebufferObject());
		m_createRenderbuffer.reset(bufferObjectFactory.getCreateRenderbuffer());
		m_initRenderbuffer.reset(bufferObjectFactory.getInitRenderbuffer());
		m_addFramebufferRenderTarget.reset(bufferObjectFactory.getAddFramebufferRenderTarget());
		m_createPixelReadBuffer.reset(bufferObjectFactory.createPixelReadBuffer());
		m_blitFramebuffers.reset(bufferObjectFactory.getBlitFramebuffers());
	}

	{
#ifndef FORCE_UNBUFFERED_DRAWER
		if (!m_glInfo.isGLESX || (m_glInfo.bufferStorage && m_glInfo.drawElementsBaseVertex)) {
			auto drawer = std::make_unique<BufferedDrawer>(m_glInfo, m_cachedFunctions->getCachedVertexAttribArray(), m_cachedFunctions->getCachedBindBuffer());
			if (!drawer->ready()) return false;
			m_graphicsDrawer = std::move(drawer);
		} else
#endif
			m_graphicsDrawer.reset(new UnbufferedDrawer(m_glInfo, m_cachedFunctions->getCachedVertexAttribArray()));
	}

	resetCombinerProgramBuilder();
	return true;
}

void ContextImpl::destroy()
{
	rmgxr::native_stereo_probe::DestroyTargets();
	m_createTexture.reset();
	m_init2DTexture.reset();
	m_set2DTextureParameters.reset();

	m_createFramebuffer.reset();
	m_createRenderbuffer.reset();
	m_initRenderbuffer.reset();
	m_addFramebufferRenderTarget.reset();
	m_graphicsDrawer.reset();
	m_combinerProgramBuilder.reset();

	m_cachedFunctions.reset();
}

void ContextImpl::setClampMode(graphics::ClampMode _mode)
{
	if (!m_glInfo.isGLESX) {
		switch (_mode) {
		case graphics::ClampMode::ClippingEnabled:
			m_cachedFunctions->getCachedEnable(graphics::enable::DEPTH_CLAMP)->enable(false);
			m_cachedFunctions->getCachedEnable(graphics::enable::CLIP_DISTANCE0)->enable(false);
			break;
		case graphics::ClampMode::NoNearPlaneClipping:
			m_cachedFunctions->getCachedEnable(graphics::enable::DEPTH_CLAMP)->enable(true);
			m_cachedFunctions->getCachedEnable(graphics::enable::CLIP_DISTANCE0)->enable(true);
			break;
		case graphics::ClampMode::NoClipping:
			m_cachedFunctions->getCachedEnable(graphics::enable::DEPTH_CLAMP)->enable(true);
			m_cachedFunctions->getCachedEnable(graphics::enable::CLIP_DISTANCE0)->enable(false);
			break;
		}
	}
	m_clampMode = _mode;
}

graphics::ClampMode ContextImpl::getClampMode()
{
	return m_clampMode;
}

void ContextImpl::enable(graphics::EnableParam _parameter, bool _enable)
{
	m_cachedFunctions->getCachedEnable(_parameter)->enable(_enable);
}

u32 ContextImpl::isEnabled(graphics::EnableParam _parameter)
{
	return m_cachedFunctions->getCachedEnable(_parameter)->get();
}

void ContextImpl::cullFace(graphics::CullModeParam _mode)
{
	m_cachedFunctions->getCachedCullFace()->setCullFace(_mode);
}

void ContextImpl::enableDepthWrite(bool _enable)
{
	m_cachedFunctions->getCachedDepthMask()->setDepthMask(_enable);
}

void ContextImpl::setDepthCompare(graphics::CompareParam _mode)
{
	m_cachedFunctions->getCachedDepthCompare()->setDepthCompare(_mode);
}

void ContextImpl::setViewport(s32 _x, s32 _y, s32 _width, s32 _height)
{
	m_cachedFunctions->getCachedViewport()->setViewport(_x, _y, _width, _height);
}

void ContextImpl::setScissor(s32 _x, s32 _y, s32 _width, s32 _height)
{
	m_cachedFunctions->getCachedScissor()->setScissor(_x, _y, _width, _height);
}

void ContextImpl::setBlending(graphics::BlendParam _sfactor, graphics::BlendParam _dfactor)
{
	m_cachedFunctions->getCachedBlending()->setBlending(_sfactor, _dfactor);
	m_cachedFunctions->getCachedBlendingSeparate()->reset();
}

void ContextImpl::setBlendingSeparate(graphics::BlendParam _sfactorcolor, graphics::BlendParam _dfactorcolor, graphics::BlendParam _sfactoralpha, graphics::BlendParam _dfactoralpha)
{
	m_cachedFunctions->getCachedBlendingSeparate()->setBlendingSeparate(_sfactorcolor, _dfactorcolor, _sfactoralpha, _dfactoralpha);
	m_cachedFunctions->getCachedBlending()->reset();
}

void ContextImpl::setBlendColor(f32 _red, f32 _green, f32 _blue, f32 _alpha)
{
	m_cachedFunctions->getCachedBlendColor()->setBlendColor(_red, _green, _blue, _alpha);
}

void ContextImpl::clearColorBuffer(f32 _red, f32 _green, f32 _blue, f32 _alpha)
{
	CachedEnable * enableScissor = m_cachedFunctions->getCachedEnable(graphics::enable::SCISSOR_TEST);
	enableScissor->enable(false);

	if (m_glInfo.isGLES2) {
		m_cachedFunctions->getCachedClearColor()->setClearColor(_red, _green, _blue, _alpha);
		glClear(GL_COLOR_BUFFER_BIT);
	} else {
		GLfloat values[4] = {_red, _green, _blue, _alpha};
		glClearBufferfv(GL_COLOR, 0, values);
	}

	enableScissor->enable(true);
}

void ContextImpl::clearNativeDepth()
{
    rmgxr::native_stereo_probe::ClearEyeDepthFromSource();
}

void ContextImpl::clearDepthBuffer()
{
	CachedEnable * enableScissor = m_cachedFunctions->getCachedEnable(graphics::enable::SCISSOR_TEST);
	CachedDepthMask * depthMask = m_cachedFunctions->getCachedDepthMask();
	enableScissor->enable(false);

	depthMask->setDepthMask(true);
	glClear(GL_DEPTH_BUFFER_BIT);

	enableScissor->enable(true);
}

void ContextImpl::setPolygonOffset(f32 _factor, f32 _units)
{
	glPolygonOffset(_factor, _units);
}

/*---------------Texture-------------*/

graphics::ObjectHandle ContextImpl::createTexture(graphics::Parameter _target)
{
	return m_createTexture->createTexture(_target);
}

void ContextImpl::deleteTexture(graphics::ObjectHandle _name)
{
	u32 glName(_name);
	glDeleteTextures(1, &glName);
	m_init2DTexture->reset(_name);
	// GL may recycle a deleted name; never suppress the next bind of it.
	m_cachedFunctions->getCachedBindTexture()->invalidate(_name);

	m_cachedFunctions->getTexParams()->erase(u32(_name));
}

void ContextImpl::init2DTexture(const graphics::Context::InitTextureParams & _params)
{
	m_init2DTexture->init2DTexture(_params);
}

void ContextImpl::update2DTexture(const graphics::Context::UpdateTextureDataParams & _params)
{
	m_update2DTexture->update2DTexture(_params);
}

void ContextImpl::setTextureParameters(const graphics::Context::TexParameters & _parameters)
{
	m_set2DTextureParameters->setTextureParameters(_parameters);
}

void ContextImpl::bindTexture(const graphics::Context::BindTextureParameters & _params) {
	m_cachedFunctions->getCachedBindTexture()->bind(_params.textureUnitIndex, _params.target, _params.texture);
}

void ContextImpl::setTextureUnpackAlignment(s32 _param)
{
	m_cachedFunctions->getCachedTextureUnpackAlignment()->setTextureUnpackAlignment(_param);
}

s32 ContextImpl::getTextureUnpackAlignment() const
{
	GLint unpackAlignment;
	glGetIntegerv(GL_UNPACK_ALIGNMENT, &unpackAlignment);
	return unpackAlignment;
}

s32 ContextImpl::getMaxTextureSize() const
{
	GLint maxTextureSize;
	glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTextureSize);
	return maxTextureSize;
}

f32 ContextImpl::getMaxAnisotropy() const
{
	GLfloat maxInisotropy = 0.0f;

	if (m_glInfo.anisotropic_filtering) {
		glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxInisotropy);
		return maxInisotropy;
	} else {
		return 0.0f;
	}
}

void ContextImpl::bindImageTexture(const graphics::Context::BindImageTextureParameters & _params)
{
	glBindImageTexture(GLuint(_params.imageUnit), GLuint(_params.texture), 0, GL_FALSE, 0, GLenum(_params.accessMode), GLenum(_params.textureFormat));
}

u32 ContextImpl::convertInternalTextureFormat(u32 _format) const
{
	if (!m_glInfo.isGLES2)
		return _format;

	switch (_format) {
	case GL_RGB8:
		return GL_RGB;
	case GL_RGBA8:
	case GL_RGBA4:
	case GL_RGB5_A1:
		return GL_RGBA;
	}

	return _format;
}

void ContextImpl::textureBarrier()
{
	if (m_glInfo.texture_barrier)
		glTextureBarrier();
	else if (m_glInfo.texture_barrierNV)
		glTextureBarrierNV();
}

/*---------------Framebuffer-------------*/

graphics::FramebufferTextureFormats * ContextImpl::getFramebufferTextureFormats()
{
	return m_fbTexFormats.release();
}

graphics::ObjectHandle ContextImpl::createFramebuffer()
{
	return m_createFramebuffer->createFramebuffer();
}

void ContextImpl::deleteFramebuffer(graphics::ObjectHandle _name)
{
	u32 fbo(_name);
	if (fbo != 0) {
		glDeleteFramebuffers(1, &fbo);
		m_cachedFunctions->getCachedBindFramebuffer()->reset();
	}
}

void ContextImpl::bindFramebuffer(graphics::BufferTargetParam _target, graphics::ObjectHandle _name)
{
	if (m_glInfo.renderer == Renderer::VideoCore) {
		CachedDepthMask * depthMask = m_cachedFunctions->getCachedDepthMask();
		depthMask->setDepthMask(true);
		glClear(GL_DEPTH_BUFFER_BIT);
	}
	m_cachedFunctions->getCachedBindFramebuffer()->bind(_target, _name);
}

graphics::ObjectHandle ContextImpl::createRenderbuffer()
{
	return m_createRenderbuffer->createRenderbuffer();
}

void ContextImpl::initRenderbuffer(const graphics::Context::InitRenderbufferParams & _params)
{
	m_initRenderbuffer->initRenderbuffer(_params);
}

void ContextImpl::addFrameBufferRenderTarget(const graphics::Context::FrameBufferRenderTarget & _params)
{
	m_addFramebufferRenderTarget->addFrameBufferRenderTarget(_params);
}

bool ContextImpl::blitFramebuffers(const graphics::Context::BlitFramebuffersParams & _params)
{
	return m_blitFramebuffers->blitFramebuffers(_params);
}

void ContextImpl::setDrawBuffers(u32 _num)
{
	GLenum targets[5] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2, GL_COLOR_ATTACHMENT3, GL_COLOR_ATTACHMENT4};
	glDrawBuffers(_num, targets);
}

graphics::PixelReadBuffer * ContextImpl::createPixelReadBuffer(size_t _sizeInBytes)
{
	if (m_createPixelReadBuffer)
		return m_createPixelReadBuffer->createPixelReadBuffer(_sizeInBytes);
	return nullptr;
}

graphics::ColorBufferReader * ContextImpl::createColorBufferReader(CachedTexture * _pTexture)
{
#if defined(EGL) && defined(OS_ANDROID)
	if (m_glInfo.eglImage)
		return new ColorBufferReaderWithEGLImage(_pTexture, m_cachedFunctions->getCachedBindTexture());
#endif

	if (m_glInfo.bufferStorage && m_glInfo.renderer != Renderer::Intel)
		return new ColorBufferReaderWithBufferStorage(_pTexture, m_cachedFunctions->getCachedBindBuffer());

	if (!m_glInfo.isGLES2)
		return new ColorBufferReaderWithPixelBuffer(_pTexture, m_cachedFunctions->getCachedBindBuffer());

	return new ColorBufferReaderWithReadPixels(_pTexture);
}

/*---------------Shaders-------------*/

bool ContextImpl::isCombinerProgramBuilderObsolete()
{
	if (!m_combinerProgramBuilder)
		return true;
	return m_combinerProgramBuilder->isObsolete();
}

void ContextImpl::resetCombinerProgramBuilder()
{
	if (!isCombinerProgramBuilderObsolete())
		return;

	if (config.generalEmulation.enableInaccurateTextureCoordinates) {
		m_combinerProgramBuilder = std::make_unique<glsl::CombinerProgramBuilderFast>(m_glInfo, m_cachedFunctions->getCachedUseProgram());
	} else {
		m_combinerProgramBuilder = std::make_unique<glsl::CombinerProgramBuilderAccurate>(m_glInfo, m_cachedFunctions->getCachedUseProgram());
	}

	m_specialShadersFactory.reset(new glsl::SpecialShadersFactory(m_glInfo,
		m_cachedFunctions->getCachedUseProgram(),
		m_combinerProgramBuilder->getVertexShaderHeader(),
		m_combinerProgramBuilder->getFragmentShaderHeader(),
		m_combinerProgramBuilder->getFragmentShaderEnd()));
}

graphics::CombinerProgram * ContextImpl::createCombinerProgram(Combiner & _color, Combiner & _alpha, const CombinerKey & _key)
{
	return m_combinerProgramBuilder->buildCombinerProgram(_color, _alpha, _key);
}

bool ContextImpl::saveShadersStorage(const graphics::Combiners & _combiners)
{
	glsl::ShaderStorage storage(m_glInfo, m_cachedFunctions->getCachedUseProgram());
	return storage.saveShadersStorage(_combiners);
}

bool ContextImpl::loadShadersStorage(graphics::Combiners & _combiners)
{
	const char* rmgxrNativeProbe = std::getenv("RMG_XR_NATIVE_SBS_PROBE");
	if (rmgxrNativeProbe != nullptr && rmgxrNativeProbe[0] != '\0' && rmgxrNativeProbe[0] != '0') {
		static bool logged = false;
		if (!logged) {
			LOG(LOG_MINIMAL, "RMG XR 0.11A.1 shader-cache bypass active: fresh native-raster stereo uniforms compiled for independent eye targets.");
			logged = true;
		}
		return false;
	}
	glsl::ShaderStorage storage(m_glInfo, m_cachedFunctions->getCachedUseProgram());
	return storage.loadShadersStorage(_combiners);
}

graphics::ShaderProgram * ContextImpl::createDepthFogShader()
{
	return m_specialShadersFactory->createShadowMapShader();
}

graphics::TexrectDrawerShaderProgram * ContextImpl::createTexrectDrawerDrawShader()
{
	return m_specialShadersFactory->createTexrectDrawerDrawShader();
}

graphics::ShaderProgram * ContextImpl::createTexrectDrawerClearShader()
{
	return m_specialShadersFactory->createTexrectDrawerClearShader();
}

graphics::ShaderProgram * ContextImpl::createTexrectUpscaleCopyShader()
{
	return m_specialShadersFactory->createTexrectUpscaleCopyShader();
}

graphics::ShaderProgram * ContextImpl::createTexrectColorAndDepthUpscaleCopyShader()
{
	return m_specialShadersFactory->createTexrectColorAndDepthUpscaleCopyShader();
}

graphics::ShaderProgram * ContextImpl::createTexrectDownscaleCopyShader()
{
	return m_specialShadersFactory->createTexrectDownscaleCopyShader();
}

graphics::ShaderProgram * ContextImpl::createTexrectColorAndDepthDownscaleCopyShader()
{
	return m_specialShadersFactory->createTexrectColorAndDepthDownscaleCopyShader();
}

graphics::ShaderProgram * ContextImpl::createGammaCorrectionShader()
{
	return m_specialShadersFactory->createGammaCorrectionShader();
}

graphics::ShaderProgram * ContextImpl::createFXAAShader()
{
	return m_specialShadersFactory->createFXAAShader();
}

graphics::TextDrawerShaderProgram * ContextImpl::createTextDrawerShader()
{
	return m_specialShadersFactory->createTextDrawerShader();
}

void ContextImpl::resetShaderProgram()
{
	m_cachedFunctions->getCachedUseProgram()->useProgram(graphics::ObjectHandle::null);
}

void ContextImpl::drawTriangles(const graphics::Context::DrawTriangleParameters & _params)
{
	m_graphicsDrawer->drawTriangles(_params);
}

void ContextImpl::drawRects(const graphics::Context::DrawRectParameters & _params)
{
	m_graphicsDrawer->drawRects(_params);
}

void ContextImpl::drawLine(f32 _width, SPVertex * _vertices)
{
	m_graphicsDrawer->drawLine(_width, _vertices);
}

f32 ContextImpl::getMaxLineWidth()
{
	GLfloat lineWidthRange[2] = { 0.0f, 0.0f };
	glGetFloatv(GL_ALIASED_LINE_WIDTH_RANGE, lineWidthRange);
	return lineWidthRange[1];
}

bool ContextImpl::isSupported(graphics::SpecialFeatures _feature) const
{
	switch (_feature) {
	case graphics::SpecialFeatures::BlitFramebuffer:
		return !m_glInfo.isGLES2;
	case graphics::SpecialFeatures::WeakBlitFramebuffer:
		return m_glInfo.isGLESX;
	case graphics::SpecialFeatures::Multisampling:
		return m_glInfo.msaa;
	case graphics::SpecialFeatures::ImageTextures:
		return m_glInfo.imageTextures;
	case graphics::SpecialFeatures::ShaderProgramBinary:
		return m_glInfo.shaderStorage;
	case graphics::SpecialFeatures::DepthFramebufferTextures:
		return m_glInfo.depthTexture;
	case graphics::SpecialFeatures::IntegerTextures:
		return !m_glInfo.isGLES2;
	case graphics::SpecialFeatures::N64DepthWithFbFetchDepth:
		return m_glInfo.n64DepthWithFbFetch;
	case graphics::SpecialFeatures::FramebufferFetchColor:
		return m_glInfo.ext_fetch || m_glInfo.ext_fetch_arm;
	case graphics::SpecialFeatures::TextureBarrier:
		return m_glInfo.texture_barrier || m_glInfo.texture_barrierNV;
	case graphics::SpecialFeatures::EglImage:
		return m_glInfo.eglImage;
	case graphics::SpecialFeatures::EglImageFramebuffer:
		return m_glInfo.eglImageFramebuffer;
	case graphics::SpecialFeatures::DualSourceBlending:
		return m_glInfo.dual_source_blending;
	}
	return false;
}

s32 ContextImpl::getMaxMSAALevel()
{
	GLint maxMSAALevel = 0;
	glGetIntegerv(GL_MAX_SAMPLES, &maxMSAALevel);
	// Limit maxMSAALevel by 16.
	// Graphics driver may return 32 for max samples, but pixel format with 32 samples is not supported.
	return std::min(maxMSAALevel, 16);
}

bool ContextImpl::isError() const
{
	return Utils::isGLError();
}

bool ContextImpl::isFramebufferError() const
{
	return Utils::isFramebufferError();
}
