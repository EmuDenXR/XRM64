#pragma once
#include "RMGXRNativeCameraMath.h"
namespace rmgxr::sparse_sky {
struct Grid {unsigned columns=0,rows=0;std::array<float,4>lens{};unsigned Instances()const{return columns*rows;}};
inline Grid FromLens(const camera::Matrix&inverse){
 for(float v:inverse)if(!std::isfinite(v))return {};
 if(inverse[14]>=-.000001f)return {};
 Grid grid;grid.lens={inverse[0]/-inverse[14],inverse[5]/-inverse[14],inverse[12]/-inverse[14],inverse[13]/-inverse[14]};
 if(grid.lens[0]<=0||grid.lens[1]<=0)return {};
 const float columns=std::ceil(3.14159265359f/std::atan(grid.lens[0])),rows=std::ceil(3.14159265359f/(2*std::atan(grid.lens[1])));
 if(!std::isfinite(columns)||!std::isfinite(rows)||columns<4||columns>16||rows<3||rows>9)return {};
 grid.columns=unsigned(columns);grid.rows=unsigned(rows)|1U;
 if(grid.columns<4||grid.columns>16||grid.rows<3||grid.rows>9)return {};
 return grid;
}
// A source pan must be one global longitude change, not a different local
// plane rotation at each latitude. Offset vertices in the mark's tangent frame
// so the angular footprint does not collapse at the poles.
inline std::array<float,3> Direction(const Grid&grid,const std::array<float,2>&centre,const std::array<float,2>&point,unsigned instance){
 const float yaw=(centre[0]*.5f+instance%grid.columns)*6.28318530718f/grid.columns;
 const float pitch=(centre[1]*.5f+int(instance/grid.columns)-int(grid.rows/2))*3.14159265359f/grid.rows;
 const float sy=std::sin(yaw),cy=std::cos(yaw),sp=std::sin(pitch),cp=std::cos(pitch),dx=(point[0]-centre[0])*grid.lens[0],dy=(point[1]-centre[1])*grid.lens[1];
 return {sy*cp+dx*cy-dy*sy*sp,sp+dy*cp,-cy*cp+dx*sy+dy*cy*sp};
}
struct Dispatch {bool pixel=false,supported=false;unsigned instances=1;std::array<float,2>centre{},extent{1,1};std::array<float,4>colour{1,1,1,1};};
inline thread_local Dispatch dispatch{};
using QueueFn=bool(*)(const Grid&,const Dispatch&);
inline QueueFn queue=nullptr;
struct RasterScope {
 Dispatch previous;
 RasterScope(bool pixel,bool supported,std::array<float,2>centre={},std::array<float,2>extent={1,1},std::array<float,4>colour={1,1,1,1}):previous(dispatch){dispatch={pixel,supported,1,centre,extent,colour};}
 ~RasterScope(){dispatch=previous;}
};
struct InstanceScope {unsigned previous;explicit InstanceScope(unsigned count):previous(dispatch.instances){dispatch.instances=count;}~InstanceScope(){dispatch.instances=previous;}};
}
