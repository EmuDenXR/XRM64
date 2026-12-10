#include "RMGXRTriangleEvidence.h"
#include <cassert>
#include <iostream>
using namespace rmgxr::inspector;
struct Vertex{float x=0,y=0,z=1,w=2,a=1;std::uint32_t modify=0;};
struct Params{Vertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403;};
int main(){
 Vertex v[4];v[1].modify=0xff;v[2].modify=0xff00;v[3].modify=0xffffffff;v[3].a=.25f;
 std::uint16_t idx[]={0,1,2,2,1,0};Params p{v,4,idx,6};auto s=TriangleEvidence::Read(p);
 assert(s.supported&&s.references==6&&s.xyModified==2&&s.zModified==2&&s.modifyOr==0xffff&&s.modifyAnd==0);
 assert(s.clipSampleCount==6&&s.clipSample&&(*s.clipSample)[0][2]==1&&(*s.clipSample)[0][3]==2);
 assert(s.alphaLo==1&&s.alphaHi==1&&s.xLo==0&&s.yHi==0);
 assert(s.wLo==2&&s.wHi==2&&s.ndcLo==.5&&s.ndcHi==.5&&s.nonfinite==0&&s.invalidNdc==0);
 std::ostringstream out;s.Json(out);assert(out.str().find("\"xy_modified\":2")!=std::string::npos);
 idx[5]=4;assert(!TriangleEvidence::Read(p).supported);idx[5]=0;
 p.elementsType=0x1405;assert(!TriangleEvidence::Read(p).supported);
 std::uint8_t byteIdx[]={3,1,3};p.elements=byteIdx;p.elementsCount=3;p.elementsType=0x1401;s=TriangleEvidence::Read(p);
 assert(s.supported&&s.references==3&&s.xyModified==3&&s.zModified==2&&s.modifyAnd==0xff);
 assert(s.clipSampleCount==3&&(*s.clipSample)[0][3]==v[3].w);
 p.elements=nullptr;s=TriangleEvidence::Read(p);assert(s.references==4&&s.xyModified==2&&s.zModified==2);
 p.vertices=nullptr;assert(!TriangleEvidence::Read(p).supported);p.vertices=v;
 p.verticesCount=0;assert(!TriangleEvidence::Read(p).supported);p.verticesCount=65537;assert(!TriangleEvidence::Read(p).supported);p.verticesCount=4;
 p.elements=idx;p.elementsCount=65537;assert(!TriangleEvidence::Read(p).supported);p.elementsCount=0;assert(!TriangleEvidence::Read(p).supported);p.elements=nullptr;
 v[0].w=0;v[1].w=-2;v[2].z=std::numeric_limits<float>::quiet_NaN();v[3].x=std::numeric_limits<float>::infinity();s=TriangleEvidence::Read(p);
 assert(s.supported&&s.nonfinite==2&&s.invalidNdc==2&&s.nonpositiveW==2&&s.ndcLo==-.5&&s.ndcHi==.5);
 for(auto&vertex:v){vertex.z=std::numeric_limits<float>::quiet_NaN();vertex.w=0;}
 s=TriangleEvidence::Read(p);std::ostringstream bad;s.Json(bad);assert(bad.str().find("\"z_over_w_range\":[null,null]")!=std::string::npos);
 TriangleEvidence unsupported;std::ostringstream u;unsupported.Json(u);assert(u.str()=="{\"supported\":false}");
 std::cout<<"Triangle evidence PASS: referenced u8/u16/raw bounds, modified flags/counts, ignored unused vertices, caps/null/invalid indices, finite JSON and zero-W guards\n";
}
