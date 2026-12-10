#include <algorithm>
#include <cmath>
#include <Config.h>
#include <RMGXRElementTracker.h>
#include "GLFunctions.h"
#include "RMGXRNativeStereoProbe.h"
#include "RMGXRTriangleClassification.h"
#include "RMGXRLineGeometry.h"
#include "opengl_Attributes.h"
#include "opengl_CachedFunctions.h"
#include "opengl_UnbufferedDrawer.h"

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
UnbufferedDrawer::UnbufferedDrawer(const GLInfo & _glinfo, CachedVertexAttribArray * _cachedAttribArray)
: m_glInfo(_glinfo)
, m_cachedAttribArray(_cachedAttribArray)
, m_useCoverage(_glinfo.coverage)
{
	m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::position, false);
	m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::color, false);
	m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::texcoord, false);
	m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::numlights, false);
	m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::modify, false);

	m_cachedAttribArray->enableVertexAttribArray(rectAttrib::position, false);
	m_cachedAttribArray->enableVertexAttribArray(rectAttrib::texcoord0, false);
	m_cachedAttribArray->enableVertexAttribArray(rectAttrib::texcoord1, false);

	if (m_useCoverage) {
		m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::barycoords, false);
		m_cachedAttribArray->enableVertexAttribArray(rectAttrib::barycoords, false);
	}

	m_attribsData.fill(nullptr);
}

UnbufferedDrawer::~UnbufferedDrawer()
{
}

bool UnbufferedDrawer::_updateAttribPointer(u32 _index, const void * _ptr)
{
	if (m_attribsData[_index] == _ptr)
		return false;

	m_attribsData[_index] = _ptr;
	return true;
}

void UnbufferedDrawer::drawTriangles(const graphics::Context::DrawTriangleParameters & _params)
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


	{
		m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::position, true);
		const void * ptr = &_params.vertices->x;
		if (_updateAttribPointer(triangleAttrib::position, ptr))
			glVertexAttribPointer(triangleAttrib::position, 4, GL_FLOAT, GL_FALSE, sizeof(SPVertex), ptr);
	}

	if (_params.combiner->usesShade()) {
		m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::color, true);
		const void * ptr = _params.flatColors ? &_params.vertices->flat_r : &_params.vertices->r;
		if (_updateAttribPointer(triangleAttrib::color, ptr))
			glVertexAttribPointer(triangleAttrib::color, 4, GL_FLOAT, GL_FALSE, sizeof(SPVertex), ptr);
	}
	else
		m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::color, false);

	if (_params.combiner->usesTexture()) {
		m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::texcoord, true);
		const void * ptr = &_params.vertices->s;
		if (_updateAttribPointer(triangleAttrib::texcoord, ptr))
			glVertexAttribPointer(triangleAttrib::texcoord, 2, GL_FLOAT, GL_FALSE, sizeof(SPVertex), ptr);
	} else
		m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::texcoord, false);

	{
		m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::modify, true);
		const void * ptr = &_params.vertices->modify;
		if (_updateAttribPointer(triangleAttrib::modify, ptr))
			glVertexAttribPointer(triangleAttrib::modify, 4, GL_BYTE, GL_FALSE, sizeof(SPVertex), ptr);
	}

	if (m_useCoverage) {
		m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::barycoords, true);
		const void * ptr = &_params.vertices->bc0;
		if (_updateAttribPointer(triangleAttrib::barycoords, ptr))
			glVertexAttribPointer(triangleAttrib::barycoords, 2, GL_FLOAT, GL_FALSE, sizeof(SPVertex), ptr);
	}

	if (isHWLightingAllowed())
		glVertexAttrib1f(triangleAttrib::numlights, GLfloat(_params.vertices[0].HWLight));

	m_cachedAttribArray->enableVertexAttribArray(rectAttrib::position, false);
	m_cachedAttribArray->enableVertexAttribArray(rectAttrib::texcoord0, false);
	m_cachedAttribArray->enableVertexAttribArray(rectAttrib::texcoord1, false);
	if (m_useCoverage)
		m_cachedAttribArray->enableVertexAttribArray(rectAttrib::barycoords, false);

	if (config.effectiveN64DepthCompare() != Config::dcCompatible) {
		if (_params.elements == nullptr) {
			rmgxr::native_stereo_probe::DrawPair(((RmgXrNativeTriangle(_params)||screenDepth)&&!sharedBackdrop), false, [&]() {
				glDrawArrays(GLenum(_params.mode), 0, _params.verticesCount);
			}, false, false, _params.rmgxrRoute, hudDraw, billboard.active?&billboard.transform:nullptr, rasterBackground, rasterWorld, cameraShadeMask, &gradientBand, sourceImageBackground, sourceImageBackground&&(presentedBitmap||rmgxr::overlay::FullImageBackground(_params)), modifiedBackdrop||pixelSceneLayer, presentedBitmap, rasterWorld);
			return;
		}

		rmgxr::native_stereo_probe::DrawPair(((RmgXrNativeTriangle(_params)||screenDepth)&&!sharedBackdrop), false, [&]() {
			glDrawElements(GLenum(_params.mode), _params.elementsCount, GL_UNSIGNED_SHORT, _params.elements);
		}, false, false, _params.rmgxrRoute, hudDraw, billboard.active?&billboard.transform:nullptr, rasterBackground, rasterWorld, cameraShadeMask, &gradientBand, sourceImageBackground, sourceImageBackground&&(presentedBitmap||rmgxr::overlay::FullImageBackground(_params)), modifiedBackdrop||pixelSceneLayer, presentedBitmap, rasterWorld);
		return;
	}

	// Draw polygons one by one

	if (_params.elements == nullptr) {
		if (_params.mode != graphics::drawmode::TRIANGLES) {
			glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
			rmgxr::native_stereo_probe::DrawPair(((RmgXrNativeTriangle(_params)||screenDepth)&&!sharedBackdrop), false, [&]() {
				glDrawArrays(GLenum(_params.mode), 0, _params.verticesCount);
			}, false, false, _params.rmgxrRoute, hudDraw, billboard.active?&billboard.transform:nullptr, rasterBackground, rasterWorld, cameraShadeMask, &gradientBand, sourceImageBackground, sourceImageBackground&&(presentedBitmap||rmgxr::overlay::FullImageBackground(_params)), modifiedBackdrop||pixelSceneLayer, presentedBitmap, rasterWorld);
			return;
		}

		// Stereo eligibility depends on the whole immutable draw batch.
		const bool nativeBatch = GLint(_params.verticesCount) > 0 && ((RmgXrNativeTriangle(_params)||screenDepth)&&!sharedBackdrop);
		for (GLint i = 0; i < GLint(_params.verticesCount); i += 3) {
			glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
			rmgxr::native_stereo_probe::DrawPair(nativeBatch, false, [&]() {
				glDrawArrays(GLenum(_params.mode), i, 3);
			}, false, false, _params.rmgxrRoute, hudDraw, billboard.active?&billboard.transform:nullptr, rasterBackground, rasterWorld, cameraShadeMask, &gradientBand, sourceImageBackground, sourceImageBackground&&(presentedBitmap||rmgxr::overlay::FullImageBackground(_params)), modifiedBackdrop||pixelSceneLayer, presentedBitmap, rasterWorld);
		}
		return;
	}

	// Stereo eligibility depends on the whole immutable draw batch.
	const bool nativeBatch = GLint(_params.elementsCount) > 0 && ((RmgXrNativeTriangle(_params)||screenDepth)&&!sharedBackdrop);
	for (GLint i = 0; i < GLint(_params.elementsCount); i += 3) {
		glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
		rmgxr::native_stereo_probe::DrawPair(nativeBatch, false, [&]() {
			glDrawElements(GLenum(_params.mode), 3, GL_UNSIGNED_BYTE, (u8*)_params.elements + i);
		}, false, false, _params.rmgxrRoute, hudDraw, billboard.active?&billboard.transform:nullptr, rasterBackground, rasterWorld, cameraShadeMask, &gradientBand, sourceImageBackground, sourceImageBackground&&(presentedBitmap||rmgxr::overlay::FullImageBackground(_params)), modifiedBackdrop||pixelSceneLayer, presentedBitmap, rasterWorld);
	}
}

void UnbufferedDrawer::drawRects(const graphics::Context::DrawRectParameters & _params)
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
    const bool sourceEpochStarted=_params.rmgxrSourceEpoch&&rmgxr::native_stereo_probe::BeginSourceEpoch();
    rmgxr::overlay::ObserveModelBackdropRect(_params);
    rmgxr::native_stereo_probe::ObserveResidentRasterRect(_params);
    rmgxr::native_stereo_probe::ObserveSplitBase(_params);
    rmgxr::overlay::ObserveRetainedMenuUi(_params,rmgxr::manual_draw::current.active);

    rmgxr::native_stereo_probe::ObserveSourceBand(_params);
    rmgxr::native_stereo_probe::EnvironmentDrawScope wrappedRasterSky(rmgxr::native_stereo_probe::ObserveWrappedRasterSky(_params,config.generalEmulation.enableInaccurateTextureCoordinates==0,{textureCache().current[0]?textureCache().current[0]->scaleS:0,textureCache().current[1]?textureCache().current[1]->scaleS:0}));

	{
		m_cachedAttribArray->enableVertexAttribArray(rectAttrib::position, true);
		const void * ptr = &_params.vertices->x;
		if (_updateAttribPointer(rectAttrib::position, ptr))
			glVertexAttribPointer(rectAttrib::position, 4, GL_FLOAT, GL_FALSE, sizeof(RectVertex), ptr);
	}

	if (_params.texrect && _params.combiner->usesTile(0)) {
		m_cachedAttribArray->enableVertexAttribArray(rectAttrib::texcoord0, true);
		const void * ptr = &_params.vertices->s0;
		if (_updateAttribPointer(rectAttrib::texcoord0, ptr))
			glVertexAttribPointer(rectAttrib::texcoord0, 2, GL_FLOAT, GL_FALSE, sizeof(RectVertex), ptr);
	} else
		m_cachedAttribArray->enableVertexAttribArray(rectAttrib::texcoord0, false);

	if (_params.texrect && _params.combiner->usesTile(1)) {
		m_cachedAttribArray->enableVertexAttribArray(rectAttrib::texcoord1, true);
		const void * ptr = &_params.vertices->s1;
		if (_updateAttribPointer(rectAttrib::texcoord1, ptr))
			glVertexAttribPointer(rectAttrib::texcoord1, 2, GL_FLOAT, GL_FALSE, sizeof(RectVertex), ptr);
	} else
		m_cachedAttribArray->enableVertexAttribArray(rectAttrib::texcoord1, false);

	if (m_useCoverage) {
		m_cachedAttribArray->enableVertexAttribArray(rectAttrib::barycoords, true);
		const void * ptr = &_params.vertices->bc0;
		if (_updateAttribPointer(rectAttrib::barycoords, ptr))
			glVertexAttribPointer(rectAttrib::barycoords, 2, GL_FLOAT, GL_FALSE, sizeof(RectVertex), ptr);
	}

	m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::position, false);
	m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::color, false);
	m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::texcoord, false);
	m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::modify, false);
	if (m_useCoverage)
		m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::barycoords, false);

	const auto* v=_params.vertices;
    const bool sparsePixel=!_params.texrect && _params.rmgxrBackdrop && _params.verticesCount==4 && rmgxr::overlay::SharedPixelBackdrop(v[0].x,v[0].y,v[3].x,v[3].y);
    std::array<float,4> sparseColour{};if(sparsePixel)gDPGetFillColor(sparseColour.data());
    rmgxr::sparse_sky::RasterScope sparseScope(sparsePixel, IS_GL_FUNCTION_VALID(DrawArraysInstanced), {(v[0].x+v[3].x)*.5f,(v[0].y+v[3].y)*.5f}, {std::abs(v[3].x-v[0].x),std::abs(v[3].y-v[0].y)}, sparseColour);
    const rmgxr::native_stereo_probe::ScreenAttachmentScope attachmentScope(_params);
    const rmgxr::native_stereo_probe::RasterDotCoverageScope rasterDotCoverage(_params);
	rmgxr::native_stereo_probe::DrawPair(false, RmgXrLargeNdcRect(_params), [&]() {
		glDrawArrays(GLenum(_params.mode), 0, _params.verticesCount, rmgxr::sparse_sky::dispatch.instances);
	}, RmgXrIsNdcRect(_params), _params.rmgxrCopyPass, 0, _params.rmgxrHud, nullptr, _params.rmgxrBackdrop, _params.rmgxrRasterWorld, sourceEpochStarted||_params.rmgxrVeil, nullptr, _params.rmgxrSourceImageBackground, _params.rmgxrCpuPresentation||_params.rmgxrBeginFullImage, _params.rmgxrBackdrop, _params.rmgxrCpuPresentation, false, _params.rmgxrLateRasterBackdrop, true, rmgxr::mixed_reality::FullPixelRect(v[0].x,v[0].y,v[3].x,v[3].y,VI.width,VI.height));

	// Mirror after the normal draw. This avoids changing GLideN64's render
	// target while it is producing the game frame.
	if (!rmgxr::native_stereo_probe::DirectEnabled() &&
        route == RMGXR_HUNTER_DRAW_HEADLOCKED_HUD &&
		rmgxr::ElementTracker::get().beginMirroredDraw(route)) {
		glDrawArrays(GLenum(_params.mode), 0, _params.verticesCount);
		rmgxr::ElementTracker::get().endMirroredDraw();
	}
}

void UnbufferedDrawer::drawLine(f32 _width, SPVertex * _vertices)
{
    if(_vertices)rmgxr::overlay::BlockRasterTextMenuPrimitive();
    rmgxr::native_stereo_probe::InvalidateSourceCpuCanvas(rmgxr::cpu_canvas::Cause::Line);
	const RMGXRHunterDrawRoute route = rmgxr::ElementTracker::get().recordLine(_width, _vertices);
	rmgxr::inspector::RouteScope routeObservation;
	if (route == RMGXR_HUNTER_DRAW_SKIP) {
		rmgxr::inspector::RouteReason(rmgxr::inspector::Reason::HunterSkip);
		return;
	}
	{
		m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::position, true);
		const void * ptr = &_vertices->x;
		if (_updateAttribPointer(triangleAttrib::position, ptr))
			glVertexAttribPointer(triangleAttrib::position, 4, GL_FLOAT, GL_FALSE, sizeof(SPVertex), ptr);
	}

	{
		m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::color, true);
		const void * ptr = &_vertices->r;
		if (_updateAttribPointer(triangleAttrib::color, ptr))
			glVertexAttribPointer(triangleAttrib::color, 4, GL_FLOAT, GL_FALSE, sizeof(SPVertex), ptr);
	}

	m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::texcoord, false);
	m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::modify, false);

	if (m_useCoverage) {
		m_cachedAttribArray->enableVertexAttribArray(triangleAttrib::barycoords, false);
		m_cachedAttribArray->enableVertexAttribArray(rectAttrib::barycoords, false);
	}

	m_cachedAttribArray->enableVertexAttribArray(rectAttrib::position, false);
	m_cachedAttribArray->enableVertexAttribArray(rectAttrib::texcoord0, false);
	m_cachedAttribArray->enableVertexAttribArray(rectAttrib::texcoord1, false);

	glLineWidth(_width);
	rmgxr::native_stereo_probe::DrawPair(rmgxr::line_geometry::World(_vertices, &gSP.matrix.projection[0][0]), false, [&]() {
		glDrawArrays(GL_LINES, 0, 2);
	}, false, false, unsigned(route));
}
