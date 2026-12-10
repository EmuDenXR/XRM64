#pragma once
namespace directional_intensity_fixture {
struct Vertex{float x,y,z,w,s0,t0;};
struct Row{float p[16],scale[3],centre[3];Vertex vertices[4];unsigned long long combine,mode;};
inline const Row rows[]={
{{-0.235717773f,0.0994262695f,0.997787476f,0.993362427f,-2.46385193f,0.410049438f,-0.0977478027f,-0.0973205566f,0.313415527f,3.30093384f,-0.0179290771f,-0.0178527832f,468.260223f,-728.029663f,2479.30493f,2488.26562f},{145.f,105.f,0.499023438f},{160.f,120.f,0.499023438f},{{0.f,0.f,0.f,1.f,-19.90625f,17.4375f},{523.f,0.f,0.f,1.f,63.3447266f,17.4375f},{0.f,508.f,0.f,1.f,-19.90625f,-63.4257812f},{523.f,508.f,0.f,1.f,63.3447266f,-63.4257812f}},0x3b61341f3ffdff78ULL,0x102c3f0c1841c8ULL},
};
}