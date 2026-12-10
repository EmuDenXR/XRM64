#pragma once
#include <cstdint>
namespace rmgxr::shader_family {
// Structural evidence, NOT a routing/profile rule. Texture addresses, ROM IDs,
// colors, dimensions, transforms and viewport positions never enter this key.
constexpr unsigned Schema=1;
enum class Primitive:unsigned {Triangles,Rect,TexRect,Line};
enum class Target:unsigned {Unknown,MainColor,AuxiliaryColor,Depth};
enum class Source:unsigned {Unknown,None,Texture,ColorImage,DepthImage,Mixed};
enum class Position:unsigned {Unknown,Clip,ScreenXY,ScreenXYZ,Mixed};
enum class Projection:unsigned {Unknown,Perspective,PixelOrtho};
enum class Family:unsigned {Unknown,Resolve,DepthCopy,DepthProducer,AuxiliaryProducer,ColorCopy,RasterCopy,Clear,ScreenDepth,NativeGeometry,NativeLayer,OrthoGeometry,Raster,Line};
struct Evidence {
 Primitive primitive=Primitive::Triangles;Target target=Target::Unknown;
 Source source=Source::Unknown;Position position=Position::Unknown;Projection projection=Projection::Unknown;
 std::uint64_t combiner=0,otherMode=0;std::uint32_t geometry=0;
 unsigned cycle=0;bool textured=false,shade=false,depthCompare=false,depthUpdate=false,primitiveDepth=false,internalResolve=false;
};
inline Family Classify(const Evidence&e){
 if(e.internalResolve)return Family::Resolve;
 if(e.target==Target::Unknown)return Family::Unknown;
 if(e.target==Target::Depth)return e.primitive==Primitive::TexRect&&e.cycle==2&&e.source==Source::DepthImage?Family::DepthCopy:Family::DepthProducer;
 if(e.target==Target::AuxiliaryColor)return Family::AuxiliaryProducer;
 if(e.primitive==Primitive::TexRect&&e.cycle==2){if(e.source==Source::DepthImage||e.source==Source::Mixed)return Family::Unknown;if(e.source==Source::ColorImage)return Family::ColorCopy;if(e.source==Source::Texture)return Family::RasterCopy;return Family::Unknown;}
 if(e.primitive==Primitive::Rect&&e.cycle==3)return Family::Clear;
 if(e.primitive==Primitive::Line)return Family::Line;
 if(e.primitive!=Primitive::Triangles)return Family::Raster; // texrects have no RSP lens requirement
 if((e.position==Position::ScreenXY||e.position==Position::ScreenXYZ)&&(e.depthCompare||e.depthUpdate))return Family::ScreenDepth;
 if(e.position==Position::Clip&&e.projection==Projection::Perspective)return e.depthUpdate?Family::NativeGeometry:Family::NativeLayer;
 if(e.projection==Projection::PixelOrtho)return Family::OrthoGeometry;
 return Family::Unknown;
}
inline const char*Name(Family f){switch(f){
 case Family::Resolve:return "internal-resolve";case Family::DepthCopy:return "depth-image-copy";case Family::DepthProducer:return "depth-producer";
 case Family::AuxiliaryProducer:return "auxiliary-image-producer";case Family::ColorCopy:return "color-image-copy";case Family::RasterCopy:return "raster-copy";
 case Family::Clear:return "raster-clear";case Family::ScreenDepth:return "screen-depth-geometry";case Family::NativeGeometry:return "native-depth-geometry";
 case Family::NativeLayer:return "native-layer";case Family::OrthoGeometry:return "ortho-geometry";case Family::Raster:return "raster-primitive";
 case Family::Line:return "line-primitive";default:return "unknown";}}
inline const char*Name(Source s){switch(s){case Source::None:return "none";case Source::Texture:return "texture";case Source::ColorImage:return "color-image";case Source::DepthImage:return "depth-image";case Source::Mixed:return "mixed";default:return "unknown";}}
inline const char*Name(Position p){switch(p){case Position::Clip:return "clip";case Position::ScreenXY:return "screen-xy";case Position::ScreenXYZ:return "screen-xyz";case Position::Mixed:return "mixed";default:return "unknown";}}
inline const char*Name(Target t){switch(t){case Target::MainColor:return "main-sized-color";case Target::AuxiliaryColor:return "auxiliary-color-candidate";case Target::Depth:return "depth";default:return "unknown";}}
inline std::uint64_t Key(const Evidence&e){
 std::uint64_t key=14695981039346656037ULL;
 const auto add=[&](std::uint64_t value){for(unsigned i=0;i<8;++i){key^=(value>>(i*8))&255U;key*=1099511628211ULL;}};
 add(Schema);add(unsigned(e.primitive));add(unsigned(e.target));add(unsigned(e.source));add(unsigned(e.position));add(e.primitive==Primitive::Triangles||e.primitive==Primitive::Line?unsigned(e.projection):0);add(e.combiner);add(e.otherMode);add(e.primitive==Primitive::Triangles||e.primitive==Primitive::Line?e.geometry:0);add(e.cycle);
 add(unsigned(e.textured)|(unsigned(e.shade)<<1)|(unsigned(e.depthCompare)<<2)|(unsigned(e.depthUpdate)<<3)|(unsigned(e.primitiveDepth)<<4)|(unsigned(e.internalResolve)<<5));return key;
}
}
