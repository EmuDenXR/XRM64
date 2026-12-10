#pragma once
namespace XR {
class LiveSessionSettings {
    bool loaded=false;
public:
    void Reset(){loaded=false;}
    bool Begin(bool initialBoot){const bool load=initialBoot||!loaded;loaded=true;return load;}
};
}
