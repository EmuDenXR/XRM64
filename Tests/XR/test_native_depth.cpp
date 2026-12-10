#include "Config.h"
#include "RMGXRSourceDepthClear.h"
#include "Graphics/CombinerProgram.cpp"
#include "RMGXRCameraProjectionFactor.h"
Config config{};
#include <cassert>
#include <iostream>
int main(){
 unsigned checks=0;Config c{};
 for(unsigned requested:{0U,1U,2U})for(const char*d:{(const char*)nullptr,"","0","1"})for(const char*n:{(const char*)nullptr,"","0","1"}){
  c.frameBufferEmulation.N64DepthCompare=requested;c.configureNativeDepth(d,n);
  const bool native=d&&*d=='1'&&n&&*n=='1';
  assert(c.nativeHardwareDepth==native&&c.effectiveN64DepthCompare()==(native?0:requested));
  assert(c.frameBufferEmulation.N64DepthCompare==requested);++checks;
 }
 c.frameBufferEmulation.N64DepthCompare=Config::dcFast;c.configureNativeDepth("1","1");
 assert(c.effectiveN64DepthCompare()==0&&c.frameBufferEmulation.N64DepthCompare==1);
 c.frameBufferEmulation.N64DepthCompare=Config::dcCompatible;
 assert(c.effectiveN64DepthCompare()==0);c.configureNativeDepth("0","1");
 assert(c.effectiveN64DepthCompare()==2&&c.frameBufferEmulation.N64DepthCompare==2);
 // Exercise the production shader option key, not a duplicate bit formula.
 config.frameBufferEmulation.N64DepthCompare=0;config.configureNativeDepth("0","0");
 const auto hardware=graphics::CombinerProgram::getShaderCombinerOptionsBits();
 for(unsigned mode:{1U,2U}){
  config.frameBufferEmulation.N64DepthCompare=mode;config.configureNativeDepth("1","1");
  assert(graphics::CombinerProgram::getShaderCombinerOptionsBits()==hardware);
  assert(config.frameBufferEmulation.N64DepthCompare==mode);
  config.configureNativeDepth("0","0");assert(graphics::CombinerProgram::getShaderCombinerOptionsBits()!=hardware);
 }
 // Sanitized source projection from the black-scene capture is already
 // supported mathematically; depth-mode rejection was a separate gate.
 const float observed[]={1.03851163f,0,.0294997767f,.0294342041f,0,1.38561118f,0,0,.0382358097f,0,-.801234722f,-.799453735f,-3.0812633f,-144.446823f,80.272377f,100.550964f};
 rmgxr::camera::Matrix recovered{};assert(rmgxr::camera::InverseCameraProjection(observed,recovered));
 // Captured projection-slot P*V with reflected rigid camera; no object bank.
 const float reflected[]={.749984741f,-.0000152587891f,.0037689209f,.00375366211f,0,.999969482f,.0075378418f,.00750732422f,-.00282287598f,-.00750732422f,1.00308228f,.999954224f,-1.04914856f,-86.7272797f,1153.61682f,1181.96753f};
 assert(!rmgxr::camera::InverseCameraProjection(reflected,recovered));
 assert(rmgxr::camera::InverseCameraProjection(reflected,recovered,true));
 // Recovered lens preserves the original clip position for an asymmetric
 // point. Object-bank recovery must still reject this reflected seed.
 rmgxr::camera::Matrix original{};std::copy(reflected,reflected+16,original.begin());
 const auto view=rmgxr::camera::Multiply(recovered,original);
 rmgxr::camera::Matrix lens{};lens[0]=1/recovered[0];lens[5]=1/recovered[5];lens[11]=1/recovered[14];
 // Recover the same full lens independently from its inverse's 2x2 Z/W block.
 lens[14]=1/recovered[11];lens[10]=recovered[15]*(-lens[11])*lens[14];
 lens[8]=recovered[12]*lens[0]*(-lens[11]);lens[9]=recovered[13]*lens[5]*(-lens[11]);
 const auto roundTrip=rmgxr::camera::Multiply(lens,view);
 for(unsigned i=0;i<16;++i)assert(std::abs(roundTrip[i]-original[i])<.002f);
 for(unsigned row=0;row<3;++row){double norm=0;for(unsigned col=0;col<3;++col)norm+=double(view[col*4+row])*view[col*4+row];assert(std::abs(norm-1)<.0002);}
 auto bad=original;bad[4]+=.25f;assert(!rmgxr::camera::InverseCameraProjection(bad.data(),recovered,true));
 bad=original;bad[2]+=.2f;assert(!rmgxr::camera::InverseCameraProjection(bad.data(),recovered,true));
 bad=original;bad[14]=2000;assert(!rmgxr::camera::InverseCameraProjection(bad.data(),recovered,true));
 bad=original;bad[0]=NAN;assert(!rmgxr::camera::InverseCameraProjection(bad.data(),recovered,true));
 // Original full source depth clears, independent of ROM and inherited P.
 using rmgxr::depth_clear::FullSourceClear;
 for(unsigned width:{320U,480U,640U})for(unsigned height:{236U,240U,360U,480U}){
  const float full=rmgxr::two_d::LogicalHeight(height);
  assert(FullSourceClear(true,width,height,width,0,0,width,full,0,0,width,full));
  assert(!FullSourceClear(false,width,height,width,0,0,width,full,0,0,width,full));
  assert(!FullSourceClear(true,width,height,64,0,0,width,full,0,0,width,full));
  assert(!FullSourceClear(true,width,height,width,0,0,width/2,full,0,0,width,full));
  assert(!FullSourceClear(true,width,height,width,0,0,width,full,2,0,width,full));
  assert(!FullSourceClear(true,width,height,width,0,0,width,full,0,0,width,full/2));++checks;
 }
 assert(!FullSourceClear(true,320,240,320,0,0,NAN,240,0,0,320,240));
 std::cout<<checks<<" native depth checks PASS: all stored modes/flags, runtime latch, settings retained and flat reload restoration\n";
}
