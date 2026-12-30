#include <Config.h>
#include <N64.h>
#include <Log.h>
#include <Graphics/Context.h>
#include "opengl_ColorBufferReaderWithBufferStorage.h"
#include "RMGXRPerfTiming.h"

using namespace graphics;
using namespace opengl;

ColorBufferReaderWithBufferStorage::ColorBufferReaderWithBufferStorage(CachedTexture * _pTexture,
	CachedBindBuffer * _bindBuffer)
	: ColorBufferReader(_pTexture), m_bindBuffer(_bindBuffer)
{
	_initBuffers();
}

ColorBufferReaderWithBufferStorage::~ColorBufferReaderWithBufferStorage()
{
	_destroyBuffers();
}

void ColorBufferReaderWithBufferStorage::_initBuffers()
{
	m_numPBO = std::max(1u, config.frameBufferEmulation.copyToRDRAM);
	const char* native = std::getenv("RMG_XR_NATIVE_CAMERA");
	m_bufferedColor = rmgxr::tooie_readback::Enabled() && native && native[0]=='1' &&
		rmgxr::tooie_readback::Title(HEADER) && m_pTexture->width == 304 &&
		config.frameBufferEmulation.copyToRDRAM == Config::ctSync &&
		!config.video.threadedVideo && ptrFenceSync && ptrClientWaitSync && ptrDeleteSync;
	if (m_bufferedColor) m_numPBO = 2;
	if (m_numPBO > _maxPBO)
		m_numPBO = _maxPBO;

	// Generate Pixel Buffer Objects
	glGenBuffers(m_numPBO, m_PBO);
	m_curIndex = 0;

	// Initialize Pixel Buffer Objects
	for (u32 index = 0; index < m_numPBO; ++index) {
		m_bindBuffer->bind(Parameter(GL_PIXEL_PACK_BUFFER), ObjectHandle(m_PBO[index]));
		glBufferStorage(GL_PIXEL_PACK_BUFFER, m_pTexture->textureBytes, nullptr, GL_MAP_READ_BIT | GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT | GL_CLIENT_STORAGE_BIT);
		m_PBOData[index] = glMapBufferRange(GL_PIXEL_PACK_BUFFER, 0, m_pTexture->textureBytes, GL_MAP_READ_BIT | GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT);
	}

	m_bindBuffer->bind(Parameter(GL_PIXEL_PACK_BUFFER), ObjectHandle::null);
}

void ColorBufferReaderWithBufferStorage::_destroyBuffers()
{
	if (m_pending) {
		ptrDeleteSync(m_pending);
		m_pending = nullptr;
	}
	glDeleteBuffers(m_numPBO, m_PBO);

	for (u32 index = 0; index < m_numPBO; ++index) {
		m_PBO[index] = 0;
	}
}

const u8 * ColorBufferReaderWithBufferStorage::_readPixels(const ReadColorBufferParams& _params, u32& _heightOffset,
	u32& _stride)
{
	GLenum format = GLenum(_params.colorFormat);
	GLenum type = GLenum(_params.colorType);

	// Stage the new copy in the other PBO. Never read an unwritten slot,
	// a mismatched image, or a mapping whose GPU write is still pending.
	const auto current = rmgxr::tooie_readback::request;
	const bool eligible = m_bufferedColor && _params.sync && current.address &&
		_params.x0==0 && _params.y0==0 && _params.width==304 && _params.height==228 &&
		_params.colorFormatBytes==4 && m_PBOData[0] && m_PBOData[1];
	bool reuse = eligible && current.follows(m_lastRead);
	if (m_pending) {
		if (reuse) {
			rmgxr::perf::Scope wait(rmgxr::perf::Bucket::ColorWait);
			const auto status = ptrClientWaitSync(m_pending, GL_SYNC_FLUSH_COMMANDS_BIT, GL_TIMEOUT_IGNORED);
			reuse = status==GL_ALREADY_SIGNALED || status==GL_CONDITION_SATISFIED;
		}
		ptrDeleteSync(m_pending);
		m_pending = nullptr;
	}
	m_lastRead = eligible ? current : rmgxr::tooie_readback::Request{};
	const u32 previous = m_curIndex;
	if (reuse) m_curIndex ^= 1;

	m_bindBuffer->bind(Parameter(GL_PIXEL_PACK_BUFFER), ObjectHandle(m_PBO[m_curIndex]));

	{
		rmgxr::perf::Scope read(rmgxr::perf::Bucket::ColorRead);
		glReadPixels(_params.x0, _params.y0, m_pTexture->width, _params.height, format, type, nullptr);
	}

	if (reuse) {
		m_pending = ptrFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
		if (!m_pending) {
			rmgxr::perf::Scope wait(rmgxr::perf::Bucket::ColorWait);
			glFinish();
			reuse = false;
			m_bufferedColor = false;
		} else {
			static thread_local bool logged = false;
			if (!logged) {
				LOG(LOG_MINIMAL, "Tooie buffered colour readback active at %08x", current.address);
				logged = true;
			}
		}
	} else if (!_params.sync) {
		m_curIndex = (m_curIndex + 1) % m_numPBO;
	} else {
		rmgxr::perf::Scope wait(rmgxr::perf::Bucket::ColorWait);
		glFinish();
	}

	_heightOffset = 0;
	_stride = m_pTexture->width;

	return reinterpret_cast<u8*>(m_PBOData[reuse ? previous : m_curIndex]);
}

void ColorBufferReaderWithBufferStorage::cleanUp()
{
	m_bindBuffer->bind(Parameter(GL_PIXEL_PACK_BUFFER), ObjectHandle::null);
}
