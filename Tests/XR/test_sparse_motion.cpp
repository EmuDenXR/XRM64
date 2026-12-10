#include "RMGXRSparseMotion.h"
#include <cassert>
#include <iostream>
using namespace rmgxr::sparse_motion;
int main(){
 std::vector<Point>field;std::uint32_t seed=31;
 for(unsigned i=0;i<1000;++i){seed=seed*1664525+1013904223;const float x=float(seed%480);seed=seed*1664525+1013904223;field.push_back({x,float(seed%360),i+1});}
 const auto visible=[&](float angle,float panX,float panY,bool quantized=true,bool coloured=false){std::vector<Point>out;const float c=std::cos(angle),s=std::sin(angle);for(const auto&p:field){float x=std::fmod(p.x+panX+480,480)-80,y=std::fmod(p.y+panY+360,360)-60;const float dx=x-160,dy=y-120;x=c*dx-s*dy+160;y=s*dx+c*dy+120;if(quantized){x=std::floor(x);y=std::floor(y);}if(x>=8&&x<312&&y>=8&&y<232)out.push_back({x+.5f,y+.5f,coloured?p.colour:0});}return out;};
 const auto a=visible(0,0,0),b=visible(.1215f,75,5);const auto fit=Registration(a,b).Solve();assert(fit.valid&&fit.count>=80&&std::abs(std::atan2(fit.pose.s,fit.pose.c)-.1215f)<.003f&&fit.rms<1);
 Tracker tracker;assert(tracker.Update(a).valid);for(int frame=1;frame<=100;++frame){const float angle=.002f*frame;const auto f=tracker.Update(visible(angle,float(frame),float(frame)*.1f));assert(f.valid);assert(std::abs(tracker.Angle()-angle)<.005f);}
 tracker.Reset();assert(tracker.Update(visible(0,0,0,true,true)).valid);for(unsigned frame=1;frame<=700;++frame){const auto f=tracker.Update(visible(0,float(frame),0,true,true));assert(f.valid);assert(std::abs(tracker.Transform().x-float(frame))<.01f&&std::abs(tracker.Transform().y)<.01f);}
 tracker.Reset();assert(tracker.Angle()==0);assert(!Registration(std::vector<Point>(3),std::vector<Point>(4)).Solve().valid);
 auto noise=b;for(unsigned i=0;i<noise.size();++i){noise[i].x=std::fmod(i*41.17f,320.f);noise[i].y=std::fmod(i*17.31f,240.f);}assert(!Registration(a,noise).Solve().valid);
 auto scaled=a;for(auto&p:scaled){p.x*=1.2f;p.y*=1.2f;}assert(!Registration(a,scaled).Solve().valid);
 std::cout<<"Sparse source motion PASS: synthetic quantized cropped/wrapped field, large pan plus7-degree roll,100 temporal roll/pan frames plus700 wrapped-pan transform frames, reference reacquisition, reset, insufficient/noise/scale guards\n";
}
