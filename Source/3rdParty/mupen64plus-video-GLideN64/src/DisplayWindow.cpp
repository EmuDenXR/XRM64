#include <assert.h>
#include <cstdlib>
#include "Config.h"
#include "RSP.h"
#include "gDP.h"
#include "gSP.h"
#include "VI.h"
#include "Graphics/Context.h"
#include "DisplayWindow.h"
#include "PluginAPI.h"
#include "Log.h"
#include "FrameBuffer.h"

// RMG XR 0.11A.1: publish only completed eye pairs at the real frame boundary.
extern "C" void RMGXR_NativeStereo_PublishRasterFrame(const FrameBuffer* presented);
bool RMGXR_NativeStereo_KeepSourceOnResize();
#include "RMGXRElementTracker.h"

bool DisplayWindow::start()
{
	m_sourceWidth = 0;
	m_restartPending = false;
	if (!_start())
		return false;

	graphics::ObjectHandle::defaultFramebuffer = _getDefaultFramebuffer();

	if (!gfxContext.init()) {
		LOG(LOG_ERROR, "GLideN64: unable to initialize OpenGL draw buffers.");
		_stop();
		return false;
	}
	m_drawer._initData();
	m_buffersSwapCount = 0;
	rmgxr::ElementTracker::get().beginSession();

	// only query max MSAA when needed
	if (m_maxMsaa == 0) {
		m_maxMsaa = gfxContext.getMaxMSAALevel();
	}

	if (m_maxAnisotropy == 0) {
		m_maxAnisotropy = static_cast<u32>(gfxContext.getMaxAnisotropy());
	}

	return true;
}

void DisplayWindow::stop()
{
	rmgxr::ElementTracker::get().endSession();
	m_drawer._destroyData();
	gfxContext.destroy();
	_stop();
}

void DisplayWindow::restart()
{
	m_restartPending = true;
	_restart();
	m_bResizeWindow = true;
}

void DisplayWindow::swapBuffers(const FrameBuffer* presented)
{
	rmgxr::ElementTracker::get().endFrame();
	m_drawer.drawOSD();
	m_drawer.clearStatistics();
	// 0.11A.1: all sidecar eye draws for this GLideN64 frame are complete.
	// Publish atomically before the desktop swap. OpenXR reads only this
	// published bank while the next game frame renders into another bank.
	RMGXR_NativeStereo_PublishRasterFrame(presented);
	_swapBuffers();
	if (!RSP.LLE) {
		if ((config.generalEmulation.hacks & hack_doNotResetOtherModeL) == 0)
			gDP.otherMode.l = 0;
		if ((config.generalEmulation.hacks & hack_doNotResetOtherModeH) == 0)
			gDP.otherMode.h = 0x0CFF;
	}
	++m_buffersSwapCount;
}

void DisplayWindow::setCaptureScreen(const char * const _strDirectory)
{
	::mbstowcs(m_strScreenDirectory, _strDirectory, PLUGIN_PATH_SIZE - 1);
	m_bCaptureScreen = true;
}

void DisplayWindow::saveScreenshot()
{
	if (!m_bCaptureScreen)
		return;
	_saveScreenshot();
	m_bCaptureScreen = false;
}

void DisplayWindow::saveBufferContent(FrameBuffer * _pBuffer)
{
	saveBufferContent(_pBuffer->m_FBO, _pBuffer->m_pTexture);
}

void DisplayWindow::saveBufferContent(graphics::ObjectHandle _fbo, CachedTexture *_pTexture)
{
	if (wcslen(m_strScreenDirectory) == 0) {
		api().FindPluginPath(m_strScreenDirectory);
		std::wstring pluginPath(m_strScreenDirectory);
		if (pluginPath.back() != L'/')
			pluginPath += L'/';
		::wcsncpy(m_strScreenDirectory, pluginPath.c_str(), std::min(size_t(PLUGIN_PATH_SIZE), pluginPath.length() + 1));
	}
	_saveBufferContent(_fbo, _pTexture);
}

bool DisplayWindow::changeWindow()
{
	if (!m_bToggleFullscreen)
		return false;
	m_drawer._destroyData();
	_changeWindow();
	updateScale();
	m_drawer._initData();
	m_bToggleFullscreen = false;
	return true;
}

void DisplayWindow::closeWindow()
{
	if (!m_bToggleFullscreen || !m_bFullscreen)
		return;
	m_drawer._destroyData();
	_changeWindow();
	m_bToggleFullscreen = false;
}


void DisplayWindow::setWindowSize(u32 _width, u32 _height)
{
	if (m_bResizeWindow || m_screenWidth != _width || m_screenHeight != _height) {
		m_resizeWidth = _width;
		m_resizeHeight = _height;
		m_bResizeWindow = true;
	}
}

bool DisplayWindow::resizeWindow()
{
	if (!m_bResizeWindow)
		return false;

	// A Qt drawable resize does not change the context or the emulated image.
	// Retain offscreen attachments and their pixel scale for native stereo.
	if (!m_restartPending && config.frameBufferEmulation.enable &&
		RMGXR_NativeStereo_KeepSourceOnResize()) {
		if (!m_resizeWidth || !m_resizeHeight) {
			// A minimized desktop drawable is not an XR surface loss.
			m_bResizeWindow = false;
			return true;
		}
		const u32 previousWidth = getSourceWidth();
		const f32 previousAdjustScale = getAdjustScale();
		const bool previousAdjustScreen = isAdjustScreen();
		if (previousWidth && _resizeDrawableOnly()) {
			m_sourceWidth = previousWidth;
			m_sourceAdjustScale = previousAdjustScale;
			m_sourceAdjustScreen = previousAdjustScreen;
			updateScale();
			gSP.changed |= CHANGED_VIEWPORT;
			gDP.changed |= CHANGED_SCISSOR;
			m_bResizeWindow = false;
			return true;
		}
	}
	m_sourceWidth = 0;
	m_restartPending = false;
	m_drawer._destroyData();
	if (!_resizeWindow())
		if(!_start())
			return false;
	updateScale();
	m_drawer._initData();
	m_bResizeWindow = false;
	return true;
}

f32 DisplayWindow::getSourceScaleX() const
{
	return m_sourceWidth && VI.width ? static_cast<f32>(m_sourceWidth) / static_cast<f32>(VI.width) : getScaleX();
}

void DisplayWindow::updateScale()
{
	if (VI.width == 0 || VI.height == 0)
		return;
	m_scaleX = static_cast<f32>(m_width) / static_cast<f32>(VI.width);
	m_scaleY = static_cast<f32>(m_height) / static_cast<f32>(VI.height);
}

void DisplayWindow::_setBufferSize()
{
	m_bAdjustScreen = false;
	switch (config.frameBufferEmulation.aspect) {
	case Config::aStretch: // stretch
		m_width = m_screenWidth;
		m_height = m_screenHeight;
		break;
	case Config::a43: // force 4/3
		if (m_screenWidth * 3 / 4 > m_screenHeight) {
			m_height = m_screenHeight;
			m_width = m_screenHeight * 4 / 3;
		} else if (m_screenHeight * 4 / 3 > m_screenWidth) {
			m_width = m_screenWidth;
			m_height = m_screenWidth * 3 / 4;
		} else {
			m_width = m_screenWidth;
			m_height = m_screenHeight;
		}
		break;
	case Config::a169: // force 16/9
		if (m_screenWidth * 9 / 16 > m_screenHeight) {
			m_height = m_screenHeight;
			m_width = m_screenHeight * 16 / 9;
		} else if (m_screenHeight * 16 / 9 > m_screenWidth) {
			m_width = m_screenWidth;
			m_height = m_screenWidth * 9 / 16;
		} else {
			m_width = m_screenWidth;
			m_height = m_screenHeight;
		}
		break;
	case Config::aAdjust43: // adjust
		m_width = m_screenWidth;
		m_height = m_screenHeight;
		if (m_screenWidth * 3 / 4 > m_screenHeight) {
			f32 width43 = m_screenHeight * 4.0f / 3.0f;
			m_adjustScale = width43 / m_screenWidth;
			m_bAdjustScreen = true;
		}
		break;
	case Config::aAdjust169: // adjust
		m_width = m_screenWidth;
		m_height = m_screenHeight;
		if (m_screenWidth * 9 / 16 > m_screenHeight) {
			f32 width169 = m_screenHeight * 16.0f / 9.0f;
			m_adjustScale = width169 / m_screenWidth;
			m_bAdjustScreen = true;
		}
		break;
	default:
		assert(false && "Unknown aspect ratio");
		m_width = m_screenWidth;
		m_height = m_screenHeight;
	}
}

void DisplayWindow::readScreen(void **_pDest, long *_pWidth, long *_pHeight)
{
	_readScreen(_pDest, _pWidth, _pHeight);
}

void DisplayWindow::readScreen2(void * _dest, int * _width, int * _height, int _front)
{
	_readScreen2(_dest, _width, _height, _front);
}

u32 DisplayWindow::maxMSAALevel() const
{
	return m_maxMsaa;
}

u32 DisplayWindow::maxAnisotropy() const
{
	return m_maxAnisotropy;
}
