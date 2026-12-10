#include "RMGXRScreenDepthGeometry.h"
#include <cassert>
#include <iostream>
using namespace rmgxr::screen_depth;
int main(){
 Scene s;assert(!s.Matches(1,2,3,4));s.valid=true;s.frame=1;s.game=2;s.color=3;s.depth=4;assert(s.Matches(1,2,3,4));assert(!s.Matches(2,2,3,4)&&!s.Matches(1,3,3,4)&&!s.Matches(1,2,4,4)&&!s.Matches(1,2,3,5));
 Point grid[6]={{126,114,.978057861f,1,1},{136,114,.978057861f,1,1},{136,116,.978057861f,1,1},{126,114,.978057861f,1,1},{136,116,.978057861f,1,1},{126,116,.978057861f,1,1}};
 assert(Quad(grid,6,1,2));assert(!Quad(grid,3,1,2));grid[0].modified=0;assert(!Quad(grid,6,1,2));grid[0].modified=3;assert(!Quad(grid,6,1,2));grid[0].modified=1;
 grid[0].w=0;assert(!Quad(grid,6,1,2));grid[0].w=1;grid[0].z=.9;assert(!Quad(grid,6,1,2));grid[0].z=.978057861f;
 Point degenerate[6];for(unsigned i=0;i<6;++i)degenerate[i]={0,0,.5f,1,1};assert(!Quad(degenerate,6,1,2));
 grid[0].x=NAN;assert(!Quad(grid,6,1,2));grid[0].x=126;
 float scale[]={160,120,1},trans[]={160,120,0};std::array<float,4>mapping;assert(Viewport(scale,trans,mapping));assert(mapping[0]==1.f/160&&mapping[1]==-1.f/120&&mapping[2]==-1&&mapping[3]==1);scale[0]=0;assert(!Viewport(scale,trans,mapping));scale[0]=-160;assert(!Viewport(scale,trans,mapping));
 rmgxr::camera::Matrix a{};a[0]=a[5]=a[10]=a[15]=1;auto b=a;assert(SameLens(a,b));b[0]*=1.1;assert(!SameLens(a,b));b=a;b[2]=NAN;assert(!SameLens(a,b));
 std::cout<<"Screen depth geometry PASS: captured constant-depth quad, immutable source XY/Z/W semantics, frame/game/color/depth identity; modify/Z/nonfinite/degenerate/nearfar/lens/viewport guards\n";
}
