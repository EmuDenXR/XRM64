#include "RMGXRVisitedBoard.h"
#include <cassert>
#include <iostream>
using namespace rmgxr;
static visited_board::Tile tile(unsigned key,float x=0){visited_board::Tile t;t.key=key;t.corners={{{x,0,-9100},{x+10,0,-9100},{x,0,-9110},{x+10,0,-9110}}};return t;}
int main(){
 visited_board::Registry registry;std::vector<visited_board::Tile>frame;for(unsigned i=0;i<12;++i)frame.push_back(tile(i+1,float(i)*20));
 auto first=registry.Observe(7,1,frame);assert(!first.stable&&first.kept==12);
 assert(registry.Entries()[0].seen==1);
 auto second=registry.Observe(7,2,frame);assert(second.stable&&second.matches==12&&second.drift==0&&registry.Entries()[0].seen==2);
 auto moved=frame;for(auto&t:moved)for(auto&p:t.corners)p[0]+=3;auto bad=registry.Observe(7,3,moved);assert(!bad.stable&&bad.reset&&bad.drift>2);
 auto restored=registry.Observe(7,4,moved);assert(restored.stable);auto scope=registry.Observe(8,5,moved);assert(scope.reset&&!scope.stable);
 auto repeated=frame;for(auto&t:repeated)t.key=1;registry.Reset();registry.Observe(7,1,repeated);auto ambiguous=registry.Observe(7,2,repeated);assert(!ambiguous.stable&&ambiguous.ambiguous>0);
 registry.Reset();for(unsigned f=0;f<20;++f){std::vector<visited_board::Tile>current;for(unsigned i=0;i<8;++i)current.push_back(tile(1+i));for(unsigned i=0;i<8;++i)current.push_back(tile(100+f*8+i));registry.Observe(7,f+1,current);assert(registry.Entries().size()<=128);}
 auto gap=registry.Observe(7,24,frame);assert(gap.reset&&!gap.stable);
 auto sparse=registry.Observe(7,25,{tile(1)});assert(sparse.reset&&registry.Entries().empty());
 auto overflow=registry.Observe(7,30,frame,true);assert(overflow.overflow&&registry.Entries().empty());
 camera::Matrix source{28.6413422f,0,0,0,0,38.1884613f,0,0,0,0,-4.13844299f,-1,0,0,-32253.6113f,0},inverse;assert(camera::InversePerspective(source.data(),inverse));
 inspector::ViewPlaneEvidence ground;ground.valid=true;ground.normal={0,.705548138,.708661997};ground.distance=6574.18659;
 const auto place=[&](float dx,float dy){float scales[]={576,432,0},translate[]={-213.25f+dx,-126+dy,0};camera::Matrix v;assert(telephoto::ViewportInverse(scales,translate,320,240,v));const auto lens=camera::Multiply(inverse,v);telephoto::Plan fit;assert(telephoto::Make(lens,9130.697265f,fit));camera::Matrix surface;assert(telephoto::Surface(lens,fit,ground,surface));auto result=tile(42);assert(visited_board::Place({100+dx,100+dy,180+dx,140+dy},320,240,surface,result));return result;};
 const auto a=place(0,0),b=place(32,-8);assert(visited_board::Drift(a,b)<.01f);
 auto invalid=a;invalid.key=0;assert(!visited_board::Valid(invalid));invalid=a;invalid.corners[0][0]=NAN;assert(!visited_board::Valid(invalid));
 std::cout<<"Visited-board metadata PASS: unique fingerprints, captured viewport-pan invariant, drift/ambiguous/ROM-scope rejection, bounded 128-entry LRU, overflow and invalid guards; no retained pixels\n";
}
