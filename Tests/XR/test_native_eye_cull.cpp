#include "RMGXRNativeEyeCull.h"
#include "RMGXRPaperActors.h"
#include <cassert>
#include <iostream>
#include <random>
#include <vector>
using Matrix=std::array<float,16>;
struct Params{const SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0,mode=4;};
Matrix identity(){Matrix m{};m[0]=m[5]=m[10]=m[15]=1;return m;}
// Independent homogeneous polygon clipping oracle, no expanded bounds.
bool clipped(const SPVertex*v,const Matrix&m){
 std::vector<std::array<double,4>>p;
 for(unsigned i=0;i<3;++i){std::array<double,4>q{};const double x[]{v[i].x,v[i].y,v[i].z,v[i].w};for(int r=0;r<4;++r)for(int c=0;c<4;++c)q[r]+=double(m[c*4+r])*x[c];p.push_back(q);}
 for(unsigned plane=0;plane<6;++plane){std::vector<std::array<double,4>>out;if(p.empty())return true;auto distance=[&](const auto&q){return q[3]+(plane%2?-q[plane/2]:q[plane/2]);};
  for(unsigned i=0;i<p.size();++i){auto a=p[i],b=p[(i+1)%p.size()];double da=distance(a),db=distance(b);if(da>=0)out.push_back(a);if((da>=0)!=(db>=0)){double t=da/(da-db);std::array<double,4>q{};for(int k=0;k<4;++k)q[k]=a[k]+t*(b[k]-a[k]);out.push_back(q);}}p=std::move(out);
 }return p.empty();
}
static void testPaperActors()
{
 using rmgxr::paper_tabletop::OffstageActor;
 using rmgxr::eye_cull::Scope;
 using rmgxr::eye_cull::current;
 float height=510.f;
 const auto actor=[&] {return OffstageActor(0x8acff00551238ULL,0x38fffffffffcf279ULL,0x200005,height);};
 const auto shadow=[&] {return OffstageActor(0x82cff00504f50ULL,0x38ffb3ffff2fffffULL,5,height);};
 assert(!actor());
 SPVertex v[4]{};
 unsigned short indices[]{0,1,2,0,3,1};
 Params p{v,4,indices,6,0x1403};
 // The departure over Goomba Village, before the eye transform.
 const float xyw[][3]={{-2280,2287,476},{-2071,2158,478},{-2071,2287,476},{-2280,2158,478}};
 for(unsigned i=0;i<4;++i){v[i].x=xyw[i][0];v[i].y=xyw[i][1];v[i].w=xyw[i][2];}
 Scope scope(p);
 assert(actor() && shadow());
 // Isolated US guest state with Luigi first, then Parakarry. The carrier
 // and his displaced shadow must disappear together at either endpoint.
 using namespace rmgxr::paper_tabletop;
 using namespace rmgxr::paper_dialogue;
 std::vector<std::uint8_t> ram(4*1024*1024);
 Memory mem{ram.data(),unsigned(ram.size())};
 auto put=[&](unsigned address,auto value){static_assert(sizeof(value)==4);std::memcpy(ram.data()+(address-0x80000000u),&value,4);};
 put(RoomCamera::GameStatus+0x8c,11u<<16);
 put(CurrentGameMode,7u<<16);
 constexpr unsigned luigi=0x80311000u,postman=0x80317510u;
 put(MailCarrier::WorldNpcList,luigi);put(luigi,1u);put(luigi+0xa4,1u<<24);
 put(MailCarrier::WorldNpcList+4,postman);put(postman,1u);
 MailCarrier carrier;
 auto move=[&](float x,float y,float z){
  put(postman+0x38,x);put(postman+0x3c,y);put(postman+0x40,z);carrier.Update(mem);
 };
 auto part=[&](Position at,float delta=0.f) {
  return OffstageActor(0x8acff00551238ULL,0x38fffffffffcf279ULL,0x200005,delta,current,&carrier,at.data());
 };
 auto floorShadow=[&](Position at) {
  return OffstageActor(0x82cff00504f50ULL,0x38ffb3ffff2fffffULL,5,-30.f,current,&carrier,at.data());
 };
 move(720,220,-150);
 assert(part({720,220,-150},190) && floorShadow({720,0,-150}));
 put(CurrentGameMode,4u<<16);
 move(361,254,56);
 assert(!part({360,260,60},230) && !floorShadow({361,0,56}));
 move(430,20,-165);
 assert(!part({430,20,-165}) && !floorShadow({430,0,-165}));
 move(360,260,60);
 assert(part({354.3f,279.3f,57.9f}) && part({359.3f,260,60}) && part({369.3f,277.9f,62.1f}));
 assert(floorShadow({360,0,60}) && !floorShadow({355,0,60}) && !part({360,0,60}));
 assert(!part({70,30,-110}) && !part({106,30,-110}));
 put(CurrentGameMode,5u<<16);put(RoomCamera::GameStatus+0x8c,3u);
 carrier.Update(mem);assert(floorShadow({360,0,60}));
 put(RoomCamera::TransitionStage,2u<<16);carrier.Update(mem);assert(!carrier.present);
 put(CurrentGameMode,4u<<16);put(RoomCamera::GameStatus+0x8c,(11u<<16)|4u);
 carrier.Update(mem);assert(!part({360,260,60}));
 put(RoomCamera::GameStatus+0x8c,11u<<16);put(MailCarrier::WorldNpcList+4,0x803ffffcu);
 carrier.Update(mem);assert(!carrier.present);
 assert(!OffstageActor(0x8acff00551238ULL,0x38fffffffffcf279ULL,5,height));
 assert(!OffstageActor(0x82cff00504f50ULL,0x38fffffffffcf279ULL,5,height));
 height=100;assert(!actor());height=-1000;assert(!actor());height=520;
 v[3].y=1.98f*v[3].w;assert(actor());
 v[3].y=1.5f*v[3].w;assert(!actor());
 v[3].y=-3000;assert(!actor());
 for(auto& vertex:v)vertex.y=0;
 assert(!actor() && !shadow()); // Legitimate residents beyond the left edge.
 height=-1000;for(auto& vertex:v)vertex.y=-5000;
 assert(actor() && shadow());
 v[3].modify=1;assert(!actor());v[3].modify=0;
 v[3].w=0;assert(!actor());v[3].w=478;
 v[3].x=std::numeric_limits<float>::quiet_NaN();assert(!actor());v[3].x=0;
 indices[4]=4;assert(!actor());indices[4]=3;
 unsigned char bytes[]{0,1,2,0,3,1};
 p.elements=bytes;p.elementsType=0x1401;
 {Scope nested(p);assert(actor());}
 p.elementsCount=3;
 {Scope nested(p);assert(!actor());}
}
static void testRepeatedReferences()
{
 using namespace rmgxr::eye_cull;
 SPVertex vertices[66]{};
 for(auto& v:vertices){v.w=1;v.x=4;}
 const std::array<Matrix,2> matrices{identity(),identity()};
 const std::array<bool,2> rejected{false,false}, kept{true,true};
 // No aliasing of vertex 0 with 64, or 1 with 65. The repeated references
 // are valid again on the next draw even if the vertex slots have changed.
 unsigned short indices[]{0,63,1,63,1,0,0,63,64,1,65,1};
 Params indexed{vertices,66,indices,12,0x1403};
 Scope scope(indexed);
 assert(Visible(matrices)==rejected);
 for(unsigned i : {0u,1u,63u,64u,65u}){
  vertices[i].x=0;
  assert(Visible(matrices)==kept);
  vertices[i].x=4;
  assert(Visible(matrices)==rejected);
 }
 indices[11]=66;
 assert(Visible(matrices)==kept);
 unsigned char shortIndices[]{1,1,63,63,1,65};
 Params bytes{vertices,66,shortIndices,6,0x1401};
 Scope inner(bytes);
 assert(Visible(matrices)==rejected);
 vertices[65].modify=1;
 assert(Visible(matrices)==kept);
}
static void testLastPlane(){
 using namespace rmgxr::eye_cull;
 SPVertex v[4]{};
 for(auto& point:v)point.w=1;
 unsigned short indices[]{0,1,2,2,1,3};
 Params batch{v,4,indices,6,0x1403};
 Scope scope(batch);
 const std::array<bool,2> rejected{false,false},left{true,false},right{false,true},both{true,true};
 for(unsigned axis=0;axis<3;++axis)for(float sign:{-1.f,1.f}){
  std::array<Matrix,2> eyes{identity(),identity()};
  eyes[0][12+axis]=sign*2;eyes[1][12+axis]=-sign*2;
  assert(Visible(eyes)==rejected);
  // The two eyes retain opposite planes. Only the final index crosses
  // into the two-percent guard band, on one side at a time.
  auto& coord=axis==0?v[3].x:axis==1?v[3].y:v[3].z;
  coord=-sign*.99f;assert(Visible(eyes)==left);
  coord= sign*.99f;assert(Visible(eyes)==right);
  coord=0;
  // An off-axis invalid coordinate must still keep both eyes.
  auto& other=axis==0?v[3].y:v[3].x;
  other=std::numeric_limits<float>::infinity();
  assert(Visible(eyes)==both);
  other=0;
 }
 // Large cancelling terms still contribute to the rounding bound.
 Matrix m{};m[0]=m[4]=1;m[12]=1.5f;m[15]=1;
 v[3].x=1e6f;v[3].y=-1e6f;
 assert(Visible({m,m})==both);
}
int main(){testLastPlane();testRepeatedReferences();testPaperActors();using namespace rmgxr::eye_cull;std::array<Matrix,2>m{identity(),identity()};assert((Visible(m)==std::array<bool,2>{true,true}));
 SPVertex v[4]{};for(auto&x:v){x.w=1;x.x=2;}Params p{v,3};
 {Scope scope(p);assert((Visible(m)==std::array<bool,2>{false,false}));
  for(auto&x:v)x.x=1.01f;assert((Visible(m)==std::array<bool,2>{true,true}));
  v[0].x=-2;v[1].x=2;v[2].x=0;assert((Visible(m)==std::array<bool,2>{true,true}));
  for(auto&x:v){x.x=1.3f;}m[0][12]=-1.3f;assert((Visible(m)==std::array<bool,2>{true,false}));m[0]=identity();
  v[1].modify=1;assert((Visible(m)==std::array<bool,2>{true,true}));v[1].modify=0;
  v[1].x=std::numeric_limits<float>::infinity();assert((Visible(m)==std::array<bool,2>{true,true}));v[1].x=2;
  m[1][0]=std::numeric_limits<float>::quiet_NaN();assert((Visible(m)==std::array<bool,2>{true,true}));m[1]=identity();
  Params invalid=p;invalid.mode=1;{Scope inner(invalid);assert((Visible(m)==std::array<bool,2>{true,true}));}assert((Visible(m)==std::array<bool,2>{false,false}));
 }
 for(auto&x:v){x={};x.w=1;x.x=2;}v[3].x=0;unsigned short ix[]{0,1,2};Params indexed{v,4,ix,3,0x1403};{Scope scope(indexed);assert((Visible(m)==std::array<bool,2>{false,false}));ix[1]=9;assert((Visible(m)==std::array<bool,2>{true,true}));}
 unsigned char bytes[]{0,1,2};indexed.elements=bytes;indexed.elementsType=0x1401;{Scope scope(indexed);assert((Visible(m)==std::array<bool,2>{false,false}));}
 std::mt19937 random(71523);std::uniform_real_distribution<float>f(-4,4);unsigned rejected=0;
 for(unsigned n=0;n<12000;++n){SPVertex t[3]{};for(auto&x:t){x.x=f(random);x.y=f(random);x.z=f(random);x.w=1;}std::array<Matrix,2>a{identity(),identity()};for(auto&matrix:a){matrix[0]=.5f+std::abs(f(random));matrix[5]=.5f+std::abs(f(random));matrix[10]=.5f+std::abs(f(random));matrix[12]=f(random);matrix[13]=f(random);matrix[14]=f(random);matrix[11]=f(random)*.5f;}
  Params q{t,3};Scope scope(q);auto visible=Visible(a);for(unsigned eye=0;eye<2;++eye)if(!visible[eye]){++rejected;assert(clipped(t,a[eye]));}
 }assert(rejected>1000);assert(current==nullptr);
 std::cout<<"Native eye cull PASS:12000two-eye cases checked against independent homogeneous clipping; margins, edge crossing, indices, invalid/modified input and nested lifetime retained\n";
}
