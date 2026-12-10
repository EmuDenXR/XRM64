#include "RMGXRViewPlaneEvidence.h"
#include <cassert>
#include <iostream>
struct V{float x,y,z,w;unsigned modify=0;};
struct Params{V*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403;};
int main(){
 using namespace rmgxr;camera::Matrix p{28.6413422f,0,0,0,0,38.1884613f,0,0,0,0,-4.13844299f,-1,0,0,-32253.6113f,0};
 V vertices[4];const double points[4][3]={{-20,-110,-9100},{20,-110,-9100},{20,-120,-9090},{-20,-120,-9090}};
 for(unsigned i=0;i<4;++i){double c[4]{};const double v[4]={points[i][0],points[i][1],points[i][2],1};for(unsigned r=0;r<4;++r)for(unsigned k=0;k<4;++k)c[r]+=p[k*4+r]*v[k];vertices[i]={float(c[0]),float(c[1]),float(c[2]),float(c[3])};}
 std::uint16_t indices[]={0,1,2,0,2,3};Params data{vertices,4,indices,6};
 auto evidence=inspector::ViewPlaneEvidence::Read(data,p.data());assert(evidence.valid&&evidence.maxError<.01&&evidence.span>40);assert(std::abs(evidence.normal[0])<.0001&&std::abs(evidence.normal[1]-evidence.normal[2])<.0001);
 auto changed=vertices[3];vertices[3].y+=100;evidence=inspector::ViewPlaneEvidence::Read(data,p.data());assert(evidence.valid&&evidence.maxError>1);vertices[3]=changed;
 assert(!inspector::ViewPlaneEvidence::Read(data,nullptr).valid);auto bad=p;bad[0]=NAN;assert(!inspector::ViewPlaneEvidence::Read(data,bad.data()).valid);
 vertices[0].modify=1;assert(!inspector::ViewPlaneEvidence::Read(data,p.data()).valid);vertices[0].modify=0;indices[5]=4;assert(!inspector::ViewPlaneEvidence::Read(data,p.data()).valid);indices[5]=3;
 for(auto&v:vertices)v=vertices[0];assert(!inspector::ViewPlaneEvidence::Read(data,p.data()).valid);
 std::cout<<"Capture plane PASS: indexed camera-view recovery, sloped coplanar surface/residual, non-planar residual, modified/invalid/degenerate/unavailable guards\n";
}
