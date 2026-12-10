#include "RMGXRCameraOriginImage.h"
#include <cassert>
#include <iostream>
namespace c=rmgxr::camera;namespace image=rmgxr::camera_origin_image;
int main(){
float p[]={4.69828606f,-2.52427411f,-0.647471786f,-0.647155762f,0.f,8.10828209f,-0.403135598f,-0.402938843f,-4.69828606f,-2.52427411f,-0.647471786f,-0.647155762f,0.f,0.f,79.9357681f,81.8962708f};float m[]={0.0999908447f,0.f,0.f,0.f,0.f,0.0999908447f,0.f,0.f,0.f,0.f,0.0999908447f,0.f,0.f,0.f,0.f,1.f};
float scale[]={160,120,.499023438f},trans[]={160,120,.499023438f};
rmgxr::screen_depth::Scene scene;scene.valid=true;scene.frame=10;scene.color=1024;assert(c::InverseCameraProjection(p,scene.inverse,true));
scene.clip[0]={0.00134391f,3.75436e-05f,-5.32271e-05f,-5.32165e-05f,-4.97595e-05f,0.000933976f,-4.01087e-05f,-4.01007e-05f,-0.00638433f,0.000653586f,0.0570583f,0.00706427f,0.00911611f,0.00158353f,-0.0470967f,0.0029198f};
scene.clip[1]={0.00136972f,3.75436e-05f,-5.32271e-05f,-5.32165e-05f,-3.03097e-05f,0.000933976f,-4.01087e-05f,-4.01007e-05f,0.018614f,0.000653586f,0.0570583f,0.00706427f,-0.0207387f,0.00158353f,-0.0470967f,0.0029198f};
image::Run run;std::array<c::Matrix,2>out{};
assert(!run.Route(10,1024,320,240,1,p,m,scale,trans,scene,{124,142,196,163},out));
assert(run.Route(10,1024,320,240,1,p,m,scale,trans,scene,{124,91,196,142},out));
assert(run.Route(10,1024,320,240,1,p,m,scale,trans,scene,{124,142,196,163},out));
assert(run.Route(10,1024,320,240,1,p,m,scale,trans,scene,{127,96,187,158},out));
// Compare every raster corner to the original source-clip plane at model origin.
for(unsigned e=0;e<2;++e)for(float x:{124.f,196.f})for(float y:{91.f,163.f})for(unsigned row=0;row<4;++row){
 const float z=p[14]/p[15],nx=x/160-1,ny=1-y/120;
 const float actual=out[e][row]*x+out[e][4+row]*y+out[e][12+row];
 const float expected=scene.clip[e][row]*nx+scene.clip[e][4+row]*ny+scene.clip[e][8+row]*z+scene.clip[e][12+row];
 assert(std::abs(actual-expected)<.00001f);
}
assert(!run.Route(11,1024,320,240,1,p,m,scale,trans,scene,{124,91,196,142},out));
assert(!run.Route(10,2048,320,240,1,p,m,scale,trans,scene,{124,91,196,142},out));
m[12]=1;assert(!run.Route(10,1024,320,240,1,p,m,scale,trans,scene,{124,91,196,142},out));m[12]=0;
m[1]=.01f;assert(!run.Route(10,1024,320,240,1,p,m,scale,trans,scene,{124,91,196,142},out));m[1]=0;
assert(!run.Route(10,1024,320,240,1,p,m,scale,trans,scene,{5,5,50,50},out));
assert(!run.Route(10,1024,320,240,1,p,m,scale,trans,scene,{0,0,320,240},out));
run.Reset();assert(!run.Route(10,1024,320,240,1,p,m,scale,trans,scene,{124,142,196,163},out));
std::cout<<"Camera-origin image PASS: captured scene lens/model/three source rects/two eye clip matrices, all-corner pixel placement and exact model-origin depth; frame/target/model/camera/seed/size guards\n";
}
