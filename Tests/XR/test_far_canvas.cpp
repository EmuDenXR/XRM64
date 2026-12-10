#include "RMGXRFarCanvas.h"
#include <cassert>
#include <iostream>
int main(){
 namespace e=rmgxr::environment_mesh;
 float p[16]={-0.858413696f,-0.324783325f,-0.62727356f,-0.624832153f,0.000259399414f,1.7993927f,-0.558441162f,-0.556259155f,-0.978729248f,0.285339355f,0.550018311f,0.547866821f,-550.440063f,-577.194763f,-1067.71851f,-1031.61829f};
 std::array<e::FarCorner,6>v{{
 {-7319.68164f,7319.26025f,6995.30273f,6999.91748f,1},
 {7318.37842f,-7319.62646f,6994.96973f,6999.65088f,1},
 {7320.6123f,7318.5835f,6995.01465f,6999.72119f,1},
 {-7319.68164f,7319.26025f,6995.30273f,6999.91748f,1},
 {-7319.95752f,-7319.52002f,6994.1582f,6998.75098f,1},
 {7318.37842f,-7319.62646f,6994.96973f,6999.65088f,1}}};
 std::array<float,4>b;assert(e::FarCanvas(p,p,v,b));assert(b[0]<-1&&b[1]>1&&b[2]<-1&&b[3]>1);
 auto bad=v;bad[1].alpha=.5;assert(!e::FarCanvas(p,p,bad,b));
 bad=v;bad[1].w=-1;assert(!e::FarCanvas(p,p,bad,b));
 bad=v;bad[1].x=0;assert(!e::FarCanvas(p,p,bad,b));
 bad=v;for(auto&a:bad)a.z=a.w*.9f;assert(!e::FarCanvas(p,p,bad,b));
 bad=v;for(auto&a:bad){a.x*=.5f;a.y*=.5f;}assert(!e::FarCanvas(p,p,bad,b));
 bad=v;bad[1].z+=bad[1].w*.0001f;assert(!e::FarCanvas(p,p,bad,b)); // genuinely varying slab stays rejected
 bad=v;bad[1].x=NAN;assert(!e::FarCanvas(p,p,bad,b));
 float combined[16];std::copy(p,p+16,combined);combined[0]*=2;assert(!e::FarCanvas(p,combined,v,b));
 bad=v;bad[4]=bad[2];assert(!e::FarCanvas(p,p,bad,b));
 std::cout<<"Far camera canvas PASS: actual captured corners, alpha/depth/domain/nonfinite/duplicate/object-transform negatives\n";
}
