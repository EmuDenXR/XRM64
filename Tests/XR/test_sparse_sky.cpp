#include "RMGXRSparseSky.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace rmgxr;camera::Matrix lens{1.81065369f,0,0,0,0,2.41419983f,0,0,0,0,-1.0015564f,-1,0,0,-20.015625f,0},inverse;
 assert(camera::InversePerspective(lens.data(),inverse));const auto grid=sparse_sky::FromLens(inverse);
 assert(grid.columns==7&&grid.rows==5&&grid.Instances()==35);
 assert(std::abs(grid.lens[0]-1/lens[0])<.00001f&&std::abs(grid.lens[1]-1/lens[5])<.00001f);
 auto bad=inverse;bad[0]=NAN;assert(!sparse_sky::FromLens(bad).Instances());bad=inverse;bad[5]=-1;assert(!sparse_sky::FromLens(bad).Instances());bad=inverse;bad[0]=1e-30f;assert(!sparse_sky::FromLens(bad).Instances());bad=inverse;bad[14]=0;assert(!sparse_sky::FromLens(bad).Instances());
 assert(!sparse_sky::dispatch.pixel&&sparse_sky::dispatch.instances==1);
 {sparse_sky::RasterScope rect(true,true);assert(sparse_sky::dispatch.pixel&&sparse_sky::dispatch.supported);
  {sparse_sky::InstanceScope eyes(grid.Instances());assert(sparse_sky::dispatch.instances==35);{sparse_sky::RasterScope source(false,true);assert(!sparse_sky::dispatch.pixel&&sparse_sky::dispatch.instances==1);}assert(sparse_sky::dispatch.instances==35);}
  assert(sparse_sky::dispatch.instances==1);
 }assert(!sparse_sky::dispatch.pixel&&!sparse_sky::dispatch.supported&&sparse_sky::dispatch.instances==1);
 unsigned cases=0;
 for(float x:{-.8f,-.3f,0.f,.7f})for(float y:{-.8f,-.2f,.4f,.8f})for(unsigned instance=0;instance<grid.Instances();++instance)for(float dx:{-.003125f,.003125f})for(float dy:{-.004166667f,.004166667f}){
  const std::array<float,2>centre{x,y},point{x+dx,y+dy};const auto base=sparse_sky::Direction(grid,centre,point,instance),origin=sparse_sky::Direction(grid,centre,centre,instance);
  float length2=0;for(unsigned r=0;r<3;++r)length2+=(base[r]-origin[r])*(base[r]-origin[r]);assert(std::abs(length2-dx*dx*grid.lens[0]*grid.lens[0]-dy*dy*grid.lens[1]*grid.lens[1])<1e-8f);
  for(float pan:{-.15f,-.025f,.025f,.15f}){const auto moved=sparse_sky::Direction(grid,{x+pan,y},{point[0]+pan,point[1]},instance);const float angle=pan*3.14159265359f/grid.columns,c=std::cos(angle),s=std::sin(angle);const std::array<float,3>expected{c*base[0]-s*base[2],base[1],s*base[0]+c*base[2]};for(unsigned r=0;r<3;++r)assert(std::abs(moved[r]-expected[r])<.000003f);++cases;}
  const auto wrapped=sparse_sky::Direction(grid,{x+2,y},{point[0]+2,point[1]},instance),next=sparse_sky::Direction(grid,centre,point,(instance/grid.columns)*grid.columns+(instance+1)%grid.columns);for(unsigned r=0;r<3;++r)assert(std::abs(wrapped[r]-next[r])<.000003f);
 }
 assert(cases==8960);std::cout<<"Sparse sphere coherent pan PASS:8960 corner/latitude/copy motions equal one global yaw; source wrap agrees with next longitude copy, angular tangent footprint retained at every latitude\n";
 std::cout<<"Sparse sphere dispatch PASS: captured perspective grid35 instances; invalid/narrow/negative lenses excluded, nested eye/source scopes restore single source and unrelated draws\n";
}
