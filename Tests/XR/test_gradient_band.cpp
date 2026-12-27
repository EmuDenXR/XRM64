#include <cassert>
#include <iostream>
#include "RMGXRNativeOverlayPolicy.h"
#include "RMGXRDirectProjectionShader.h"
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI{};u8*RDRAM=nullptr;u8*HEADER=nullptr;u32 RDRAMSize=0;
struct V {float x,y,z=0,w=1,r=.2f,g=.4f,b=.8f,a=1;unsigned modify=0;};
struct FakeCombiner{
 std::uint64_t mux=0;
 const FakeCombiner& getKey()const{return *this;}
 std::uint64_t getMux()const{return mux;}
 bool textured=true;bool usesTexture()const{return textured;}};
struct P {V*vertices;unsigned verticesCount;void*elements=nullptr;unsigned elementsCount=0,elementsType=0;FakeCombiner*combiner=nullptr;};
int main(){
 _putenv_s("RMG_XR_DK64_SKY_WORLD","1");
 _putenv_s("RMG_XR_SHARED_2D","1");_putenv_s("RMG_XR_LEGACY_2D","0");VI.width=320;VI.height=240;
 gDP.colorImage.width=320;gDP.colorImage.address=1;gDP.depthImageAddress=2;gDP.scissor={};gDP.scissor.lrx=320;gDP.scissor.lry=240;
 auto*p=&gSP.matrix.projection[0][0];p[0]=.00624084473f;p[5]=.00833129883f;p[10]=-.399993896f;p[12]=p[13]=p[14]=-1;p[15]=1;
 gDP.otherMode._u64=0x882cff0f0a4000ULL;gDP.combine.mux=0x38fffffffffe793cULL;gSP.geometryMode=8389124;
 // The matching live branch requires both the raw 56-bit RDP mux
 // and the decorated GL program key. A partial match must never take it.
 {
  const auto mode=gDP.otherMode._u64; const auto mux=gDP.combine.mux;
  const auto geom=gSP.geometryMode;
  std::uint32_t hdr[8]{};hdr[4]=0xec58eabf;hdr[5]=0xad7c7169;
  HEADER=reinterpret_cast<u8*>(hdr);
  gDP.otherMode._u64=0x00882c0f00552048ULL;gSP.geometryMode=0x00200004u;
  gDP.combine.mux=0x00fffffffffe793cULL;
  V sky[]={{-2,-3},{2,-3},{-2,3},{2,-3},{2,3},{-2,3}};
  for(auto&x:sky){x.z=.000457763672f;x.modify=0xff000000U;}
  FakeCombiner key;key.textured=false;key.mux=0x38fffffffffe793cULL;
  P face{sky,6,nullptr,0,0,&key};
  auto matched=[&]{return rmgxr::overlay::GradientBackdrop(face,true).dk64World;};
  assert(matched());
  // The same opaque overscan geometry must work without a game identity.
  for(auto&v:sky)if(v.y>0)v.r=.9f;
  // A broad gradient has no horizon. A narrow band needs two full-width
  // edges and a vertical color change. Neither the palette nor ROM matters.
  float horizon=5;
  assert(rmgxr::gradient::SurroundMesh(face,horizon)&&horizon==0);
  V layered[18];
  auto pair=[&](int at,float bottom,float top,float lo,float hi){
   V v[]={{-2,bottom},{2,bottom},{-2,top},{2,bottom},{2,top},{-2,top}};
   for(auto&x:v){x.r=x.y==bottom?lo:hi;layered[at++]=x;}
  };
  for(float row:{.31f,-.2f}){
   pair(0,-2,row-.08f,.05f,.1f);pair(6,row-.08f,row+.08f,.1f,.8f);pair(12,row+.08f,2,.8f,.9f);
   P tiered{layered,18};
   assert(rmgxr::gradient::SurroundMesh(tiered,horizon)&&std::abs(horizon-row)<.0001f);
   layered[10].r=.4f;
   assert(rmgxr::gradient::SurroundMesh(tiered,horizon)&&horizon==0);
  }
  auto surround=[&]{return rmgxr::overlay::GradientBackdrop(face,true).surround;};
  assert(surround());
  HEADER=nullptr;
  const auto dkMode=gDP.otherMode._u64;
  gDP.otherMode._u64=0;
  assert(!matched()&&surround());
  gSP.texture.on=1;assert(!surround());gSP.texture.on=0;
  key.textured=true;assert(!surround());key.textured=false;
  gDP.otherMode.depthCompare=1;assert(!surround());gDP.otherMode._u64=0;
  sky[4].a=.6f;assert(!surround());sky[4].a=1;
  sky[0].w=0;assert(!surround());sky[0].w=1;
  const auto saved=sky[4];sky[4]=sky[3];assert(!surround());sky[4]=saved;
  rmgxr::overlay::gSharedPhase.World();assert(!surround());rmgxr::overlay::gSharedPhase.Reset();
  assert(surround());
  HEADER=reinterpret_cast<u8*>(hdr);gDP.otherMode._u64=dkMode;
  key.mux^=1;assert(!matched());key.mux^=1;
  ++hdr[5];assert(!matched());--hdr[5];
  gDP.combine.mux^=1;assert(!matched());gDP.combine.mux^=1;
  sky[0].modify=0;assert(!matched());sky[0].modify=0xff000000U;
  assert(!rmgxr::overlay::GradientBackdrop(face,false).dk64World);
  gDP.otherMode._u64=mode;gDP.combine.mux=mux;gSP.geometryMode=geom;HEADER=nullptr;
 }
 const float h=.216369628f;V v[]={{-1,h},{1,h},{-1,1},{1,h},{1,1},{-1,1}};for(auto&x:v)if(x.y==1)x.r=.1f;P mesh{v,6};
 assert(rmgxr::overlay::SharedBackdropTriangles(mesh));auto band=rmgxr::overlay::GradientBackdrop(mesh,true);assert(band.active&&band.low==h&&band.high==1);
 const auto mode=gDP.otherMode._u64;assert(gDP.otherMode._u64==mode);
 const auto mux=gDP.combine.mux;gDP.combine.mux=0x38fffffffffdf2f9ULL;assert(!rmgxr::overlay::GradientBackdrop(mesh,true).active);gDP.combine.mux=mux;
 v[1].r=.7f;assert(!rmgxr::overlay::GradientBackdrop(mesh,true).active);v[1].r=.2f;
 v[0].a=.5f;assert(!rmgxr::overlay::GradientBackdrop(mesh,true).active);v[0].a=1;
 v[0].modify=1;assert(!rmgxr::overlay::GradientBackdrop(mesh,true).active);v[0].modify=0;
 gSP.geometryMode|=G_FOG;assert(!rmgxr::overlay::GradientBackdrop(mesh,true).active);gSP.geometryMode=8389124;
 gDP.otherMode.depthCompare=1;assert(!rmgxr::overlay::GradientBackdrop(mesh,true).active);gDP.otherMode._u64=mode;
 gDP.scissor.ulx=20;assert(!rmgxr::overlay::GradientBackdrop(mesh,true).active);gDP.scissor.ulx=0;
 rmgxr::overlay::gSharedPhase.World();assert(!rmgxr::overlay::GradientBackdrop(mesh,true).active);rmgxr::overlay::gSharedPhase.Reset();
 v[0].x=-.5f;assert(!rmgxr::overlay::GradientBackdrop(mesh,true).active);
 _putenv_s("RMG_XR_DIRECT_EYES","1");
 const std::string textureShader="#version 330 core\nout vec4 fragColor;void main(){fragColor=vec4(1);}";
 const auto wrapped=rmgxr::DirectProjectionFragment(textureShader);assert(wrapped.find("uRMGXRGradientEnabled")==std::string::npos&&wrapped.find("fragColor=vec4(1)")!=std::string::npos);
 _putenv_s("RMG_XR_DIRECT_EYES","0");assert(rmgxr::DirectProjectionFragment(textureShader)==textureShader);_putenv_s("RMG_XR_DIRECT_EYES","1");
 const auto rect=rmgxr::DirectProjectionVertex("#version 330 core\nuniform vec4 aRectPosition;void main(){gl_Position=aRectPosition;}");assert(rect.find("uRMGXRGradient")==std::string::npos&&rect.find("uRMGXRCloud")==std::string::npos);
 assert(rmgxr::DirectProjectionFragment(textureShader,true).find("uRMGXRGradientEnabled")!=std::string::npos);
 V cloud[]={{.85f,.3f},{1.15f,.3f},{.85f,.5f},{1.15f,.3f},{1.15f,.5f},{.85f,.5f}};FakeCombiner combiner;P sprite{cloud,6,nullptr,0,0,&combiner};
 gSP.geometryMode=8397316;gDP.otherMode._u64=0x882cff00504240ULL;
 assert(!rmgxr::overlay::SkySprite(sprite,true).cloud);rmgxr::overlay::gSharedPhase.sky=true;
 assert(rmgxr::overlay::SkySprite(sprite,true).cloud);combiner.textured=false;assert(!rmgxr::overlay::SkySprite(sprite,true).cloud);combiner.textured=true;
 _putenv_s("RMG_XR_EXPERIMENTAL_CLOUD_OVERSCAN","1");gSP.texture.on=1;
 V outside[]={{1.2f,.5f},{1.6f,.5f},{1.2f,.76f}};for(const auto&v:outside)assert(v.x>v.w);assert(rmgxr::overlay::KeepSkyTriangle(outside[0],outside[1],outside[2],true));assert(!rmgxr::overlay::KeepSkyTriangle(outside[0],outside[1],outside[2],false));
 outside[1].modify=1;assert(!rmgxr::overlay::KeepSkyTriangle(outside[0],outside[1],outside[2],true));outside[1].modify=0;auto point=outside[2];outside[2]=outside[0];assert(!rmgxr::overlay::KeepSkyTriangle(outside[0],outside[1],outside[2],true));outside[2]=point;
 gSP.texture.on=0;assert(!rmgxr::overlay::KeepSkyTriangle(outside[0],outside[1],outside[2],true));gSP.texture.on=1;gDP.otherMode.depthCompare=1;assert(!rmgxr::overlay::KeepSkyTriangle(outside[0],outside[1],outside[2],true));gDP.otherMode.depthCompare=0;gDP.otherMode.depthUpdate=1;assert(!rmgxr::overlay::KeepSkyTriangle(outside[0],outside[1],outside[2],true));gDP.otherMode.depthUpdate=0;
 rmgxr::overlay::gSharedPhase.World();assert(!rmgxr::overlay::KeepSkyTriangle(outside[0],outside[1],outside[2],true));rmgxr::overlay::gSharedPhase.Reset();rmgxr::overlay::gSharedPhase.sky=true;
for(auto&v:cloud)v.y+=.7f;auto upper=rmgxr::overlay::SkySprite(sprite,true);assert(upper.cloud&&upper.sprite[3]>1.19f);
 for(auto&v:cloud)v.x+=2;assert(rmgxr::overlay::SkySprite(sprite,true).cloud);for(auto&v:cloud)v.x-=2;
 V batch[12];for(unsigned i=0;i<12;++i){batch[i]=cloud[i%6];if(i>=6)batch[i].x-=1;};P multiple{batch,12,nullptr,0,0,&combiner};auto batched=rmgxr::overlay::SkySprite(multiple,true);assert(batched.cloud&&batched.cloudSprites==2);batch[8]=batch[6];assert(!rmgxr::overlay::SkySprite(multiple,true).cloud);
 auto saved=cloud[2];cloud[2]=cloud[0];assert(!rmgxr::overlay::SkySprite(sprite,true).cloud);cloud[2]=saved;
 for(auto&v:cloud)v.y-=.7f;_putenv_s("RMG_XR_EXPERIMENTAL_CLOUD_OVERSCAN","0");assert(!rmgxr::overlay::KeepSkyTriangle(outside[0],outside[1],outside[2],true));assert(!rmgxr::overlay::SkySprite(multiple,true).cloud);for(auto&v:cloud)v.y+=.7f;assert(!rmgxr::overlay::SkySprite(sprite,true).cloud);for(auto&v:cloud)v.y-=.7f;
 rmgxr::overlay::gSharedPhase.World();assert(!rmgxr::overlay::SkySprite(sprite,true).cloud);rmgxr::overlay::gSharedPhase.Reset();assert(!rmgxr::overlay::SkySprite(sprite,true).cloud);
 std::cout<<"Generic shade gradient PASS: sanitized observed band/mode; no ROM key; texture combiner, horizontal detail, alpha, modified coordinates, fog/depth, scissor, late world and narrow bands excluded; scoped evidence/source state retained\n";
}
