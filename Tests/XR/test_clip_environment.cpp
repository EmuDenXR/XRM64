#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRNativeClipPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};RSPInfo RSP{};Config config{};VIInfo VI;
u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
int main(){
 using namespace rmgxr;
 _putenv_s("RMG_XR_NATIVE_UNCLIPPED","1");
 _putenv_s("RMG_XR_NATIVE_CAMERA","1");_putenv_s("RMG_XR_DIRECT_EYES","1");
 config.frameBufferEmulation.N64DepthCompare=Config::dcDisable;
 auto&p=gSP.matrix.projection;p[0][0]=1.3f;p[1][1]=1.7f;
 p[2][2]=-1.002f;p[2][3]=-1;p[3][2]=-20;
 SPVertex a{},b{},c{};a.w=b.w=c.w=1;
 assert(clip_policy::Triangle(a,b,c));
 assert(stereo_window::Set(1,2));assert(!clip_policy::Requested()&&!clip_policy::Triangle(a,b,c));assert(stereo_window::Set(0,2));assert(clip_policy::Triangle(a,b,c));
 frame_environment::Local().Activate();assert(clip_policy::Requested());
 _putenv_s("RMG_XR_NATIVE_UNCLIPPED","0");
 for(unsigned i=0;i<20000;++i)assert(clip_policy::Triangle(a,b,c));
 b.modify=MODIFY_XY;assert(!clip_policy::Triangle(a,b,c));b.modify=0;
 RSP.LLE=true;assert(!clip_policy::Requested());RSP.LLE=false;
 config.frameBufferEmulation.N64DepthCompare=Config::dcFast;
 assert(!clip_policy::Requested());config.frameBufferEmulation.N64DepthCompare=Config::dcDisable;
 frame_environment::Local().NextFrame();assert(!clip_policy::Requested());
 _putenv_s("RMG_XR_NATIVE_UNCLIPPED","1");frame_environment::Local().Reset();
 assert(clip_policy::Requested());
 // Forced camera geometry must reach the existing raw eye-before-desktop
 // clip path, while modified raster UI and stale/foreign lenses stay out.
 _putenv_s("RMG_XR_GENERIC_PROJECTION","1");std::fill(&p[0][0],&p[0][0]+16,0);
 const auto id=[](){camera::Matrix m{};m[0]=m[5]=m[10]=m[15]=1;return m;}();
 auto lens=id;lens[0]=1.3f;lens[5]=1.7f;lens[10]=-1.002f;lens[11]=-1;lens[14]=-20;lens[15]=0;
 camera::Matrix inverse{};gDP.colorImage.address=0x300000;gDP.colorImage.width=480;gDP.depthImageAddress=0;
 const std::uint64_t scope=(std::uint64_t(gDP.colorImage.address)<<32)|480;
 gSP.matrix.rmgxrForcedCombined=true;assert(!clip_policy::Requested());
 assert(camera::gForcedProjection.Resolve(&p[0][0],lens.data(),id.data(),true,false,scope,inverse));
 assert(clip_policy::Requested()&&clip_policy::Triangle(a,b,c));
 p[3][3]=1;assert(!clip_policy::Requested());p[3][3]=0;assert(clip_policy::Requested());
 SPVertex vertices[]={a,b,c};u16 indices[]={0,1,2};assert(clip_policy::Batch(vertices,3,indices,3));
 for(unsigned i=0;i<20000;++i)assert(clip_policy::Triangle(a,b,c));
 b.modify=MODIFY_Z;assert(!clip_policy::Triangle(a,b,c));b.modify=0;
 vertices[0].modify=MODIFY_XY;assert(!clip_policy::Batch(vertices,3,indices,3));vertices[0].modify=0;
 indices[2]=3;assert(!clip_policy::Batch(vertices,3,indices,3));indices[2]=2;
 ++gDP.colorImage.address;assert(!clip_policy::Requested());--gDP.colorImage.address;
 --gDP.colorImage.width;assert(!clip_policy::Requested());++gDP.colorImage.width;
 gDP.depthImageAddress=gDP.colorImage.address;assert(!clip_policy::Requested());gDP.depthImageAddress=0;
 gSP.changed|=CHANGED_MATRIX;assert(!clip_policy::Requested());gSP.changed&=~CHANGED_MATRIX;
 gSP.matrix.rmgxrForcedCombined=false;assert(!clip_policy::Requested());gSP.matrix.rmgxrForcedCombined=true;
 _putenv_s("RMG_XR_GENERIC_PROJECTION","0");assert(!clip_policy::Requested());_putenv_s("RMG_XR_GENERIC_PROJECTION","1");
 RSP.LLE=true;assert(!clip_policy::Requested());RSP.LLE=false;
 config.frameBufferEmulation.N64DepthCompare=Config::dcFast;assert(!clip_policy::Requested());config.frameBufferEmulation.N64DepthCompare=Config::dcDisable;
 assert(clip_policy::Requested());camera::gForcedProjection.EndFrame();assert(!clip_policy::Requested());
 // DMA-bank combined cameras use identity P, with the same verified-lens
 // admission and no recovery work in the per-triangle guard.
 std::copy(id.begin(),id.end(),&p[0][0]);gSP.matrix.rmgxrForcedCombined=false;gSP.matrix.modelViewi=1;
 gSP.matrix.rmgxrDmaMatrix[1]=true;
 assert(camera::gForcedProjection.ResolveDma(id.data(),lens.data(),lens.data(),true,false,scope,inverse));
 assert(clip_policy::Requested());
 for(unsigned i=0;i<20000;++i)assert(clip_policy::Triangle(a,b,c));
 gSP.matrix.rmgxrDmaMatrix[1]=false;assert(!clip_policy::Requested());gSP.matrix.rmgxrDmaMatrix[1]=true;
 gSP.changed|=CHANGED_MATRIX;assert(!clip_policy::Requested());gSP.changed&=~CHANGED_MATRIX;
 ++gDP.colorImage.address;assert(!clip_policy::Requested());--gDP.colorImage.address;
 camera::gForcedProjection.EndFrame();assert(!clip_policy::Requested());gSP.matrix.rmgxrDmaMatrix[1]=false;
 // Exact original affine products admit the verified batch even if the
 // global last-camera candidate has been reset. No parent recovery per vertex.
 auto local=id;local[0]=local[5]=local[10]=.2f;local[12]=40;local[14]=-200;
 const auto product=camera::Multiply(lens,local);gSP.matrix.rmgxrDmaMatrix[1]=true;
 assert(camera::gForcedProjection.RememberDmaProduct(1,lens.data(),local.data(),product.data(),scope));
 std::copy(product.begin(),product.end(),&gSP.matrix.combined[0][0]);
 assert(camera::gForcedProjection.CaptureDma(id.data(),product.data(),product.data(),true,scope));assert(!camera::gForcedProjection.Ready());
 assert(clip_policy::Requested());for(unsigned i=0;i<20000;++i)assert(clip_policy::Triangle(a,b,c));
 gSP.matrix.combined[0][0]+=.001f;assert(!clip_policy::Requested());std::copy(product.begin(),product.end(),&gSP.matrix.combined[0][0]);
 camera::gForcedProjection.EndFrame();assert(!clip_policy::Requested());gSP.matrix.rmgxrDmaMatrix[1]=false;
 // Scaled, centred DMA environment admits eye-before-desktop clipping without
 // becoming a valid world lens; exact frame/target/matrix and no-depth guards.
 const camera::Matrix skyBank{-.366836548f,-.0771484375f,-.410705566f,-.41015625f,-.00947570801f,.861724854f,-.0490722656f,-.0490112305f,-.535873413f,.0375823975f,.282028198f,.281646729f,.000640869141f,-.000122070312f,-20.0132904f,.000137329102f};
 std::copy(id.begin(),id.end(),&p[0][0]);std::copy(skyBank.begin(),skyBank.end(),&gSP.matrix.combined[0][0]);std::copy(skyBank.begin(),skyBank.end(),&gSP.matrix.modelView[1][0][0]);gSP.matrix.modelViewi=1;gSP.matrix.rmgxrDmaMatrix[1]=true;gSP.geometryMode=74244;gDP.otherMode.depthCompare=gDP.otherMode.depthUpdate=0;VI.width=gDP.colorImage.width=320;VI.height=240;gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;
 const auto skyScope=(uint64_t(gDP.colorImage.address)<<32)|320;assert(!camera::gForcedProjection.CaptureDma(id.data(),skyBank.data(),skyBank.data(),true,skyScope));assert(!camera::gForcedProjection.Ready());assert(clip_policy::Requested()&&clip_policy::Triangle(a,b,c));
 gDP.otherMode.depthCompare=1;assert(!clip_policy::Requested());gDP.otherMode.depthCompare=0;gSP.geometryMode|=G_ZBUFFER;assert(!clip_policy::Requested());gSP.geometryMode=74244;gSP.viewport.vscale[0]=100;assert(!clip_policy::Requested());gSP.viewport.vscale[0]=160;gSP.matrix.combined[0][0]+=.001f;assert(!clip_policy::Requested());gSP.matrix.combined[0][0]=skyBank[0];++gDP.colorImage.address;assert(!clip_policy::Requested());--gDP.colorImage.address;camera::gForcedProjection.EndFrame();assert(!clip_policy::Requested());gSP.matrix.rmgxrDmaMatrix[1]=false;
 // Renderer depth selection, not the saved preference, controls XR admission.
 std::copy(lens.begin(),lens.end(),&p[0][0]);config.frameBufferEmulation.N64DepthCompare=Config::dcFast;
 assert(!clip_policy::Requested());config.configureNativeDepth("1","1");
 assert(clip_policy::Requested()&&config.frameBufferEmulation.N64DepthCompare==Config::dcFast);
 config.configureNativeDepth("0","1");assert(!clip_policy::Requested());
 config.frameBufferEmulation.N64DepthCompare=Config::dcDisable;
 _putenv_s("RMG_XR_NATIVE_CAMERA","0");assert(!clip_policy::Requested());
 std::cout<<"Triangle admission settings PASS: 40000 ordinary/forced admissions, zero-P and scoped verified lens, stale/frame/target/modified/LLE/depth guards retained\n";
}
