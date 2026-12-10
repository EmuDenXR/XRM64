#include "RMGXRModelBackdrop.h"
#include <cassert>
#include <iostream>
struct Vertex{float x,y,z,w;unsigned modify=0;};
struct Params{Vertex*vertices;unsigned verticesCount=3,elementsCount=0,elementsType=0;void*elements=nullptr;};
int main(){
 rmgxr::model_backdrop::Pending p;std::array<float,4>r{160,80,480,400};
 assert(!p.Observe(7,640,480,r,false,true));assert(!p.Observe(7,640,480,r,true,false));assert(!p.Observe(8,640,480,r,false,true));assert(p.Observe(7,640,480,r,false,true));
 const float lens[]{2.36107969f,0,0,0,0,2.41419983f,0,0,0,0,-.984115303f,-.977996826f,0,0,-1.88766479f,37.9999847f};
 float scale[]{75,75,.499023438f},trans[]{320,240,.499023438f};Vertex vertices[]{{4,-.4f,-5,35},{8,.1f,-3,37},{-8,5,2,42}};Params v{vertices};std::array<rmgxr::camera::Matrix,2>native{},out{};for(auto&m:native)m[0]=m[5]=m[10]=m[15]=1;native[1][12]=.2f;
 assert(p.Plane(7,lens,scale,trans,v,native,out));
 for(unsigned e=0;e<2;++e)for(float x:{160.f,480.f})for(float y:{80.f,400.f}){
  const float actualX=out[e][0]*x+out[e][4]*y+out[e][12],actualY=out[e][1]*x+out[e][5]*y+out[e][13];
  assert(std::abs(actualX-((x-320)/75+e*.2f))<1e-5f);assert(std::abs(actualY-(240-y)/75)<1e-5f);
 }
 assert(!p.Plane(8,lens,scale,trans,v,native,out));float ordinary[16]{};std::copy(lens,lens+16,ordinary);ordinary[15]=0;assert(!p.Plane(7,ordinary,scale,trans,v,native,out));vertices[0].modify=1;assert(!p.Plane(7,lens,scale,trans,v,native,out));p.Reset();assert(!p.armed);
 Vertex hidden[]{{-123,159,-201,0},{123,159,-201,0},{0,-130,-201,0}};Params hiddenParams{hidden};
 assert(rmgxr::model_backdrop::EmptyProjectiveLayer(hiddenParams));hidden[0].w=1;assert(!rmgxr::model_backdrop::EmptyProjectiveLayer(hiddenParams));hidden[0].w=0;hidden[1].z=0;assert(!rmgxr::model_backdrop::EmptyProjectiveLayer(hiddenParams));hidden[1].z=-201;hidden[2].modify=1;assert(!rmgxr::model_backdrop::EmptyProjectiveLayer(hiddenParams));
 for(auto r:{std::array<float,4>{0,120,640,300},std::array<float,4>{200,0,440,480}}){
  p.Reset();assert(!p.Observe(7,640,480,r,true,false));assert(p.Observe(7,640,480,r,false,true));
  float ss[]{r[0]==0?230.f:115.f,r[0]==0?90.f:180.f,.499023438f};float tt[]{320,r[0]==0?210.f:240.f,.499023438f};vertices[0].modify=0;
  assert(p.Plane(7,lens,ss,tt,v,native,out));ss[0]=321;assert(!p.Plane(7,lens,ss,tt,v,native,out));
 }
 p.Reset();assert(!p.Observe(7,640,480,{0,0,640,480},true,false));assert(!p.Observe(7,640,480,{0,0,640,480},false,true));
 assert(rmgxr::model_backdrop::StorageAllowed(3200,900,16384));assert(rmgxr::model_backdrop::StorageAllowed(1200,2400,16384));assert(!rmgxr::model_backdrop::StorageAllowed(3200,900,2048));assert(!rmgxr::model_backdrop::StorageAllowed(8192,8192,16384));
 p.Reset();p.Observe(7,640,480,{160,140,480,460},true,false);assert(p.MaskShape({164,144,475,455}));assert(!p.MaskShape({0,0,640,480}));assert(p.BorderShape({164,30,476,145}));assert(p.BorderShape({475,144,481,456}));assert(!p.BorderShape({280,280,320,320}));
 // Mixed camera-plane crossings in the first native batch must not defer
 // the opaque preview base until AFTER that batch has already painted.
 p.Reset();p.Observe(7,640,480,{0,150,640,330},true,false);p.Observe(7,640,480,{0,150,640,330},false,true);
 Vertex crossing[]{{88.5508881f,-236.962265f,23.2064896f,62.9381218f},{104.425842f,-196.093582f,2.87274122f,42.7307968f},{134.765503f,-283.001282f,20.4232826f,60.172226f},{1,1,-20,-1},{1,1,200,1},{1,1,-200,1}};Params crossingParams{crossing,6};float ss[]{160,90,.499023438f},tt[]{320,240,.499023438f};assert(p.Plane(7,lens,ss,tt,crossingParams,native,out));assert(p.Plane(7,lens,ss,tt,crossingParams,native,out,true));
 for(unsigned k=0;k<3;++k)crossing[k].w=0;assert(!p.Plane(7,lens,ss,tt,crossingParams,native,out));
 std::cout<<"Model backdrop PASS: cleared raster/target proof, captured preview lens/viewport, both-eye same-camera pixel placement, pure-world/modified/reset rejection\n";
}
