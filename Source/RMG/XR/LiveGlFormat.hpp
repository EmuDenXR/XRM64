#pragma once
#include <QSurfaceFormat>
namespace XR {
inline QSurfaceFormat LiveGlFormat(QSurfaceFormat format){
    // Create the shareable desktop context before any game shaders are built.
    // This prepares live VR without creating an OpenXR instance or session.
    format.setRenderableType(QSurfaceFormat::OpenGL);
    format.setProfile(QSurfaceFormat::CompatibilityProfile);
    format.setVersion(4,5);
    return format;
}
}
