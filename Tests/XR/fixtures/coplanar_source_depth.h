#pragma once
#include "RMGXRCoplanarLayers.h"
#include <cassert>
#include <iostream>
inline void CheckCapturedCoplanarLayers(){using namespace rmgxr::coplanar_layers;
{
const float baseP[]{-1.19035339f,-0.261932373f,0.15512085f,0.147705078f,0.204574585f,-1.72543335f,0.132553101f,0.126205444f,-0.153137207f,-0.262359619f,-1.02975464f,-0.98046875f,-43.152359f,-98.2610016f,-277.345703f,-244.546371f};
const Point base[]{{-28.9141846f,-5.45994186f,80.6418228f,96.3075256f},{54.9795761f,27.2919369f,135.316132f,148.364487f},{-19.3431091f,10.9375343f,145.001495f,157.586823f}};
const float artP[]{-1.19035339f,-0.261932373f,0.155502319f,0.147705078f,0.204574585f,-1.72543335f,0.132888794f,0.126205444f,-0.153137207f,-0.262359619f,-1.0322876f,-0.98046875f,-43.152359f,-98.2610016f,-279.028992f,-244.546371f};
const Point art[]{{9.45862198f,15.8460999f,134.017654f,147.766266f},{-31.599884f,7.26866913f,141.485931f,154.859955f},{-31.9061584f,6.74394989f,139.421356f,152.899017f}};
History h;assert(!h.Observe(1,1,baseP,1,base,3));assert(h.Observe(1,1,artP,2,art,3));
h.Reset();h.Observe(1,1,baseP,1,base,3);assert(!h.Observe(2,1,artP,2,art,3));
h.Reset();h.Observe(1,1,baseP,1,base,3);assert(!h.Observe(1,2,artP,2,art,3));
h.Reset();h.Observe(1,1,baseP,1,base,3);assert(!h.Observe(1,1,artP,1,art,3));
h.Reset();h.Observe(1,1,baseP,1,base,3);assert(!h.Observe(1,1,baseP,2,base,3));
Point moved[3];std::copy_n(art,3,moved);for(auto&v:moved)v.z+=v.w*.05f;h.Reset();h.Observe(1,1,baseP,1,base,3);assert(!h.Observe(1,1,artP,2,moved,3));
Point bad[3];std::copy_n(art,3,bad);bad[0].w=0;h.Reset();h.Observe(1,1,baseP,1,base,3);assert(!h.Observe(1,1,artP,2,bad,3));
}
{
const float baseP[]{1.04821777f,0.208084106f,0.520523071f,0.495605469f,0.00386047363f,-1.71896362f,0.237182617f,0.225814819f,-0.620895386f,0.340774536f,0.880783081f,0.838623047f,-45.6396942f,-13.881134f,37.0331573f,54.7814178f};
const Point base[]{{-20.0955391f,34.0871277f,58.0975113f,74.8377533f},{42.7577553f,75.3781815f,90.6125031f,105.796471f},{-22.7558556f,62.3729324f,58.0798111f,74.8211288f}};
const float artP[]{1.04821777f,0.208084106f,0.52180481f,0.495605469f,0.00386047363f,-1.71896362f,0.237762451f,0.225814819f,-0.620895386f,0.340774536f,0.882949829f,0.838623047f,-45.6396942f,-13.881134f,36.1222839f,54.7814178f};
const Point art[]{{-18.5232086f,34.3992462f,58.0212784f,75.5811615f},{41.1854286f,75.0660629f,89.0509796f,105.053062f},{-21.1835289f,62.685051f,58.0035934f,75.564537f}};
History h;assert(!h.Observe(1,1,baseP,1,base,3));assert(h.Observe(1,1,artP,2,art,3));
h.Reset();h.Observe(1,1,baseP,1,base,3);assert(!h.Observe(2,1,artP,2,art,3));
h.Reset();h.Observe(1,1,baseP,1,base,3);assert(!h.Observe(1,2,artP,2,art,3));
h.Reset();h.Observe(1,1,baseP,1,base,3);assert(!h.Observe(1,1,artP,1,art,3));
h.Reset();h.Observe(1,1,baseP,1,base,3);assert(!h.Observe(1,1,baseP,2,base,3));
Point moved[3];std::copy_n(art,3,moved);for(auto&v:moved)v.z+=v.w*.05f;h.Reset();h.Observe(1,1,baseP,1,base,3);assert(!h.Observe(1,1,artP,2,moved,3));
Point bad[3];std::copy_n(art,3,bad);bad[0].w=0;h.Reset();h.Observe(1,1,baseP,1,base,3);assert(!h.Observe(1,1,artP,2,bad,3));
}
{
const float baseP[]{0.242935181f,-0.38772583f,-1.00309753f,-0.955078125f,-0.00296020508f,-1.72026062f,0.234863281f,0.223617554f,1.19363403f,0.0740966797f,0.204620361f,0.194824219f,60.1865845f,-85.794754f,-148.753601f,-122.110703f};
const Point base[]{{3.59592438f,-15.6187229f,3.31529236f,22.6785126f},{-30.2380524f,7.45638084f,62.8116951f,79.326767f},{-15.0546036f,-16.7764835f,0.118099213f,19.6343842f}};
const float artP[]{0.242935181f,-0.38772583f,-1.0055542f,-0.955078125f,-0.00296020508f,-1.72026062f,0.235443115f,0.223617554f,1.19363403f,0.0740966797f,0.205108643f,0.194824219f,60.1865845f,-85.794754f,-150.120972f,-122.110703f};
const Point art[]{{2.78762054f,-21.1319695f,-12.0223656f,9.05555725f},{-3.25192261f,-7.53453636f,23.268013f,42.5744781f},{-5.63919067f,-7.68272972f,22.8577957f,42.1848297f}};
History h;assert(!h.Observe(1,1,baseP,1,base,3));assert(h.Observe(1,1,artP,2,art,3));
h.Reset();h.Observe(1,1,baseP,1,base,3);assert(!h.Observe(2,1,artP,2,art,3));
h.Reset();h.Observe(1,1,baseP,1,base,3);assert(!h.Observe(1,2,artP,2,art,3));
h.Reset();h.Observe(1,1,baseP,1,base,3);assert(!h.Observe(1,1,artP,1,art,3));
h.Reset();h.Observe(1,1,baseP,1,base,3);assert(!h.Observe(1,1,baseP,2,base,3));
Point moved[3];std::copy_n(art,3,moved);for(auto&v:moved)v.z+=v.w*.05f;h.Reset();h.Observe(1,1,baseP,1,base,3);assert(!h.Observe(1,1,artP,2,moved,3));
Point bad[3];std::copy_n(art,3,bad);bad[0].w=0;h.Reset();h.Observe(1,1,baseP,1,base,3);assert(!h.Observe(1,1,artP,2,bad,3));
}
// Captured1.14E failure: source Y translation differs by one float ULP.
{
const float baseP[]{-1.2064209f,-0.0542755127f,-0.133331299f,-0.126953125f,0.00117492676f,-1.71768188f,0.241287231f,0.229721069f,0.158782959f,-0.401947021f,-1.0123291f,-0.963867188f,104.762192f,-176.339584f,-372.833649f,-335.462799f};
const Point base[]{{2.62402344f,-4.0058136f,32.7587318f,50.7131386f},{75.4640198f,12.8562317f,55.8908539f,72.7382431f},{0.138122559f,9.46739197f,47.5659828f,64.8116074f}};
const float artP[]{-1.2064209f,-0.0542755127f,-0.133651733f,-0.126953125f,0.00117492676f,-1.71768188f,0.241867065f,0.229721069f,0.158782959f,-0.401947021f,-1.01481628f,-0.963867188f,104.762192f,-176.3396f,-374.751587f,-335.462799f};
const Point art[]{{21.079792f,34.7350998f,58.0445786f,75.6046448f},{70.9908066f,65.5332184f,64.1199646f,81.3755417f},{20.3965302f,63.2570343f,58.514946f,76.051445f},{70.9908066f,65.5332184f,64.1199646f,81.3755417f},{21.079792f,34.7350998f,58.0445786f,75.6046448f},{71.6740723f,37.0112801f,63.6495972f,80.9287415f},{22.9093113f,10.4918442f,49.2039719f,67.2078476f},{71.6740723f,37.0112801f,63.6495972f,80.9287415f},{21.079792f,34.7350998f,58.0445786f,75.6046448f},{71.6740723f,37.0112801f,63.6495972f,80.9287415f},{22.9093113f,10.4918442f,49.2039719f,67.2078476f},{73.5035858f,12.7680225f,54.8089905f,72.5319443f},{25.3952141f,-2.98137283f,34.3602829f,53.1093826f},{73.5035858f,12.7680225f,54.8089905f,72.5319443f},{22.9093113f,10.4918442f,49.2039719f,67.2078476f},{73.5035858f,12.7680225f,54.8089905f,72.5319443f},{25.3952141f,-2.98137283f,34.3602829f,53.1093826f},{75.9894867f,-0.705188751f,39.9653015f,58.4334793f}};
assert(std::abs(baseP[13]-artP[13])>1e-5f);History h;assert(!h.Observe(1,1,baseP,1,base,unsigned(std::size(base))));assert(h.Observe(1,1,artP,2,art,unsigned(std::size(art))));
float movedCamera[16];std::copy_n(artP,16,movedCamera);movedCamera[13]+=.01f;h.Reset();h.Observe(1,1,baseP,1,base,unsigned(std::size(base)));assert(!h.Observe(1,1,movedCamera,2,art,unsigned(std::size(art))));
}
std::cout<<"Captured source Z-bank overlays: four camera poses; frame/target/material/equal-Z negatives PASS\n";}