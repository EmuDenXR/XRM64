#include <algorithm>
#include <cmath>
#include <Config.h>
#include <Log.h>
#include <RMGXRElementTracker.h>
#include <CRC.h>
#include "GLFunctions.h"
#include "RMGXRNativeStereoProbe.h"
#include "RMGXRTriangleClassification.h"
#include "RMGXRLineGeometry.h"
#include "opengl_Attributes.h"
#include "opengl_BufferedDrawer.h"

using namespace graphics;
using namespace opengl;

namespace
{
bool RmgXrNativeTriangle(const graphics::Context::DrawTriangleParameters& params)
{
    if(!params.vertices || !params.verticesCount || params.verticesCount>65536) return false;
    const u32 count=params.elements ? params.elementsCount : params.verticesCount;
    if(count>1000000)return false;
    if(params.elements && GLenum(params.elementsType)!=GL_UNSIGNED_BYTE && GLenum(params.elementsType)!=GL_UNSIGNED_SHORT)return false;
    for(u32 i=0;i<count;++i) {
        const u32 index=!params.elements ? i : GLenum(params.elementsType)==GL_UNSIGNED_BYTE ?
            static_cast<const u8*>(params.elements)[i] : static_cast<const u16*>(params.elements)[i];
        if(index>=params.verticesCount || (params.vertices[index].modify & (MODIFY_XY|MODIFY_Z)))return false;
    }
    return count!=0;
}
bool RmgXrIsNdcRect(const graphics::Context::DrawRectParameters& params)
{
    if (params.vertices == nullptr || params.verticesCount == 0) return false;
    for (u32 i=0;i<params.verticesCount;++i)
        if (std::fabs(params.vertices[i].x)>2.5f || std::fabs(params.vertices[i].y)>2.5f) return false;
    return true;
}
bool RmgXrLargeNdcRect(const graphics::Context::DrawRectParameters& params)
{
	if (params.vertices == nullptr || params.verticesCount == 0)
		return false;

	float minX = params.vertices[0].x;
	float maxX = params.vertices[0].x;
	float minY = params.vertices[0].y;
	float maxY = params.vertices[0].y;
	float maxAbsX = std::fabs(params.vertices[0].x);
	float maxAbsY = std::fabs(params.vertices[0].y);
	for (u32 i = 1; i < params.verticesCount; ++i) {
		minX = std::min(minX, params.vertices[i].x);
		maxX = std::max(maxX, params.vertices[i].x);
		minY = std::min(minY, params.vertices[i].y);
		maxY = std::max(maxY, params.vertices[i].y);
		maxAbsX = std::max(maxAbsX, std::fabs(params.vertices[i].x));
		maxAbsY = std::max(maxAbsY, std::fabs(params.vertices[i].y));
	}

	// GLideN64 copy/present rectangles are already NDC. Native N64 pixel
	// rectangles are deliberately not classified here.
	if (maxAbsX > 2.5f || maxAbsY > 2.5f)
		return false;

	const float normalisedWidth = std::clamp((maxX - minX) * 0.5f, 0.0f, 1.0f);
	const float normalisedHeight = std::clamp((maxY - minY) * 0.5f, 0.0f, 1.0f);
	return normalisedWidth * normalisedHeight >= 0.72f;
}
}
const u32 BufferedDrawer::m_bufMaxSize = 8 * 1024 * 1024; // 8 MB
#ifndef GL_DEBUG
const GLbitfield BufferedDrawer::m_bufAccessBits = GL_MAP_WRITE_BIT | GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT;
const GLbitfield BufferedDrawer::m_bufMapBits = GL_MAP_WRITE_BIT | GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT;
#else
const GLbitfield BufferedDrawer::m_bufAccessBits = GL_MAP_WRITE_BIT | GL_MAP_PERSISTENT_BIT;
const GLbitfield BufferedDrawer::m_bufMapBits = GL_MAP_WRITE_BIT | GL_MAP_PERSISTENT_BIT | GL_MAP_FLUSH_EXPLICIT_BIT;
#endif

BufferedDrawer::BufferedDrawer(const GLInfo & _glinfo, CachedVertexAttribArray * _cachedAttribArray, CachedBindBuffer * _bindBuffer)
: m_glInfo(_glinfo)
, m_cachedAttribArray(_cachedAttribArray)
, m_bindBuffer(_bindBuffer)
{
	m_vertices.resize(VERTBUFF_SIZE);
	/* Init buffers for rects */
	glGenVertexArrays(1, &m_rectsBuffers.vao);
	glBindVertexArray(m_rectsBuffers.vao);
	if (!_initBuffer(m_rectsBuffers.vbo, m_bufMaxSize)) return;
	m_cachedAttribArray->enableVertexAttribArray(rectAttrib::position, true);
	m_cachedAttribArray->enableVertexAttribArray(rectAttrib::texcoord0, true);
	m_cachedAttribArray->enableVertexAttribArray(rectAttrib::texcoord1, true);
	m_cachedAttribArray->enableVertexAttribArray(rectAttrib::barycoords, true);
	glVertexAttribPointer(rectAttrib::position, 4, GL_FLOAT, GL_FALSE, sizeof(RectVertex), (const GLvoid *)(offsetof(RectVertex, x)));
	glVertexAttribPointer(rectAttrib::texcoord0, 2, GL_FLOAT, GL_FALSE, sizeof(RectVertex), (const GLvoid *)(offsetof(RectVertex, s0)));
	glVertexAttribPointer(rectAttrib::texcoord1, 2, GL_FLOAT, GL_FALSE, sizeof(RectVertex), (const GLvoid *)(offsetof(RectVertex, s1)));
	if (_glinfo.coverage)
		glVertexAttribPointer(rectAttrib::barycoords, 2, GL_FLOAT, GL_FALSE, sizeof(RectVertex), (const GLvoid *)(offsetof(RectVertex, bc0)));

	/* Init buffers for triangles */
	glGenVertexArrays(1, &m_trisBuffers.vao);
	glBindVertexArray(m_trisBuffers.vao);
	if (!_initBuffer(m_trisBuffers.vbo, m_bufMaxSize) || !_initBuffer(m_trisBuffers.ebo, m_bufMaxSize)) return;
	m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::position, true);
	m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::color, true);
	m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::texcoord, true);
	m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::modify, true);
	m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::numlights, false);
	glVertexAttribPointer(triangleAttrib::position, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (const GLvoid *)(offsetof(Vertex, x)));
	glVertexAttribPointer(triangleAttrib::color, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (const GLvoid *)(offsetof(Vertex, r)));
	glVertexAttribPointer(triangleAttrib::texcoord, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (const GLvoid *)(offsetof(Vertex, s)));
	glVertexAttribPointer(triangleAttrib::modify, 4, GL_BYTE, GL_TRUE, sizeof(Vertex), (const GLvoid *)(offsetof(Vertex, modify)));
	if (_glinfo.coverage) {
		m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::barycoords, true);
		glVertexAttribPointer(triangleAttrib::barycoords, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (const GLvoid*)(offsetof(Vertex, bc0)));
	}
	m_ready = true;
}

bool BufferedDrawer::_initBuffer(Buffer & _buffer, GLuint _bufSize)
{
	_buffer.size = _bufSize;
	glGenBuffers(1, &_buffer.handle);
	if (!_buffer.handle) return false;
	m_bindBuffer->bind(Parameter(_buffer.type), ObjectHandle(_buffer.handle));
	if (!m_glInfo.bufferStorage) {
		glBufferData(_buffer.type, _bufSize, nullptr, GL_DYNAMIC_DRAW);
		return true;
	}

	glBufferStorage(_buffer.type, _bufSize, nullptr, m_bufAccessBits);
	_buffer.data = (GLubyte*)glMapBufferRange(_buffer.type, 0, _bufSize, m_bufMapBits);
	if (_buffer.data) return true;

	// Immutable storage cannot be replaced with BufferData on the same name.
	// Clear the cached binding before deletion; GL may return the same name again.
	m_bindBuffer->bind(Parameter(_buffer.type), ObjectHandle::null);
	glDeleteBuffers(1, &_buffer.handle);
	_buffer.handle = 0;
	glGenBuffers(1, &_buffer.handle);
	if (!_buffer.handle) return false;
	m_bindBuffer->bind(Parameter(_buffer.type), ObjectHandle(_buffer.handle));
	glBufferData(_buffer.type, _bufSize, nullptr, GL_DYNAMIC_DRAW);
	// Validate the existing mutable upload path before publishing this drawer.
	if (!glMapBufferRange(_buffer.type, 0, _bufSize, GL_MAP_WRITE_BIT | GL_MAP_UNSYNCHRONIZED_BIT)) return false;
	if (!glUnmapBuffer(_buffer.type)) return false;
	LOG(LOG_WARNING, "GLideN64: persistent draw-buffer map failed for target 0x%x; retrying uploads with mutable storage.", unsigned(_buffer.type));
	return true;
}

BufferedDrawer::~BufferedDrawer()
{
	m_bindBuffer->bind(Parameter(GL_ARRAY_BUFFER), ObjectHandle::null);
	m_bindBuffer->bind(Parameter(GL_ELEMENT_ARRAY_BUFFER), ObjectHandle::null);
	GLuint buffers[3] = { m_rectsBuffers.vbo.handle, m_trisBuffers.vbo.handle, m_trisBuffers.ebo.handle };
	glDeleteBuffers(3, buffers);
	glBindVertexArray(0);
	GLuint arrays[2] = { m_rectsBuffers.vao, m_trisBuffers.vao };
	glDeleteVertexArrays(2, arrays);
}

void BufferedDrawer::_updateBuffer(Buffer & _buffer, u32 _count, u32 _dataSize, const void * _data)
{
	if (_buffer.offset + _dataSize >= _buffer.size) {
		_buffer.offset = 0;
		_buffer.pos = 0;
	}

	if (_buffer.data) {
		memcpy(&_buffer.data[_buffer.offset], _data, _dataSize);
	} else {
		m_bindBuffer->bind(Parameter(_buffer.type), ObjectHandle(_buffer.handle));
		void* buffer_pointer = glMapBufferRange(_buffer.type, _buffer.offset, _dataSize, GL_MAP_WRITE_BIT | GL_MAP_UNSYNCHRONIZED_BIT);
		memcpy(buffer_pointer, _data, _dataSize);
		glUnmapBuffer(_buffer.type);
	}

	_buffer.offset += _dataSize;
	_buffer.pos += _count;
}

void BufferedDrawer::_updateRectBuffer(const graphics::Context::DrawRectParameters & _params)
{
	const BuffersType type = BuffersType::rects;
	if (m_type != type) {
		glBindVertexArray(m_rectsBuffers.vao);
		m_type = type;
	}

	Buffer & buffer = m_rectsBuffers.vbo;
	const u32 dataSize = _params.verticesCount * static_cast<u32>(sizeof(RectVertex));

	if (m_glInfo.bufferStorage) {
		_updateBuffer(buffer, _params.verticesCount, dataSize, _params.vertices);
		return;
	}

	const u64 crc = CRC_Calculate(UINT64_MAX, _params.vertices, dataSize);
	auto iter = m_rectBufferOffsets.find(crc);
	if (iter != m_rectBufferOffsets.end()) {
		buffer.pos = iter->second;
		return;
	}

	const GLintptr prevOffset = buffer.offset;
	_updateBuffer(buffer, _params.verticesCount, dataSize, _params.vertices);
	if (buffer.offset < prevOffset)
		m_rectBufferOffsets.clear();

	buffer.pos = static_cast<GLint>(buffer.offset / sizeof(RectVertex));
	m_rectBufferOffsets[crc] = buffer.pos;
}


void BufferedDrawer::drawRects(const graphics::Context::DrawRectParameters & _params)
{
    if(!_params.rmgxrCopyPass&&!_params.rmgxrCpuPresentation&&(gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||_params.rmgxrRasterWorld))rmgxr::native_stereo_probe::InvalidateSourceCpuCanvas(rmgxr::cpu_canvas::Cause::DepthRect);
	rmgxr::raster_panorama::DrawScope rasterPanoramaScope(_params);
    rmgxr::native_stereo_probe::VisitedRectScope visitedRectScope(_params);
    rmgxr::native_stereo_probe::ObserveDirectRDPBackdrop();
	const RMGXRHunterDrawRoute route = rmgxr::ElementTracker::get().recordRects(_params);
	rmgxr::inspector::RouteScope routeObservation;
	if (route == RMGXR_HUNTER_DRAW_SKIP) {
		rmgxr::inspector::RouteReason(rmgxr::inspector::Reason::HunterSkip);
		return;
	}
    const bool preparationClear=_params.rmgxrSourceClear&&rmgxr::native_stereo_probe::ShouldDeferRasterClear();
    const bool sourceEpochStarted=!preparationClear&&_params.rmgxrSourceEpoch&&rmgxr::native_stereo_probe::BeginSourceEpoch();
    rmgxr::overlay::ObserveModelBackdropRect(_params);
    rmgxr::native_stereo_probe::ObserveResidentRasterRect(_params);
    rmgxr::native_stereo_probe::ObserveSplitBase(_params);
    rmgxr::overlay::ObserveRetainedMenuUi(_params,rmgxr::manual_draw::current.active);
    rmgxr::overlay::ObserveRasterTextMenu(_params,rmgxr::manual_draw::current.active);

    rmgxr::native_stereo_probe::ObserveSourceBand(_params);
    rmgxr::native_stereo_probe::EnvironmentDrawScope wrappedRasterSky(rmgxr::native_stereo_probe::ObserveWrappedRasterSky(_params,config.generalEmulation.enableInaccurateTextureCoordinates==0,{textureCache().current[0]?textureCache().current[0]->scaleS:0,textureCache().current[1]?textureCache().current[1]->scaleS:0}));

	_updateRectBuffer(_params);

	m_cachedAttribArray->enableVertexAttribArray(rectAttrib::texcoord0, _params.texrect);
	m_cachedAttribArray->enableVertexAttribArray(rectAttrib::texcoord1, _params.texrect);

	const GLint first = m_rectsBuffers.vbo.pos - _params.verticesCount;
	const auto* v=_params.vertices;
    const bool sparsePixel=!_params.texrect && _params.rmgxrBackdrop && _params.verticesCount==4 && rmgxr::overlay::SharedPixelBackdrop(v[0].x,v[0].y,v[3].x,v[3].y);
    std::array<float,4> sparseColour{};if(sparsePixel)gDPGetFillColor(sparseColour.data());
    rmgxr::sparse_sky::RasterScope sparseScope(sparsePixel, IS_GL_FUNCTION_VALID(DrawArraysInstanced), {(v[0].x+v[3].x)*.5f,(v[0].y+v[3].y)*.5f}, {std::abs(v[3].x-v[0].x),std::abs(v[3].y-v[0].y)}, sparseColour);
    std::array<rmgxr::camera::Matrix,2> primitiveRasterClip{};
    const bool primitiveRaster=rmgxr::native_stereo_probe::PrimitiveRasterDepth(_params,primitiveRasterClip);
    const rmgxr::native_stereo_probe::PrimitiveRasterScope primitiveRasterScope(primitiveRaster,primitiveRasterClip);
    const rmgxr::native_stereo_probe::ScreenAttachmentScope attachmentScope(_params);
    const rmgxr::native_stereo_probe::RasterDotCoverageScope rasterDotCoverage(_params);
	rmgxr::native_stereo_probe::DrawPair(false, RmgXrLargeNdcRect(_params), [&]() {
		glDrawArrays(GLenum(_params.mode), first, _params.verticesCount, rmgxr::sparse_sky::dispatch.instances);
	}, RmgXrIsNdcRect(_params), _params.rmgxrCopyPass, 0, _params.rmgxrHud, nullptr, _params.rmgxrBackdrop, _params.rmgxrRasterWorld, sourceEpochStarted||_params.rmgxrVeil, nullptr, _params.rmgxrSourceImageBackground, _params.rmgxrCpuPresentation||_params.rmgxrBeginFullImage, _params.rmgxrBackdrop, _params.rmgxrCpuPresentation, false, _params.rmgxrLateRasterBackdrop, true, rmgxr::mixed_reality::FullPixelRect(v[0].x,v[0].y,v[3].x,v[3].y,VI.width,VI.height),preparationClear);

	// 0.7A.5.1 safe mirror probe: the original world draw has already completed.
	// Re-issue only eligible Rect/TexRect draws into the transparent target.
	if (!rmgxr::native_stereo_probe::DirectEnabled() &&
        route == RMGXR_HUNTER_DRAW_HEADLOCKED_HUD &&
		rmgxr::ElementTracker::get().beginMirroredDraw(route)) {
		glDrawArrays(GLenum(_params.mode), first, _params.verticesCount);
		rmgxr::ElementTracker::get().endMirroredDraw();
	}
}

void BufferedDrawer::_convertFromSPVertex(bool _flatColors, u32 _count, const SPVertex * _data)
{
	if (_count > m_vertices.size())
		m_vertices.resize(_count);

	for (u32 i = 0; i < _count; ++i) {
		const SPVertex & src = _data[i];
		Vertex & dst = m_vertices[i];
		dst.x = src.x;
		dst.y = src.y;
		dst.z = src.z;
		dst.w = src.w;
		if (_flatColors) {
			dst.r = src.flat_r;
			dst.g = src.flat_g;
			dst.b = src.flat_b;
			dst.a = src.flat_a;
		} else {
			dst.r = src.r;
			dst.g = src.g;
			dst.b = src.b;
			dst.a = src.a;
		}
		dst.s = src.s;
		dst.t = src.t;
		dst.modify = src.modify;
		dst.bc0 = src.bc0;
		dst.bc1 = src.bc1;
	}
}

void BufferedDrawer::_updateTrianglesBuffers(const graphics::Context::DrawTriangleParameters & _params)
{
	const BuffersType type = BuffersType::triangles;

	if (m_type != type) {
		glBindVertexArray(m_trisBuffers.vao);
		m_type = type;
	}

	_convertFromSPVertex(_params.flatColors, _params.verticesCount, _params.vertices);
	const u32 vboDataSize = _params.verticesCount * static_cast<u32>(sizeof(Vertex));
	Buffer & vboBuffer = m_trisBuffers.vbo;
	_updateBuffer(vboBuffer, _params.verticesCount, vboDataSize, m_vertices.data());

	if (_params.elements == nullptr)
		return;

	const u32 eboDataSize = static_cast<u32>(sizeof(GLushort)) * _params.elementsCount;
	Buffer & eboBuffer = m_trisBuffers.ebo;
	_updateBuffer(eboBuffer, _params.elementsCount, eboDataSize, _params.elements);
}

void BufferedDrawer::drawTriangles(const graphics::Context::DrawTriangleParameters & _params)
{
    const rmgxr::eye_cull::Scope eyeBatch(_params);
    if(_params.vertices&&_params.verticesCount)rmgxr::overlay::BlockRasterTextMenuPrimitive();

	const RMGXRHunterDrawRoute route = rmgxr::ElementTracker::get().recordTriangles(_params);
	rmgxr::inspector::RouteScope routeObservation;
	if (route == RMGXR_HUNTER_DRAW_SKIP) {
		rmgxr::inspector::RouteReason(rmgxr::inspector::Reason::HunterSkip);
		return;
	}
    if(!rmgxr::manual_draw::current.active)rmgxr::overlay::ObserveOrthographicWorld(_params,RSP.LLE);
    const bool cpuOrthoCanvas=!rmgxr::manual_draw::current.active&&rmgxr::overlay::CpuOrthoCanvas(frameBufferList().findBuffer(gDP.colorImage.address),_params);
    rmgxr::native_stereo_probe::CpuCanvasTriangleScope cpuCanvasScope(cpuOrthoCanvas,_params.rmgxrRoute);
    rmgxr::native_stereo_probe::TrySharedPanorama(_params,RSP.LLE);
    const rmgxr::native_stereo_probe::EnvironmentDrawScope environmentScope(rmgxr::native_stereo_probe::ObserveEnvironmentMesh(_params,RSP.LLE));
    rmgxr::native_stereo_probe::ObserveCoordinateBanks(_params,RSP.LLE);
    const rmgxr::native_stereo_probe::StageObserverScope stageObserver(_params);
    const auto billboard=rmgxr::native_stereo_probe::DetectBillboard(_params);
    const rmgxr::depth_volume::Scope depthVolumeScope(rmgxr::native_stereo_probe::DepthVolumeTag(_params));
    const bool screenBatch=false;
    const auto classification=rmgxr::overlay::ClassifyTriangles(_params,RSP.LLE,[](const auto&p){return rmgxr::native_stereo_probe::PresentedBitmap(p);});
    if(auto*route=rmgxr::inspector::CurrentRoute())route->TriangleEvidence(rmgxr::overlay::TriangleFamilyName(classification.family));
    const bool rasterWorld=classification.role==rmgxr::overlay::TriangleRole::RasterWorld;
    const bool screenBgUi=classification.screenBgUi;
    const bool screenQuadUi=classification.screenQuadUi;
    const bool presentedBitmap=classification.presentedBitmap;
    const bool cameraShadeMask=classification.cameraShadeMask;
    const bool pixelSceneLayer=classification.pixelSceneLayer;
    const bool sourceImageBackground=classification.sourceImageBackground;
    const bool modifiedBackdrop=classification.modifiedBackdrop;
    const bool sharedBackdrop=classification.role==rmgxr::overlay::TriangleRole::Background;
    const bool rasterBackground=classification.role==rmgxr::overlay::TriangleRole::Background;
    const bool hudDraw=classification.role==rmgxr::overlay::TriangleRole::Hud;
    const auto& gradientBand=classification.gradientBand;
    bool screenOriginalW=false;
    const bool screenDepth=!hudDraw&&!sharedBackdrop&&!rasterWorld&&rmgxr::native_stereo_probe::ScreenDepthGeometry(_params,RSP.LLE,&screenOriginalW);
    const rmgxr::native_stereo_probe::ScreenDepthScope screenDepthScope(screenDepth,screenOriginalW);
    const bool primitiveSurface=!hudDraw&&!sharedBackdrop&&!rasterWorld&&!screenDepth&&rmgxr::native_stereo_probe::PrimitiveSurfaceGeometry(_params,RSP.LLE);
    const rmgxr::native_stereo_probe::PrimitiveSurfaceScope primitiveSurfaceScope(primitiveSurface);
    const rmgxr::native_stereo_probe::CoplanarLayerScope coplanarScope(_params,!hudDraw&&!sharedBackdrop&&!rasterWorld&&!screenDepth);
    const bool flatCanvas=rmgxr::cpu_canvas::FlatScreenVertices(_params);
    const bool decodedCanvas=screenBgUi||screenQuadUi||presentedBitmap||sourceImageBackground;
    const bool cpuRasterWriter=cpuOrthoCanvas||rmgxr::cpu_canvas::RasterTriangle(decodedCanvas,flatCanvas,hudDraw,sharedBackdrop,rasterWorld,gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate);
    const unsigned canvasFlags=unsigned(_params.rmgxrScreenSpace)|(unsigned(decodedCanvas)<<1)|(unsigned(flatCanvas)<<2)|(unsigned(hudDraw)<<3)|(unsigned(sharedBackdrop)<<4)|(unsigned(rasterWorld)<<5)|(unsigned(gDP.otherMode.depthCompare)<<6)|(unsigned(gDP.otherMode.depthUpdate)<<7)|(unsigned(_params.rmgxrRoute)<<8)|(unsigned(cpuOrthoCanvas)<<10);
    rmgxr::native_stereo_probe::ObserveCpuCanvasTriangle(_params,cpuRasterWriter,canvasFlags);


	// Only an eye-only indexed pass may need no draw at all. Defer the
	// mapped copies until the first callback, keeping the usual VAO binding,
	// attribute setup, mutable fallback and per-polygon path intact.
	const bool compatible = config.effectiveN64DepthCompare() == Config::dcCompatible;
	bool pending = !compatible && _params.rmgxrRoute == 1 && _params.elements &&
		m_type == BuffersType::triangles && m_trisBuffers.vbo.data && m_trisBuffers.ebo.data;
	if (!pending)
		_updateTrianglesBuffers(_params);

	if (isHWLightingAllowed())
		glVertexAttrib1f(triangleAttrib::numlights, GLfloat(_params.vertices[0].HWLight));

	if (!compatible) {
		if (_params.elements == nullptr) {
			rmgxr::native_stereo_probe::DrawPair(((RmgXrNativeTriangle(_params)||screenDepth)&&!sharedBackdrop), false, [&]() {
				glDrawArrays(GLenum(_params.mode), m_trisBuffers.vbo.pos - _params.verticesCount, _params.verticesCount);
			}, false, false, _params.rmgxrRoute, hudDraw, billboard.active?&billboard.transform:nullptr, rasterBackground, rasterWorld, cameraShadeMask, &gradientBand, sourceImageBackground, sourceImageBackground&&(presentedBitmap||rmgxr::overlay::FullImageBackground(_params)), modifiedBackdrop||pixelSceneLayer, presentedBitmap, rasterWorld);
			return;
		}

#ifdef OS_WINDOWS
        namespace eyes = rmgxr::native_stereo_probe::instanced;
        eyes::indexed=true;
#endif
		rmgxr::native_stereo_probe::DrawPair(((RmgXrNativeTriangle(_params)||screenDepth)&&!sharedBackdrop), false, [&]() {
			if (pending) {
				_updateTrianglesBuffers(_params);
				pending = false;
			}
#ifdef OS_WINDOWS
            if (eyes::issuing) {
                eyes::targets.draw(GLenum(_params.mode), _params.elementsCount, GL_UNSIGNED_SHORT,
                    (u16*)nullptr + m_trisBuffers.ebo.pos - _params.elementsCount, 2,
                    m_trisBuffers.vbo.pos - _params.verticesCount);
                static thread_local bool logged=false;
                if (!logged) {
                    LOG(LOG_MINIMAL,"Native stereo instanced eye drawing active");
                    logged=true;
                }
                return;
            }
#endif
			glDrawRangeElementsBaseVertex(GLenum(_params.mode), 0, _params.verticesCount - 1, _params.elementsCount, GL_UNSIGNED_SHORT,
				(u16*)nullptr + m_trisBuffers.ebo.pos - _params.elementsCount, m_trisBuffers.vbo.pos - _params.verticesCount);
		}, false, false, _params.rmgxrRoute, hudDraw, billboard.active?&billboard.transform:nullptr, rasterBackground, rasterWorld, cameraShadeMask, &gradientBand, sourceImageBackground, sourceImageBackground&&(presentedBitmap||rmgxr::overlay::FullImageBackground(_params)), modifiedBackdrop||pixelSceneLayer, presentedBitmap, rasterWorld);
#ifdef OS_WINDOWS
        eyes::indexed=false;
#endif
		return;
	}

	// Draw polygons one by one

	if (_params.elements == nullptr) {
		const GLint vboStartPos = m_trisBuffers.vbo.pos - _params.verticesCount;
		if (_params.mode != graphics::drawmode::TRIANGLES) {
			glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
			rmgxr::native_stereo_probe::DrawPair(((RmgXrNativeTriangle(_params)||screenDepth)&&!sharedBackdrop), false, [&]() {
				glDrawArrays(GLenum(_params.mode), m_trisBuffers.vbo.pos - _params.verticesCount, _params.verticesCount);
			}, false, false, _params.rmgxrRoute, hudDraw, billboard.active?&billboard.transform:nullptr, rasterBackground, rasterWorld, cameraShadeMask, &gradientBand, sourceImageBackground, sourceImageBackground&&(presentedBitmap||rmgxr::overlay::FullImageBackground(_params)), modifiedBackdrop||pixelSceneLayer, presentedBitmap, rasterWorld);
			return;
		}

		// Stereo eligibility depends on the whole immutable draw batch.
		const bool nativeBatch = GLint(_params.verticesCount) > 0 && ((RmgXrNativeTriangle(_params)||screenDepth)&&!sharedBackdrop);
		for (GLint i = 0; i < GLint(_params.verticesCount); i += 3) {
			glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
			rmgxr::native_stereo_probe::DrawPair(nativeBatch, false, [&]() {
				glDrawArrays(GLenum(_params.mode), vboStartPos + i, 3);
			}, false, false, _params.rmgxrRoute, hudDraw, billboard.active?&billboard.transform:nullptr, rasterBackground, rasterWorld, cameraShadeMask, &gradientBand, sourceImageBackground, sourceImageBackground&&(presentedBitmap||rmgxr::overlay::FullImageBackground(_params)), modifiedBackdrop||pixelSceneLayer, presentedBitmap, rasterWorld);
		}
		return;
	}

	const GLint eboStartPos = m_trisBuffers.ebo.pos - _params.elementsCount;
	const GLint vboStartPos = m_trisBuffers.vbo.pos - _params.verticesCount;
	// Stereo eligibility depends on the whole immutable draw batch.
	const bool nativeBatch = GLint(_params.elementsCount) > 0 && ((RmgXrNativeTriangle(_params)||screenDepth)&&!sharedBackdrop);
	for (GLint i = 0; i < GLint(_params.elementsCount); i += 3) {
		glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
		rmgxr::native_stereo_probe::DrawPair(nativeBatch, false, [&]() {
			glDrawRangeElementsBaseVertex(GLenum(_params.mode), i, i + 2, 3, GL_UNSIGNED_SHORT,
				(u16*)nullptr + eboStartPos + i, vboStartPos);
		}, false, false, _params.rmgxrRoute, hudDraw, billboard.active?&billboard.transform:nullptr, rasterBackground, rasterWorld, cameraShadeMask, &gradientBand, sourceImageBackground, sourceImageBackground&&(presentedBitmap||rmgxr::overlay::FullImageBackground(_params)), modifiedBackdrop||pixelSceneLayer, presentedBitmap, rasterWorld);
	}
}

void BufferedDrawer::drawLine(f32 _width, SPVertex * _vertices)
{
    if(_vertices)rmgxr::overlay::BlockRasterTextMenuPrimitive();
    rmgxr::native_stereo_probe::InvalidateSourceCpuCanvas(rmgxr::cpu_canvas::Cause::Line);
	const RMGXRHunterDrawRoute route = rmgxr::ElementTracker::get().recordLine(_width, _vertices);
	rmgxr::inspector::RouteScope routeObservation;
	if (route == RMGXR_HUNTER_DRAW_SKIP) {
		rmgxr::inspector::RouteReason(rmgxr::inspector::Reason::HunterSkip);
		return;
	}
	const BuffersType type = BuffersType::triangles;

	if (m_type != type) {
		glBindVertexArray(m_trisBuffers.vao);
		m_type = type;
	}

	_convertFromSPVertex(false, 2, _vertices);
	const GLsizeiptr vboDataSize = 2 * sizeof(Vertex);
	Buffer & vboBuffer = m_trisBuffers.vbo;
	_updateBuffer(vboBuffer, 2, vboDataSize, m_vertices.data());

	glLineWidth(_width);
	rmgxr::native_stereo_probe::DrawPair(rmgxr::line_geometry::World(_vertices, &gSP.matrix.projection[0][0]), false, [&]() {
		glDrawArrays(GL_LINES, m_trisBuffers.vbo.pos - 2, 2);
	}, false, false, unsigned(route));
}
