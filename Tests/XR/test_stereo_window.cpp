#include "RMGXRStereoWindow.h"
#include "StandaloneSbsMath.hpp"
#include <cassert>
#include <iostream>
int main(){using namespace rmgxr;
 assert(stereo_window::Set(1,6)&&stereo_window::Enabled()&&stereo_window::Strength()==6);assert(!stereo_window::Set(2,2)&&!stereo_window::Set(1,-1)&&!stereo_window::Set(1,NAN)&&!stereo_window::Set(1,6.01f));assert(stereo_window::Strength()==6);assert(stereo_window::Set(0,0)&&!stereo_window::Enabled()&&stereo_window::Strength()==0);float p[]={4.69828606f,-2.52427411f,-.647471786f,-.647155762f,0,8.10828209f,-.403135598f,-.402938843f,-4.69828606f,-2.52427411f,-.647471786f,-.647155762f,0,0,79.9357681f,81.8962708f};
 auto l=stereo_window::Parameters(p,true,0,1),r=stereo_window::Parameters(p,true,1,1);assert(l[0]!=0&&l[0]==-r[0]&&l[1]==r[1]);
 const float zero=l[0]*(p[14]/p[15]-l[1]);assert(zero==0);assert(l[0]*(-.0005f)>0);assert(r[0]*(-.0005f)<0);
 assert(stereo_window::Parameters(p,false,0,1)[0]==0&&stereo_window::Parameters(p,true,0,0)[0]==0);
 // Captured SM64 pure lens: P[15]==0 was incorrectly treated as flat.
 const float mario[]={1.81065369f,0,0,0,0,2.41419983f,0,0,0,0,-1.01004028f,-1,0,0,-201.00502f,0};
 const auto ml=stereo_window::Parameters(mario,true,0,2),mr=stereo_window::Parameters(mario,true,1,2);
 assert(ml[0]<0&&mr[0]==-ml[0]&&ml[1]==mr[1]);
 const auto z=[&](float distance){return -mario[10]+mario[14]/distance;};
 assert(ml[0]*(z(200)-ml[1])>0&&ml[0]*(z(10000)-ml[1])<0);
 const float nearDistance=mario[14]/(mario[10]-1);assert(std::abs(z(32*nearDistance)-ml[1])<1e-6f);
 float equivalent[16];for(unsigned i=0;i<16;++i)equivalent[i]=mario[i]*.5f;
 const auto normalized=stereo_window::Parameters(equivalent,true,0,2);assert(std::abs(normalized[0]-ml[0])<1e-6f&&std::abs(normalized[1]-ml[1])<1e-6f);
 assert(stereo_window::Parameters(mario,true,0,4)[0]==ml[0]*2&&stereo_window::Parameters(mario,true,0,0)[0]==0&&stereo_window::Parameters(mario,false,0,6)[0]==0);
 // Kirby's origin crosses the near plane as the camera follows the player.
 const float kirbyNear[]={2.06662226f,.0798433274f,.126379415f,.124420166f,0,3.57831168f,-.176720396f,-.173980713f,.263215393f,-.627102792f,-.992235005f,-.976852417f,-5025.61426f,-479.233795f,91.0761414f,288.113983f};
 const auto normal=stereo_window::Parameters(kirbyNear,true,0,1);
 assert(normal[0]<0&&normal[1]==kirbyNear[14]/kirbyNear[15]);
 float crossing[16];std::copy_n(kirbyNear,16,crossing);
 const float aZ=kirbyNear[10]/kirbyNear[11];
 const float bZ=kirbyNear[14]-aZ*kirbyNear[15];
 std::array<float,4> clamped{};
 for(float originW:{80.f,0.f,-80.f}){
  crossing[14]=aZ*originW+bZ;crossing[15]=originW;
  const auto left=stereo_window::Parameters(crossing,true,0,1);
  const auto right=stereo_window::Parameters(crossing,true,1,1);
  assert(left[0]<0&&left[0]==-right[0]&&left[1]==right[1]&&std::abs(left[1])<1);
  if(originW==80.f)clamped=left;
  else assert(left==clamped);
 }
 float ortho[16]{};ortho[0]=ortho[5]=ortho[10]=ortho[15]=1;assert(stereo_window::Parameters(ortho,true,0,2)[0]==0);
 auto clip=stereo_window::Scissor(320,240,{0,24,319,216});assert(clip[0]==-1&&std::abs(clip[1]+.8f)<.00001f&&std::abs(clip[3]-.8f)<.00001f);
 std::array<XrView,2>views{};assert(sbs::Views(1,2.5f,views));XrPosef anchor{};anchor.orientation.w=1;
 std::array<projection::Matrix,2>a{},b{};assert(projection::BuildStereoWindow(views,anchor,{1},a)&&projection::BuildStereoWindow(views,anchor,{2},b));
 for(unsigned e=0;e<2;++e){assert(std::abs(a[e][15]-b[e][15])<1e-6f);assert(std::abs(b[e][0]-2*a[e][0])<1e-6f);}
 views[0].pose.position.x+=.3f;views[1].pose.position.x+=.3f;assert(projection::BuildStereoWindow(views,anchor,{1},b));assert(b[0]!=a[0]);
 std::cout<<"OpenXR stereo window PASS: source-origin convergence, near disparity signs, zero-depth flat, scene-wide source scissor; room pose shared by all layers, size doubles without distance change\n";
}
