#include "RMGXRTrackerStorage.h"
#include <unordered_map>
#include <cstdint>
#include <cassert>

static void verifyTrackerStorage()
{
    using namespace rmgxr::tracker_storage;
    Addresses addresses;
    assert(addresses.size() == 0);
    for (unsigned i = 0; i < 300; ++i) {
        addresses.insert(i);
        addresses.insert(i);
        assert(addresses.size() == i + 1);
    }
    addresses.insert(0xffffffffu);
    addresses.insert(0);
    assert(addresses.size() == 301);
    struct Global { std::size_t frameSlot = 0; unsigned sum = 0; };
    struct Frame { unsigned draws = 0; };
    FrameRecords<Global, Frame> frames;
    std::unordered_map<unsigned, Global> elements;
    for (unsigned frame = 0; frame < 10; ++frame) {
        unsigned initializations = 0;
        const unsigned count = (frame + 1) * 321;
        const auto init = [&](Frame& current) {
            assert(current.draws == 0);
            ++initializations;
        };
        for (unsigned i = 0; i < count; ++i) {
            ++frames.get(elements[count - i - 1], init).draws;
        }
        for (unsigned i = 0; i < count; ++i)
            ++frames.get(elements[i], init).draws;
        assert(initializations == count);
        for (const auto& slot : frames) {
            assert(slot.value.draws == 2);
            slot.owner->sum += slot.value.draws;
        }
        frames.clear();
        assert(frames.empty());
    }
    for (unsigned i = 0; i < 3210; ++i) assert(elements.at(i).sum == (10 - i / 321) * 2);
}

#include "RMGXRShaderFamily.h"
#include <cassert>
#include <iostream>
#include <set>
using namespace rmgxr::shader_family;
int main(){
 verifyTrackerStorage();
 Evidence f;f.target=Target::MainColor;f.primitive=Primitive::TexRect;f.source=Source::Texture;f.position=Position::ScreenXY;f.cycle=2;f.textured=true;f.combiner=0x3dfffffffffcf279ULL;f.otherMode=0xa0acff00000001ULL;
 assert(Classify(f)==Family::RasterCopy);const auto key=Key(f);
 auto resized=f;assert(Key(resized)==key); // No address/ROM/texture/image extent exists in Evidence.
 auto depth=f;depth.target=Target::Depth;depth.source=Source::DepthImage;assert(Classify(depth)==Family::DepthCopy&&Key(depth)!=key);
 auto cached=f;cached.source=Source::ColorImage;assert(Classify(cached)==Family::ColorCopy&&Key(cached)!=key);
 auto mixed=cached;mixed.source=Source::Mixed;assert(Classify(mixed)==Family::Unknown&&Key(mixed)!=Key(cached));
 auto resolve=f;resolve.internalResolve=true;assert(Classify(resolve)==Family::Resolve);
 auto aux=f;aux.target=Target::AuxiliaryColor;assert(Classify(aux)==Family::AuxiliaryProducer);
 auto world=f;world.primitive=Primitive::Triangles;world.position=Position::Clip;world.projection=Projection::Perspective;world.cycle=0;world.depthCompare=world.depthUpdate=true;
 assert(Classify(world)==Family::NativeGeometry);auto screen=world;screen.position=Position::ScreenXY;assert(Classify(screen)==Family::ScreenDepth&&Key(screen)!=Key(world));
 world.depthUpdate=false;assert(Classify(world)==Family::NativeLayer);world.projection=Projection::Unknown;assert(Classify(world)==Family::Unknown);
 auto raster=f;raster.cycle=0;const auto rasterKey=Key(raster);for(auto lens:{Projection::Unknown,Projection::PixelOrtho,Projection::Perspective}){raster.projection=lens;assert(Classify(raster)==Family::Raster&&Key(raster)==rasterKey);raster.geometry^=0x10000;assert(Key(raster)==rasterKey);}
 auto unknown=f;unknown.target=Target::Unknown;assert(Classify(unknown)==Family::Unknown);
 // A material/phase observation is not authority to change a different draw.
 auto changed=f;changed.combiner^=1;assert(Key(changed)!=key);changed=f;changed.otherMode^=4;assert(Key(changed)!=key);
 std::set<std::uint64_t>keys;for(auto source:{Source::Unknown,Source::None,Source::Texture,Source::ColorImage,Source::DepthImage,Source::Mixed})for(auto target:{Target::Unknown,Target::MainColor,Target::AuxiliaryColor,Target::Depth})for(auto position:{Position::Unknown,Position::Clip,Position::ScreenXY,Position::ScreenXYZ,Position::Mixed}){auto e=f;e.source=source;e.target=target;e.position=position;assert(keys.insert(Key(e)).second);}
 std::cout<<"Shader family PASS: 120 structural combinations, stable versioned keys, producer/consumer/modified-depth distinctions, texrect projection independence; no ROM/material inheritance or routing authority\n";
}
