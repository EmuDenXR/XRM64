#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;
struct Params{SPVertex*vertices;unsigned verticesCount;const void*elements=nullptr;unsigned elementsCount=0,elementsType=0x1403;};
int main(){
 _putenv_s("RMG_XR_SHARED_2D","1");VI.width=gDP.colorImage.width=320;VI.height=240;gDP.colorImage.address=4040704;gDP.depthImageAddress=0;gSP.texture.on=1;gSP.geometryMode=524805;
 gSP.viewport.vscale[0]=gSP.viewport.vtrans[0]=160;gSP.viewport.vscale[1]=gSP.viewport.vtrans[1]=120;
 gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=320;gDP.scissor.lry=240;
 const float projection[]={2.80604553f,0,0,0,0,3.73204041f,0,0,0,0,-1.03173828f,-1,0,0,-130.031754f,0};std::copy(projection,projection+16,&gSP.matrix.projection[0][0]);
 SPVertex v[6]{};Params p{v,6};unsigned checks=0;
 const float sprites[][6]={
{-493.864014f,268.706909f,-134.690186f,447.844849f,480.757324f,592.f},
{67.3450928f,298.563232f,381.622192f,417.988525f,480.757324f,592.f},
{-381.622192f,-388.132202f,-202.035278f,-149.281616f,480.757324f,592.f},
{-213.25946f,-38.0670853f,-162.750641f,-20.1535645f,363.13916f,478.f},
{-213.25946f,-55.9806061f,-162.750641f,-38.0670853f,363.13916f,478.f},
{-213.25946f,-73.8941269f,-162.750641f,-55.9806061f,363.13916f,478.f},
{-213.25946f,-91.8076477f,-162.750641f,-73.8941269f,363.13916f,478.f},
{-193.055725f,-208.994263f,-188.566467f,-149.281616f,361.075684f,476.f},
{-214.943024f,-100.765091f,-161.067078f,18.660202f,361.075684f,476.f},
{-193.055725f,-216.458344f,-188.566467f,-156.745697f,361.075684f,476.f},
{151.526459f,-82.1048889f,218.871552f,7.46408081f,349.726562f,465.f},
{121.111389f,-157.504929f,215.614075f,-36.5611725f,349.726562f,465.f},
{-14.0302277f,-126.889374f,120.659958f,-37.3204041f,345.599609f,461.f},
{-14.0302277f,-216.458344f,120.659958f,-126.889374f,345.599609f,461.f},
{16.8362732f,-126.889374f,151.526459f,-37.3204041f,344.567871f,460.f},
{16.8362732f,-216.458344f,151.526459f,-126.889374f,344.567871f,460.f},
{103.823685f,-126.889374f,238.51387f,-37.3204041f,344.567871f,460.f},
{103.823685f,-216.458344f,238.51387f,-126.889374f,344.567871f,460.f},
{148.369659f,-0.466505051f,188.355804f,52.7150726f,339.40918f,455.f},
{150.053391f,-28.0834694f,186.672073f,20.6193886f,339.40918f,455.f},
{148.931076f,82.3850708f,199.01857f,149.001434f,339.40918f,455.f},
{149.492493f,27.1511383f,192.845062f,84.8100739f,339.40918f,455.f},
{150.404144f,58.2199669f,197.545502f,120.917969f,339.40918f,455.f},
{148.159515f,141.071533f,205.402222f,217.204346f,339.40918f,455.f},
{149.843246f,113.454575f,203.718491f,185.108658f,339.40918f,455.f},
{134.690186f,283.635071f,314.2771f,373.204041f,332.187012f,448.f},
{134.690186f,194.066101f,314.2771f,283.635071f,332.187012f,448.f},
{-319.889191f,44.7844849f,-185.199005f,134.353455f,299.171387f,416.f},
{-319.889191f,-44.7844849f,-185.199005f,44.7844849f,299.171387f,416.f},
{-244.125961f,-141.817535f,-109.435776f,-52.2485657f,292.980957f,410.f},
{-244.125961f,-231.386505f,-109.435776f,-141.817535f,292.980957f,410.f},
{134.690186f,-123.157333f,269.380371f,-33.5883636f,290.91748f,408.f},
{134.690186f,-212.726303f,269.380371f,-123.157333f,290.91748f,408.f},
{-132.024231f,-227.84079f,-92.459404f,-175.219574f,263.060547f,381.f},
{-241.460007f,-227.84079f,-201.895187f,-175.219574f,263.060547f,381.f},
{28.0604553f,-145.549576f,162.750641f,-55.9806061f,207.346664f,327.f},
{28.0604553f,-235.118546f,162.750641f,-145.549576f,207.346664f,327.f},
{-317.08313f,-164.209778f,-182.39296f,-74.6408081f,202.187973f,322.f},
{-317.08313f,-253.778748f,-182.39296f,-164.209778f,202.187973f,322.f},
{-446.161255f,313.491394f,-176.780884f,373.204041f,331.155273f,447.f},
{-446.161255f,253.778748f,-176.780884f,313.491394f,331.155273f,447.f},
};
 for(const auto&b:sprites){const unsigned ix[]={0,1,2,2,1,3};for(unsigned i=0;i<6;++i){v[i].x=ix[i]&1?b[2]:b[0];v[i].y=ix[i]&2?b[3]:b[1];v[i].z=b[4];v[i].w=b[5];v[i].a=1;}
  gDP.otherMode._u64=0x888cff00504241ULL;o::gSharedPhase.Reset();assert(!o::ScreenSpriteCanvasUI(p));o::gSharedPhase.Backdrop();
  assert(o::ScreenSpriteCanvasUI(p)&&o::SpriteCanvasActive()&&o::HudTriangles(p));++checks;
 }
 gDP.otherMode._u64=0xa0acff00000001ULL;assert(o::HudRect(46,84,78,116,true,false,false));assert(!o::SharedBackdrop(46,84,78,116,true,false,false));++checks;
 // New capture: COPY raster canvas can be HUD, with no backdrop phase.
 o::gSharedPhase.Reset();gDP.otherMode._u64=0x20acff00000001ULL;
 o::ObserveSpriteRasterCanvas(10,20,42,52,true,false);
 o::ObserveSpriteRasterCanvas(42,20,74,52,true,false);
 o::ObserveSpriteRasterCanvas(74,20,106,52,true,false);
 o::ObserveSpriteRasterCanvas(106,20,138,52,true,false);
 o::ObserveSpriteRasterCanvas(138,20,170,52,true,false);
 o::ObserveSpriteRasterCanvas(170,20,202,52,true,false);
 o::ObserveSpriteRasterCanvas(202,20,234,52,true,false);
 o::ObserveSpriteRasterCanvas(234,20,266,52,true,false);
 o::ObserveSpriteRasterCanvas(266,20,298,52,true,false);
 o::ObserveSpriteRasterCanvas(298,20,330,52,true,false);
 o::ObserveSpriteRasterCanvas(0,52,18,84,true,false);
 o::ObserveSpriteRasterCanvas(18,52,50,84,true,false);
 o::ObserveSpriteRasterCanvas(50,52,82,84,true,false);
 o::ObserveSpriteRasterCanvas(82,52,114,84,true,false);
 o::ObserveSpriteRasterCanvas(114,52,146,84,true,false);
 o::ObserveSpriteRasterCanvas(146,52,178,84,true,false);
 o::ObserveSpriteRasterCanvas(178,52,210,84,true,false);
 o::ObserveSpriteRasterCanvas(210,52,242,84,true,false);
 o::ObserveSpriteRasterCanvas(242,52,274,84,true,false);
 o::ObserveSpriteRasterCanvas(274,52,306,84,true,false);
 o::ObserveSpriteRasterCanvas(1,84,33,116,true,false);
 o::ObserveSpriteRasterCanvas(33,84,65,116,true,false);
 o::ObserveSpriteRasterCanvas(65,84,97,116,true,false);
 o::ObserveSpriteRasterCanvas(97,84,129,116,true,false);
 o::ObserveSpriteRasterCanvas(129,84,161,116,true,false);
 o::ObserveSpriteRasterCanvas(161,84,193,116,true,false);
 o::ObserveSpriteRasterCanvas(193,84,225,116,true,false);
 o::ObserveSpriteRasterCanvas(225,84,257,116,true,false);
 o::ObserveSpriteRasterCanvas(257,84,289,116,true,false);
 o::ObserveSpriteRasterCanvas(289,84,321,116,true,false);
 o::ObserveSpriteRasterCanvas(0,116,16,148,true,false);
 o::ObserveSpriteRasterCanvas(16,116,48,148,true,false);
 o::ObserveSpriteRasterCanvas(48,116,80,148,true,false);
 o::ObserveSpriteRasterCanvas(80,116,112,148,true,false);
 o::ObserveSpriteRasterCanvas(112,116,144,148,true,false);
 o::ObserveSpriteRasterCanvas(144,116,176,148,true,false);
 o::ObserveSpriteRasterCanvas(176,116,208,148,true,false);
 o::ObserveSpriteRasterCanvas(208,116,240,148,true,false);
 o::ObserveSpriteRasterCanvas(240,116,272,148,true,false);
 o::ObserveSpriteRasterCanvas(272,116,304,148,true,false);
 o::ObserveSpriteRasterCanvas(0,148,16,180,true,false);
 o::ObserveSpriteRasterCanvas(16,148,48,180,true,false);
 o::ObserveSpriteRasterCanvas(48,148,80,180,true,false);
 o::ObserveSpriteRasterCanvas(80,148,112,180,true,false);
 o::ObserveSpriteRasterCanvas(112,148,144,180,true,false);
 o::ObserveSpriteRasterCanvas(144,148,176,180,true,false);
 o::ObserveSpriteRasterCanvas(176,148,208,180,true,false);
 o::ObserveSpriteRasterCanvas(208,148,240,180,true,false);
 o::ObserveSpriteRasterCanvas(240,148,272,180,true,false);
 o::ObserveSpriteRasterCanvas(272,148,304,180,true,false);
 o::ObserveSpriteRasterCanvas(0,180,17,212,true,false);
 o::ObserveSpriteRasterCanvas(17,180,49,212,true,false);
 o::ObserveSpriteRasterCanvas(49,180,81,212,true,false);
 o::ObserveSpriteRasterCanvas(81,180,113,212,true,false);
 o::ObserveSpriteRasterCanvas(113,180,145,212,true,false);
 o::ObserveSpriteRasterCanvas(145,180,177,212,true,false);
 o::ObserveSpriteRasterCanvas(177,180,209,212,true,false);
 o::ObserveSpriteRasterCanvas(209,180,241,212,true,false);
 o::ObserveSpriteRasterCanvas(241,180,273,212,true,false);
 o::ObserveSpriteRasterCanvas(273,180,305,212,true,false);
 o::ObserveSpriteRasterCanvas(0,212,17,244,true,false);
 o::ObserveSpriteRasterCanvas(17,212,49,244,true,false);
 o::ObserveSpriteRasterCanvas(49,212,81,244,true,false);
 o::ObserveSpriteRasterCanvas(81,212,113,244,true,false);
 o::ObserveSpriteRasterCanvas(113,212,145,244,true,false);
 o::ObserveSpriteRasterCanvas(145,212,177,244,true,false);
 o::ObserveSpriteRasterCanvas(177,212,209,244,true,false);
 o::ObserveSpriteRasterCanvas(209,212,241,244,true,false);
 o::ObserveSpriteRasterCanvas(241,212,273,244,true,false);
 o::ObserveSpriteRasterCanvas(273,212,305,244,true,false);
 assert(!o::gSharedPhase.background&&o::SpriteRasterCanvasActive());++checks;
 const float overscan[][6]={
{572.43335f,223.922424f,2009.12866f,238.850586f,332.187012f,448.f},
{572.43335f,208.994263f,2009.12866f,223.922424f,332.187012f,448.f},
{572.43335f,194.066101f,2009.12866f,208.994263f,332.187012f,448.f},
{572.43335f,179.137939f,2009.12866f,194.066101f,332.187012f,448.f},
{572.43335f,164.209778f,2009.12866f,179.137939f,332.187012f,448.f},
{572.43335f,149.281616f,2009.12866f,164.209778f,332.187012f,448.f},
{-864.262024f,223.922424f,572.433289f,238.850586f,332.187012f,448.f},
{-864.262024f,208.994263f,572.433289f,223.922424f,332.187012f,448.f},
{-864.262024f,194.066101f,572.433289f,208.994263f,332.187012f,448.f},
{-864.262024f,179.137939f,572.433289f,194.066101f,332.187012f,448.f},
{-864.262024f,164.209778f,572.433289f,179.137939f,332.187012f,448.f},
{-864.262024f,149.281616f,572.433289f,164.209778f,332.187012f,448.f},
{-628.554199f,-44.7844849f,-269.380371f,14.9281616f,431.233887f,544.f},
{-628.554199f,-104.497131f,-269.380371f,-44.7844849f,398.218262f,512.f},
{-628.554199f,-164.209778f,-269.380371f,-104.497131f,365.202637f,480.f},
{-628.554199f,-223.922424f,-269.380371f,-164.209778f,332.187012f,448.f},
{-628.554199f,-283.635071f,-269.380371f,-223.922424f,299.171387f,416.f},
{-628.554199f,-343.347717f,-269.380371f,-283.635071f,282.663574f,400.f},
{-269.380371f,-44.7844849f,89.793457f,14.9281616f,431.233887f,544.f},
{-269.380371f,-104.497131f,89.793457f,-44.7844849f,398.218262f,512.f},
{-269.380371f,-164.209778f,89.793457f,-104.497131f,365.202637f,480.f},
{-269.380371f,-223.922424f,89.793457f,-164.209778f,332.187012f,448.f},
{-269.380371f,-283.635071f,89.793457f,-223.922424f,299.171387f,416.f},
{-269.380371f,-343.347717f,89.793457f,-283.635071f,282.663574f,400.f},
{89.793457f,-44.7844849f,448.967285f,14.9281616f,431.233887f,544.f},
{89.793457f,-104.497131f,448.967285f,-44.7844849f,398.218262f,512.f},
{89.793457f,-164.209778f,448.967285f,-104.497131f,365.202637f,480.f},
{89.793457f,-223.922424f,448.967285f,-164.209778f,332.187012f,448.f},
{89.793457f,-283.635071f,448.967285f,-223.922424f,299.171387f,416.f},
{89.793457f,-343.347717f,448.967285f,-283.635071f,282.663574f,400.f},
{448.967285f,-44.7844849f,808.141113f,14.9281616f,431.233887f,544.f},
{448.967285f,-104.497131f,808.141113f,-44.7844849f,398.218262f,512.f},
{448.967285f,-164.209778f,808.141113f,-104.497131f,365.202637f,480.f},
{448.967285f,-223.922424f,808.141113f,-164.209778f,332.187012f,448.f},
{448.967285f,-283.635071f,808.141113f,-223.922424f,299.171387f,416.f},
{448.967285f,-343.347717f,808.141113f,-283.635071f,282.663574f,400.f},
{-269.380371f,-104.497131f,-179.586914f,14.9281616f,398.218262f,512.f},
{471.415649f,-167.941818f,606.105835f,-78.3728485f,334.250488f,450.f},
{471.415649f,-257.510803f,606.105835f,-167.941818f,334.250488f,450.f},
{504.361023f,-127.856552f,567.548401f,-43.8173065f,334.250488f,450.f},
{-123.466003f,-194.066101f,56.1209106f,-74.6408081f,332.187012f,448.f},
{-123.466003f,-313.491394f,56.1209106f,-194.066101f,332.187012f,448.f},
{493.864014f,-283.635071f,583.657471f,-164.209778f,299.171387f,416.f},
{134.690186f,-283.635071f,224.483643f,-164.209778f,299.171387f,416.f},
{-583.657471f,-238.850586f,-314.2771f,-179.137939f,274.409668f,392.f},
{-583.657471f,-298.563232f,-314.2771f,-238.850586f,274.409668f,392.f},
{-583.657471f,-358.275879f,-314.2771f,-298.563232f,274.409668f,392.f},
{235.707825f,74.6408081f,482.639832f,149.281616f,216.632309f,336.f},
{235.707825f,0.f,482.639832f,74.6408081f,216.632309f,336.f},
{235.707825f,-74.6408081f,482.639832f,0.f,216.632309f,336.f},
{235.707825f,-149.281616f,482.639832f,-74.6408081f,216.632309f,336.f},
{235.707825f,-223.922424f,482.639832f,-149.281616f,216.632309f,336.f},
{235.707825f,-268.706909f,482.639832f,-223.922424f,216.632309f,336.f},
};
 gDP.otherMode._u64=0x88acff00504241ULL;
 for(const auto&b:overscan){const unsigned ix[]={0,1,2,2,1,3};for(unsigned i=0;i<6;++i){v[i].x=ix[i]&1?b[2]:b[0];v[i].y=ix[i]&2?b[3]:b[1];v[i].z=b[4];v[i].w=b[5];v[i].a=1;}
  assert(o::ScreenSpriteCanvasUI(p)&&o::SpriteCanvasActive()&&o::HudTriangles(p));++checks;
 }
 const auto coveredPhase=o::gSharedPhase;o::gSharedPhase.Reset();gDP.otherMode._u64=0x20acff00000001ULL;
 for(unsigned y=0;y<5;++y)o::ObserveSpriteRasterCanvas(10,20+y*32,42,52+y*32,true,false);assert(!o::SpriteRasterCanvasActive());++checks;
 o::gSharedPhase=coveredPhase;
 const auto savedSP=gSP;const auto savedDP=gDP;const auto savedPhase=o::gSharedPhase;
 const auto reset=[&]{gSP=savedSP;gDP=savedDP;o::gSharedPhase=savedPhase;gDP.otherMode._u64=0x888cff00504241ULL;};reset();
 o::gSharedPhase.World();assert(!o::ScreenSpriteCanvasUI(p)&&!o::SpriteCanvasActive());++checks;reset();
 gDP.otherMode.depthCompare=1;assert(!o::ScreenSpriteCanvasUI(p));++checks;reset();gDP.otherMode.depthUpdate=1;assert(!o::ScreenSpriteCanvasUI(p));++checks;reset();
 gSP.geometryMode|=G_LIGHTING;assert(!o::ScreenSpriteCanvasUI(p));++checks;reset();
 gDP.colorImage.address=gDP.depthImageAddress;assert(!o::ScreenSpriteCanvasUI(p));++checks;reset();
 gDP.colorImage.address+=1024;assert(!o::SpriteCanvasActive());++checks;reset();
 gSP.matrix.projection[0][3]=.1f;assert(!o::ScreenSpriteCanvasUI(p));++checks;reset();
 const auto original=v[0];v[0].w+=1;assert(!o::ScreenSpriteCanvasUI(p));++checks;v[0]=original;v[0].z+=1;assert(!o::ScreenSpriteCanvasUI(p));++checks;v[0]=original;
 v[0].x+=1;assert(!o::ScreenSpriteCanvasUI(p));++checks;v[0]=original;
 o::gSharedPhase.Reset();assert(!o::SpriteCanvasActive());++checks;
 std::cout<<checks<<" screen sprite stage checks PASS:41 captured sprite bounds/depth planes, foreground raster stays same HUD in painter order; world/depth/lens/shape/target/scope/reset guards\n";
}
