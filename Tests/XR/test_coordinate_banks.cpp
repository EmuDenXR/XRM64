#include "RMGXRCoordinateBanks.h"
#include "RMGXRCameraProjectionFactor.h"
#include <cassert>
#include <iostream>
using namespace rmgxr::coordinate_banks;
int main(){
Matrix floorP{2.25062561f,0.f,0.f,0.f,0.f,-3.37593079f,0.f,0.f,0.f,0.f,1.0098114f,1.f,0.f,0.f,-200.981354f,0.f},actorP{2.25062561f,0.f,0.f,0.f,0.f,-3.37593079f,0.f,0.f,0.f,0.f,1.22221375f,1.f,0.f,0.f,-2222.22217f,0.f};
const float poses[][6]={
{-2.21875f,48.f,223.3125f,-35.5f,665.5f,3573.f},
{-2.09375f,48.f,223.125f,-33.5f,665.5f,3570.f},
{-2.03125f,48.f,223.f,-32.5f,665.5f,3568.f},
{-2.f,48.f,222.96875f,-32.f,665.5f,3567.5f},
{-2.f,48.f,222.96875f,-32.f,665.5f,3567.5f},
{-1.9375f,50.875f,222.90625f,-31.f,711.5f,3566.5f},
{-1.9375f,51.8125f,222.90625f,-31.f,727.f,3566.5f},
{-1.9375f,52.78125f,222.875f,-31.f,742.f,3566.f},
{-1.90625f,53.75f,222.875f,-30.5f,757.5f,3566.f},
};
History h;unsigned frame=1;Matrix base{},anchor{};base[0]=base[5]=base[10]=base[15]=1;anchor=base;
for(const auto&pose:poses){for(unsigned i=0;i<3;++i){base[12+i]=pose[i];anchor[12+i]=pose[3+i];}h.Observe(1,frame,floorP,base,true,false);h.Observe(1,frame,actorP,anchor,false,true);if(frame>5)assert(h.Scale(1,frame,actorP,3300)==1.f/16);assert(h.Scale(1,frame,actorP,512)==1);assert(h.Scale(1,frame,floorP,300)==1);++frame;}
for(unsigned i=0;i<64;++i){h.Observe(1,frame,floorP,base,true,false);h.Observe(1,frame,actorP,anchor,false,true);assert(h.Scale(1,frame,actorP,3300)==1.f/16);++frame;}
// A later captured yaw rotates both source banks. Units must remain stable.
Matrix turnedBase{0.999755859f,0.f,0.0183105469f,0.f,0.f,1.f,0.f,0.f,-0.0183105469f,0.f,0.999755859f,0.f,-41.6044922f,48.f,223.914551f,1.f},turnedAnchor{0.999755859f,0.f,0.0183105469f,0.f,0.f,1.f,0.f,0.f,-0.0183105469f,0.f,0.999755859f,0.f,-665.671875f,665.5f,3582.63281f,1.f};
for(unsigned i=0;i<64;++i){h.Observe(1,frame,floorP,turnedBase,true,false);h.Observe(1,frame,actorP,turnedAnchor,false,true);assert(h.Scale(1,frame,actorP,3300)==1.f/16);++frame;}
assert(h.Scale(2,frame-1,actorP,3300)==1);assert(h.Scale(1,frame+10,actorP,3300)==1);
// Captured attack scene: the early ground reference persists, but the
// translated scene anchor is replaced by independently posed meshes.
Matrix attackBase{1,0,0,0,0,1,0,0,0,0,1,0,116.625f,54.71875f,222.34375f,1};
for(unsigned i=0;i<64;++i){h.Observe(1,frame,floorP,attackBase,true,false);assert(h.Scale(1,frame,actorP,3300)==1.f/16);assert(h.Scale(1,frame,actorP,512)==1);++frame;}
Matrix pitchedBase{0.953369141f,0.0729980469f,0.291259766f,0.f,0.f,0.969726562f,-0.242919922f,0.f,-0.300537109f,0.231445312f,0.924316406f,0.f,-14.9819336f,32.5834961f,117.131836f,1.f},pitchedAnchor{0.953369141f,0.0729980469f,0.291259766f,0.f,0.f,0.969726562f,-0.242919922f,0.f,-0.300537109f,0.231445312f,0.924316406f,0.f,-239.710938f,421.9375f,1899.00781f,1.f};
assert(Rigid(pitchedBase)&&SameBasis(pitchedBase,pitchedAnchor));
PlaneEvidence floorPlane;
floorPlane.Add(floorP,pitchedBase,-254.859146f,-477.177429f,551.486084f);
floorPlane.Add(floorP,pitchedBase,-20.6270485f,-432.780151f,498.942383f);
floorPlane.Add(floorP,pitchedBase,-76.7679443f,-497.631653f,575.660645f);
floorPlane.Add(floorP,pitchedBase,-20.6270485f,-432.780151f,498.942383f);
floorPlane.Add(floorP,pitchedBase,-254.859146f,-477.177429f,551.486084f);
floorPlane.Add(floorP,pitchedBase,-198.718246f,-412.325928f,474.767822f);
floorPlane.Add(floorP,pitchedBase,-432.950348f,-456.723206f,527.311523f);
floorPlane.Add(floorP,pitchedBase,-198.718246f,-412.325928f,474.767822f);
floorPlane.Add(floorP,pitchedBase,-254.859146f,-477.177429f,551.486084f);
floorPlane.Add(floorP,pitchedBase,-198.718246f,-412.325928f,474.767822f);
floorPlane.Add(floorP,pitchedBase,-432.950348f,-456.723206f,527.311523f);
floorPlane.Add(floorP,pitchedBase,-376.809448f,-391.871704f,450.593262f);
floorPlane.Add(floorP,pitchedBase,-611.041565f,-436.269012f,503.136963f);
floorPlane.Add(floorP,pitchedBase,-376.809448f,-391.871704f,450.593262f);
floorPlane.Add(floorP,pitchedBase,-432.950348f,-456.723206f,527.311523f);
floorPlane.Add(floorP,pitchedBase,-376.809448f,-391.871704f,450.593262f);
floorPlane.Add(floorP,pitchedBase,-611.041565f,-436.269012f,503.136963f);
floorPlane.Add(floorP,pitchedBase,-376.809448f,-391.871704f,450.593262f);
floorPlane.Add(floorP,pitchedBase,-554.900635f,-371.417511f,426.418701f);
floorPlane.Add(floorP,pitchedBase,-376.809448f,-391.871704f,450.593262f);
floorPlane.Add(floorP,pitchedBase,-611.041565f,-436.269012f,503.136963f);
floorPlane.Add(floorP,pitchedBase,-376.809448f,-391.871704f,450.593262f);
floorPlane.Add(floorP,pitchedBase,-554.900635f,-371.417511f,426.418701f);
floorPlane.Add(floorP,pitchedBase,-498.759735f,-306.565979f,349.700439f);
floorPlane.Add(floorP,pitchedBase,-732.991882f,-350.963287f,402.244141f);
floorPlane.Add(floorP,pitchedBase,-498.759735f,-306.565979f,349.700439f);
floorPlane.Add(floorP,pitchedBase,-554.900635f,-371.417511f,426.418701f);
floorPlane.Add(floorP,pitchedBase,-498.759735f,-306.565979f,349.700439f);
floorPlane.Add(floorP,pitchedBase,-732.991882f,-350.963287f,402.244141f);
floorPlane.Add(floorP,pitchedBase,-676.850952f,-286.111786f,325.525879f);
floorPlane.Add(floorP,pitchedBase,-913.22876f,-330.262634f,377.77832f);
floorPlane.Add(floorP,pitchedBase,-676.850952f,-286.111786f,325.525879f);
floorPlane.Add(floorP,pitchedBase,-732.991882f,-350.963287f,402.244141f);
floorPlane.Add(floorP,pitchedBase,-676.850952f,-286.111786f,325.525879f);
floorPlane.Add(floorP,pitchedBase,-913.22876f,-330.262634f,377.77832f);
floorPlane.Add(floorP,pitchedBase,-676.850952f,-286.111786f,325.525879f);
floorPlane.Add(floorP,pitchedBase,-857.08783f,-265.411133f,301.060059f);
floorPlane.Add(floorP,pitchedBase,-676.850952f,-286.111786f,325.525879f);
floorPlane.Add(floorP,pitchedBase,-913.22876f,-330.262634f,377.77832f);
floorPlane.Add(floorP,pitchedBase,-676.850952f,-286.111786f,325.525879f);
floorPlane.Add(floorP,pitchedBase,-857.08783f,-265.411133f,301.060059f);
floorPlane.Add(floorP,pitchedBase,-800.94696f,-200.559616f,224.341797f);
floorPlane.Add(floorP,pitchedBase,-1035.17896f,-244.956909f,276.885498f);
floorPlane.Add(floorP,pitchedBase,-800.94696f,-200.559616f,224.341797f);
floorPlane.Add(floorP,pitchedBase,-857.08783f,-265.411133f,301.060059f);
floorPlane.Add(floorP,pitchedBase,-800.94696f,-200.559616f,224.341797f);
floorPlane.Add(floorP,pitchedBase,-1035.17896f,-244.956909f,276.885498f);
floorPlane.Add(floorP,pitchedBase,-800.94696f,-200.559616f,224.341797f);
floorPlane.Add(floorP,pitchedBase,-979.038147f,-180.105408f,200.167236f);
floorPlane.Add(floorP,pitchedBase,-800.94696f,-200.559616f,224.341797f);
floorPlane.Add(floorP,pitchedBase,-1035.17896f,-244.956909f,276.885498f);
floorPlane.Add(floorP,pitchedBase,-800.94696f,-200.559616f,224.341797f);
floorPlane.Add(floorP,pitchedBase,-979.038147f,-180.105408f,200.167236f);
floorPlane.Add(floorP,pitchedBase,-744.129639f,-134.926788f,146.699219f);
floorPlane.Add(floorP,pitchedBase,-819.119446f,-126.314018f,136.519913f);
floorPlane.Add(floorP,pitchedBase,-744.129639f,-134.926788f,146.699219f);
floorPlane.Add(floorP,pitchedBase,-979.038147f,-180.105408f,200.167236f);
floorPlane.Add(floorP,pitchedBase,-948.206116f,-144.489624f,158.034363f);
floorPlane.Add(floorP,pitchedBase,-819.119446f,-126.314018f,136.519913f);
floorPlane.Add(floorP,pitchedBase,-979.038147f,-180.105408f,200.167236f);
floorPlane.Add(floorP,pitchedBase,-744.129639f,-134.926788f,146.699219f);
floorPlane.Add(floorP,pitchedBase,-819.119446f,-126.314018f,136.519913f);
floorPlane.Add(floorP,pitchedBase,-725.229492f,-113.094162f,120.871582f);
assert(floorPlane.Ground());
for(unsigned i=0;i<64;++i){h.Observe(1,frame,floorP,pitchedBase,true,false);h.Observe(1,frame,actorP,pitchedAnchor,false,true);assert(h.Scale(1,frame,actorP,1800)==1.f/16);++frame;}
// Other object rotation, shear, reflection and non-unit model scale cannot
// seed/refresh this camera correspondence.
assert(Rigid(turnedBase)&&SameBasis(turnedBase,turnedAnchor));
for(unsigned kind=0;kind<4;++kind){auto bad=turnedAnchor;if(kind==0)bad[0]*=2;if(kind==1)bad[4]=.01f;if(kind==2)bad[10]*=-1;if(kind==3)bad[6]=.1f;assert(!Rigid(bad));}
auto mismatched=turnedAnchor;mismatched[0]=mismatched[10]=1;mismatched[2]=mismatched[8]=0;
assert(Rigid(mismatched)&&!SameBasis(turnedBase,mismatched));
for(unsigned i=0;i<5;++i){h.Observe(1,frame,floorP,turnedBase,true,false);h.Observe(1,frame,actorP,mismatched,false,true);++frame;}
h.Observe(1,frame,floorP,turnedBase,true,false);assert(h.Scale(1,frame,actorP,3300)==1.f/16);
// Missing the ground as well invalidates continuity; a new reference must learn.
frame+=10;assert(h.Scale(1,frame,actorP,3300)==1);h.Observe(1,frame,floorP,turnedBase,true,false);assert(h.Scale(1,frame,actorP,3300)==1.f/16);
// Captured teleport lens only changes clipping coefficients. The reference
// floor and angular camera still establish the previously proved units.
auto changedClip=actorP;changedClip[10]=1.01226807f;changedClip[14]=-201.228195f;
assert(h.Scale(1,frame,changedClip,3300)==1.f/16);assert(h.Scale(1,frame,floorP,3300)==1);
auto changedFov=changedClip;changedFov[0]*=1.1f;assert(h.Scale(1,frame,changedFov,3300)==1);
// Proved relation survives an intervening different presentation camera,
// but does not normalize it without a matching reference/secondary bank.
auto menuLens=floorP;menuLens[10]=1.00061035f;menuLens[14]=-20.0061035f;
h.Observe(1,++frame,menuLens,turnedBase,true,false);assert(h.Scale(1,frame,menuLens,4000)==1);
h.Observe(1,++frame,floorP,turnedBase,true,false);assert(h.Scale(1,frame,actorP,3300)==1.f/16);
assert(h.Scale(999,frame,actorP,3300)==1);
h.Reset();assert(h.Scale(1,frame,actorP,3300)==1);
Matrix inverse;assert(rmgxr::camera::InverseCameraProjection(actorP.data(),inverse,true));auto scaled=inverse;ScaleView(scaled,1.f/16);for(unsigned i=0;i<16;++i)assert(std::abs(scaled[i]-(i%4<3?inverse[i]/16:inverse[i]))<1e-6);
h.Reset();for(unsigned i=1;i<10;++i){base[12]=anchor[12]=0;h.Observe(1,i,floorP,base,true,false);h.Observe(1,i,actorP,anchor,false,true);if(i>=3)assert(h.Scale(1,i,actorP,3300)==1.f/16);else assert(h.Scale(1,i,actorP,3300)==1);}
h.Reset();for(unsigned i=1;i<10;++i){base[12]+=1;anchor[12]=base[12]*16+20;anchor[14]=base[14]*16;h.Observe(1,i,floorP,base,true,false);h.Observe(1,i,actorP,anchor,false,true);assert(h.Scale(1,i,actorP,3300)==1);}
auto wrong=actorP;wrong[0]*=1.1f;h.Reset();for(unsigned i=1;i<10;++i){base[12]+=1;anchor[12]=base[12]*16;h.Observe(1,i,floorP,base,true,false);h.Observe(1,i,wrong,anchor,false,true);assert(h.Scale(1,i,wrong,3300)==1);}
h.Reset();assert(h.Scale(1,1,actorP,3300)==1);
std::cout<<"Coordinate banks PASS: captured proportional motion, stationary/FOV/anchor/UI/scope/expiry guards\n";
}
