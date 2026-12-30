#include "RMGXRMixedRasterSky.h"
#include "RMGXRTelephotoFit.h"
#include "RMGXRFarCanvas.h"
#include "RMGXROffsetSky.h"
inline ::rmgxr::offset_sky::Tracker gOffsetSky;
inline ::rmgxr::environment_mesh::Tracker gEnvironmentMeshes;
inline ::rmgxr::cylindrical_sky::Tracker gCylindricalSky;
inline ::rmgxr::projective_sky::Tracker gProjectiveSkyTracker;
inline ::rmgxr::projective_sky::Plane gProjectiveSkyPlane;
inline bool gProjectiveSkyDraw=false;
inline bool ProjectiveSkyTrial(){const char*v=::rmgxr::frame_environment::Get(::rmgxr::frame_environment::Key::PROJECTIVE_SKY);return v&&v[0]=='1';}
inline bool gCameraBackdropDraw=false;
inline bool gFiniteSkyDraw=false;
inline bool gEnvironmentDraw=false,gEnvironmentDmaDraw=false,gEnvironmentCanvasDraw=false,gEnvironmentRasterCanvasDraw=false;
inline std::array<float,4> gEnvironmentCanvasBounds{};
inline float gEnvironmentCanvasPhase=0;
inline std::array<float,2>gEnvironmentCanvasLens{};
inline std::array<float,2>gEnvironmentCanvasRoll{1,0};
inline camera::Matrix gEnvironmentDmaInverse{};
inline const std::array<::rmgxr::cylindrical_sky::Point,3>*gCylindricalCapTriangle=nullptr;
inline const std::array<::rmgxr::mixed_raster::LiveVertex,6>*gCylindricalCapSample=nullptr;
struct EnvironmentProof {bool finiteSky=false;bool capFill=false;std::array<::rmgxr::cylindrical_sky::Point,3>cap{};bool expanded=false;std::array<::rmgxr::mixed_raster::LiveVertex,6>live{};bool cameraBackdrop=false;bool active=false,dma=false,canvas=false,raster=false,projective=false,opaque=false,opaqueLive=false,poleFill=false,periodic=false;::rmgxr::projective_sky::Plane plane{};float phase=0;std::array<float,4> bounds{};std::array<float,2>roll{1,0};std::array<float,2>lens{};camera::Matrix inverse{};EnvironmentProof(bool accepted=false):active(accepted){}operator bool()const{return active;}};
struct EnvironmentDrawScope {
 bool previousFiniteSky=gFiniteSkyDraw;
 std::array<::rmgxr::cylindrical_sky::Point,3>cap{};
 const std::array<::rmgxr::cylindrical_sky::Point,3>*previousCap=gCylindricalCapTriangle;
 const std::array<::rmgxr::mixed_raster::LiveVertex,6>*previousCapSample=gCylindricalCapSample;
 std::array<::rmgxr::mixed_raster::LiveVertex,6>live{};
 const std::array<::rmgxr::mixed_raster::LiveVertex,6>*previousLive=::rmgxr::mixed_raster::liveVertices;
 bool previousOpaqueLive=::rmgxr::mixed_raster::opaqueLive;
 bool previousOpaque=::rmgxr::mixed_raster::opaqueCapture,previousPoleFill=::rmgxr::mixed_raster::poleFill,previousPeriodic=::rmgxr::mixed_raster::periodicRaster;
 std::array<float,2>previousLens=gEnvironmentCanvasLens;
 bool previousCameraBackdrop=gCameraBackdropDraw;
 bool previousProjective=gProjectiveSkyDraw;::rmgxr::projective_sky::Plane previousPlane=gProjectiveSkyPlane;
 bool previous,previousDma,previousCanvas,previousRaster;float previousPhase;std::array<float,4> previousBounds;std::array<float,2>previousRoll;camera::Matrix previousInverse;
 explicit EnvironmentDrawScope(EnvironmentProof proof):previous(gEnvironmentDraw),previousDma(gEnvironmentDmaDraw),previousCanvas(gEnvironmentCanvasDraw),previousRaster(gEnvironmentRasterCanvasDraw),previousPhase(gEnvironmentCanvasPhase),previousBounds(gEnvironmentCanvasBounds),previousRoll(gEnvironmentCanvasRoll){::rmgxr::mixed_raster::opaqueLive=proof.active&&proof.opaqueLive;gCameraBackdropDraw=proof.active&&proof.cameraBackdrop;if(proof.active&&proof.capFill){live=proof.live;cap=proof.cap;gCylindricalCapTriangle=&cap;gCylindricalCapSample=&live;}else{gCylindricalCapTriangle=nullptr;gCylindricalCapSample=nullptr;}if(proof.active&&proof.expanded){live=proof.live;::rmgxr::mixed_raster::liveVertices=&live;}else ::rmgxr::mixed_raster::liveVertices=nullptr;::rmgxr::mixed_raster::opaqueCapture=proof.active&&proof.opaque;::rmgxr::mixed_raster::poleFill=proof.active&&proof.poleFill;::rmgxr::mixed_raster::periodicRaster=proof.active&&proof.periodic;gProjectiveSkyDraw=proof.active&&proof.projective;if(gProjectiveSkyDraw)gProjectiveSkyPlane=proof.plane;gEnvironmentRasterCanvasDraw=proof.active&&proof.raster;gEnvironmentCanvasDraw=proof.active&&proof.canvas;if(gEnvironmentCanvasDraw){gEnvironmentCanvasBounds=proof.bounds;gEnvironmentCanvasPhase=proof.phase;gEnvironmentCanvasRoll=proof.roll;gEnvironmentCanvasLens=proof.lens;}if(previousDma)previousInverse=gEnvironmentDmaInverse;gEnvironmentDraw=proof.active;gFiniteSkyDraw=proof.active&&proof.finiteSky;gEnvironmentDmaDraw=proof.active&&proof.dma;if(gEnvironmentDmaDraw)gEnvironmentDmaInverse=proof.inverse;}
 explicit EnvironmentDrawScope(bool active):EnvironmentDrawScope(EnvironmentProof(active)){}
 EnvironmentDrawScope(const EnvironmentDrawScope&)=delete;EnvironmentDrawScope&operator=(const EnvironmentDrawScope&)=delete;
 ~EnvironmentDrawScope(){::rmgxr::mixed_raster::opaqueLive=previousOpaqueLive;gCameraBackdropDraw=previousCameraBackdrop;gCylindricalCapTriangle=previousCap;gCylindricalCapSample=previousCapSample;::rmgxr::mixed_raster::liveVertices=previousLive;::rmgxr::mixed_raster::opaqueCapture=previousOpaque;::rmgxr::mixed_raster::poleFill=previousPoleFill;::rmgxr::mixed_raster::periodicRaster=previousPeriodic;gEnvironmentCanvasLens=previousLens;gProjectiveSkyDraw=previousProjective;gProjectiveSkyPlane=previousPlane;gEnvironmentRasterCanvasDraw=previousRaster;gEnvironmentCanvasDraw=previousCanvas;gEnvironmentCanvasBounds=previousBounds;gEnvironmentCanvasPhase=previousPhase;gEnvironmentCanvasRoll=previousRoll;gEnvironmentDraw=previous;gFiniteSkyDraw=previousFiniteSky;gEnvironmentDmaDraw=previousDma;if(previousDma)gEnvironmentDmaInverse=previousInverse;}
};
// Screen-edited perspective sky polygons retain meaningful reciprocal W for UVs,
// but their XY/Z have explicitly replaced the game projection. Recognize only
// an early opaque upper-raster cover, never arbitrary zero-depth UI.
template<class Params>EnvironmentProof ObserveRasterEnvironment(const Params&p,bool lle){
 using namespace ::rmgxr;
 // Capture-only evidence includes adjacent primitive batches in the same frame. Never save or
 // replay geometry; at most eight small batches are printed during a source capture.
 if(::rmgxr::inspector::CurrentRoute()&&!overlay::gSharedPhase.world&&p.vertices&&p.verticesCount<=96){
  const unsigned count=p.elements?p.elementsCount:p.verticesCount;bool candidate=count>=3&&count<=96&&count%3==0&&(!p.elements||unsigned(p.elementsType)==0x1401U||unsigned(p.elementsType)==0x1403U);float lo=1e30f,hi=0;
  for(unsigned i=0;i<count&&candidate;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];if(j>=p.verticesCount){candidate=false;break;}const auto&v=p.vertices[j];candidate&=(v.modify&(MODIFY_XY|MODIFY_Z))==(MODIFY_XY|MODIFY_Z)&&std::isfinite(v.w)&&v.w>.001f;lo=std::min(lo,v.w);hi=std::max(hi,v.w);}
  static unsigned samples=0;const auto frame=::rmgxr::inspector::CurrentRoute()->Frame();if(candidate&&samples<8){++samples;
   LOG(LOG_MINIMAL,"0.86B.1 RASTER-PROBE sample=%u direct=%u shared=%u target=%u world=%u lle=%u screen=%u route=%u texture=%u depth=%u/%u source=%u geom=%x VI=%ux%u viewport=[%.6g %.6g %.6g %.6g] scissor=[%.6g %.6g %.6g %.6g]",samples,unsigned(DirectEnabled()),unsigned(overlay::SharedCandidate()),unsigned(overlay::GenericUiTarget()),unsigned(overlay::gSharedPhase.world),unsigned(lle),unsigned(p.rmgxrScreenSpace),unsigned(p.rmgxrRoute),unsigned(gSP.texture.on),unsigned(gDP.otherMode.depthCompare),unsigned(gDP.otherMode.depthUpdate),unsigned(gDP.otherMode.depthSource),unsigned(gSP.geometryMode),VI.width,VI.height,gSP.viewport.vscale[0],gSP.viewport.vscale[1],gSP.viewport.vtrans[0],gSP.viewport.vtrans[1],gDP.scissor.ulx,gDP.scissor.uly,gDP.scissor.lrx,gDP.scissor.lry);
   LOG(LOG_MINIMAL,"0.86B.1 RASTER-MATERIAL frame=%u combiner=%llu mode=%llu persp=%u texscale=[%.9g %.9g]",frame,static_cast<unsigned long long>(gDP.combine.mux),static_cast<unsigned long long>(gDP.otherMode._u64),unsigned(gDP.otherMode.texturePersp),gSP.texture.scales,gSP.texture.scalet);
   for(unsigned t=0;t<2;++t)if(const auto*tile=gSP.textureTile[t])LOG(LOG_MINIMAL,"0.86B.1 RASTER-TILE index=%u mask=[%u %u] shift=[%u %u] rect=[%.9g %.9g %.9g %.9g] clamp=[%u %u] mirror=[%u %u]",t,tile->masks,tile->maskt,tile->shifts,tile->shiftt,tile->fuls,tile->fult,tile->flrs,tile->flrt,unsigned(tile->clamps),unsigned(tile->clampt),unsigned(tile->mirrors),unsigned(tile->mirrort));
   for(unsigned i=0;i<count;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];const auto&v=p.vertices[j];LOG(LOG_MINIMAL,"0.86B.1 RASTER-PROBE ref=%u xyzw=[%.9g %.9g %.9g %.9g] rgba=[%.9g %.9g %.9g %.9g] st=[%.9g %.9g] modify=%x",i,v.x,v.y,v.z,v.w,v.r,v.g,v.b,v.a,v.s,v.t,unsigned(v.modify));}
  }
 }
 if(!DirectEnabled()||!overlay::SharedCandidate()||!overlay::GenericUiTarget()||overlay::gSharedPhase.world||lle||p.rmgxrRoute==2||!p.vertices||!gSP.texture.on||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||gDP.otherMode.depthSource!=G_ZS_PIXEL||(gSP.geometryMode&(G_LIGHTING|G_FOG)))return {};
 const float sx=gSP.viewport.vscale[0],sy=gSP.viewport.vscale[1],cx=gSP.viewport.vtrans[0],cy=gSP.viewport.vtrans[1];
 if(!std::isfinite(sx)||!std::isfinite(sy)||!std::isfinite(cx)||!std::isfinite(cy)||sx<=0||sy<=0||std::abs(sx*2-VI.width)>1||sy*2<two_d::LogicalHeight(VI.height)*.8f||sy*2>two_d::LogicalHeight(VI.height)+4||std::abs(cx-VI.width*.5f)>1||std::abs(cy-two_d::LogicalHeight(VI.height)*.5f)>4)return {};
 if(gDP.scissor.ulx>1||gDP.scissor.uly>cy-sy+1||gDP.scissor.lrx<VI.width-1||gDP.scissor.lry<cy+sy-1)return {};
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return {};
 const unsigned n=p.elements?p.elementsCount:p.verticesCount;if(n<3||n>96||n%3||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return {};
 float x0=1e9f,x1=-1e9f,y0=1e9f,y1=-1e9f,w0=1e9f,w1=0,area=0;std::array<std::array<float,2>,96>xy{};
 for(unsigned i=0;i<n;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];if(j>=p.verticesCount)return {};const auto&v=p.vertices[j];
  if((v.modify&(MODIFY_XY|MODIFY_Z))!=(MODIFY_XY|MODIFY_Z)||!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w)||!std::isfinite(v.a)||v.w<=.001f||std::abs(v.z)>.00001f||v.a<.999f||v.a>1.001f||v.x<cx-sx-1||v.x>cx+sx+1||v.y<cy-sy-1||v.y>cy+sy+1)return {};
  xy[i]={v.x,v.y};x0=std::min(x0,v.x);x1=std::max(x1,v.x);y0=std::min(y0,v.y);y1=std::max(y1,v.y);w0=std::min(w0,v.w);w1=std::max(w1,v.w);
 }
 camera::Matrix inverse;if(!camera::InversePerspective(&gSP.matrix.projection[0][0],inverse))return {};
 for(unsigned i=0;i<n;i+=3)area+=std::abs((xy[i+1][0]-xy[i][0])*(xy[i+2][1]-xy[i][1])-(xy[i+1][1]-xy[i][1])*(xy[i+2][0]-xy[i][0]))*.5f;
 const bool strong=n>=6&&x0<=cx-sx+1&&x1>=cx+sx-1&&y0<=cy-sy+1&&y1-y0>=sy*.1f&&y1<=cy+sy*.5f&&w1>=w0*2&&area>=(x1-x0)*(y1-y0)*.45f&&area<=(x1-x0)*(y1-y0)*1.01f;
 if(ProjectiveSkyTrial()){
  std::array<::rmgxr::projective_sky::Sample,96>samples{};
  for(unsigned i=0;i<n;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];const auto&v=p.vertices[j];samples[i]={(v.x-cx)/sx,(cy-v.y)/sy,v.w,v.s,v.t,{v.r,v.g,v.b}};}
  uint64_t key=1469598103934665603ULL;const auto add=[&](const void*ptr,size_t size){const auto*b=static_cast<const unsigned char*>(ptr);for(size_t i=0;i<size;++i)key=(key^b[i])*1099511628211ULL;};
  add(&gDP.combine.mux,sizeof(gDP.combine.mux));add(&gDP.otherMode._u64,sizeof(gDP.otherMode._u64));add(&gDP.textureImage.address,sizeof(gDP.textureImage.address));add(&VI.width,sizeof(VI.width));add(&VI.height,sizeof(VI.height));
  for(float value:{sx,sy,cx,cy,gSP.texture.scales,gSP.texture.scalet,gSP.matrix.projection[0][0],gSP.matrix.projection[1][1]})add(&value,sizeof(value));
  for(unsigned t=0;t<2;++t)if(const auto*tile=gSP.textureTile[t])for(unsigned value:{unsigned(tile->format),unsigned(tile->size),unsigned(tile->masks),unsigned(tile->maskt),unsigned(tile->shifts),unsigned(tile->shiftt),unsigned(tile->clamps),unsigned(tile->clampt),unsigned(tile->mirrors),unsigned(tile->mirrort)})add(&value,sizeof(value));
  const auto*repeatTile=gSP.textureTile[0];
  const bool repeatPlane=gDP.otherMode.texturePersp&&repeatTile&&repeatTile->masks&&repeatTile->maskt&&!repeatTile->clamps&&!repeatTile->clampt&&!repeatTile->mirrors&&!repeatTile->mirrort;
  EnvironmentProof proof;proof.active=gProjectiveSkyTracker.Observe(key,samples.data(),n,strong,proof.plane,repeatPlane);proof.canvas=proof.raster=proof.projective=proof.active;
  if(!proof&&::rmgxr::inspector::CurrentRoute()){static unsigned rejected=0;if(rejected++<16)LOG(LOG_MINIMAL,"0.89A PROJECTIVE-SKY-REJECT refs=%u pending=%u reason=%u age=%u material=%llx family=%llx",n,unsigned(gProjectiveSkyTracker.pending.size()),unsigned(gProjectiveSkyTracker.result),gProjectiveSkyTracker.age,static_cast<unsigned long long>(key),static_cast<unsigned long long>(gProjectiveSkyTracker.family));}
  if(proof){static unsigned logs=0;if(logs++<8)LOG(LOG_MINIMAL,"0.89A PROJECTIVE-RASTER-SKY current-frame material fit; source refs=%u pieces=%u; no image wrapping",n,proof.plane.pieces?2U:1U);}return proof;
 }
 if(!strong)return {};
 EnvironmentProof proof(true);proof.canvas=proof.raster=true;proof.bounds={(x0-cx)/sx,(x1-cx)/sx,(cy-y1)/sy,(cy-y0)/sy};
 static unsigned logs=0;if(logs++<6)LOG(LOG_MINIMAL,"0.86B RASTER-ENVIRONMENT refs=%u W=[%.5f %.5f]; explicit XY/Z upper cover, source projection bypassed",n,w0,w1);
 return proof;
}
template<class Params>EnvironmentProof ObserveMixedRaster(const Params&p,bool lle){
 using namespace ::rmgxr;
 if(lle||!DirectEnabled()||!overlay::SharedCandidate()||!overlay::GenericUiTarget()||p.rmgxrRoute==2||p.rmgxrScreenSpace||!p.vertices||!gSP.texture.on||(gSP.geometryMode&(G_ZBUFFER|G_LIGHTING|G_FOG))||(p.elements?p.elementsCount:p.verticesCount)!=6||!mixed_raster::sourceLens)return {};
 if(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U)return {};
 const float w=float(VI.width),h=float(two_d::LogicalHeight(VI.height));
 for(float value:{gSP.viewport.vscale[0],gSP.viewport.vscale[1],gSP.viewport.vtrans[0],gSP.viewport.vtrans[1]})if(!std::isfinite(value))return {};
 if(std::abs(2*gSP.viewport.vscale[0]-w)>1||std::abs(2*gSP.viewport.vscale[1]-h)>4||std::abs(gSP.viewport.vtrans[0]-w*.5f)>1||std::abs(gSP.viewport.vtrans[1]-h*.5f)>2||
    std::abs(float(gDP.scissor.ulx))>1||std::abs(float(gDP.scissor.uly))>1||std::abs(float(gDP.scissor.lrx)-w)>1||std::abs(float(gDP.scissor.lry)-h)>4)return {};
 const auto*t0=gSP.textureTile[0];const auto*t1=gSP.textureTile[1];
 if(!t0||!t1||t0->imageAddress!=0||!t1->imageAddress||t0->textureMode!=TEXTUREMODE_NORMAL||t1->textureMode!=TEXTUREMODE_NORMAL)return {};
 std::array<mixed_raster::Point,6>points{};
 for(unsigned i=0;i<6;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];if(j>=p.verticesCount)return {};const auto&v=p.vertices[j];points[i]={v.x,v.y,v.z,v.w,v.a,unsigned(v.modify),v.s,v.t};}
 EnvironmentProof proof;
 if(!mixed_raster::Cover(&gSP.matrix.projection[0][0],VI.width,VI.height,gDP.otherMode._u64,gDP.combine.mux,true,true,points,proof.bounds))return {};
 camera::Matrix lens;if(!mixed_raster::sourceLens(lens)||!std::isfinite(lens[0])||!std::isfinite(lens[5])||lens[0]<=0||lens[5]<=0)return {};
 proof.active=proof.canvas=proof.raster=proof.opaque=true;proof.lens={1/lens[0],1/lens[5]};
 const bool periodic=mixed_raster::MaterialPeriodWindow(points,t1->masks,t1->clamps,t1->mirrors,gSP.texture.scales,gSP.texture.scalet,t1->shifts,t1->shiftt,gDP.otherMode.texturePersp!=0,proof.bounds,proof.phase,true);
 bool vertical=false;float periodT=t1->maskt?std::ldexp(1.f,int(t1->maskt))*(t1->mirrort?2.f:1.f):0;
 if(!periodT&&t1->clampt)periodT=std::floor(t1->flrt-t1->fult)+1;
 if(periodic)vertical=mixed_raster::VerticalMaterialWindow(points,gSP.texture.scalet,t1->shiftt,gDP.otherMode.texturePersp!=0,t1->fult,periodT,proof.bounds);
 if(periodic){proof.live=mixed_raster::LiveQuad(points,proof.bounds[1],vertical?&proof.bounds:nullptr);proof.expanded=true;}
 static unsigned verticalNotes=0;if(verticalNotes++<8||::rmgxr::inspector::CurrentRoute())LOG(LOG_MINIMAL,"1.04N SKY-VERTICAL active=%u period=%.7g mask=%u clamp=%u origin=%.7g sourceT=[%.7g %.7g %.7g] y=[%.7g %.7g]",unsigned(vertical),periodT,unsigned(t1->maskt),unsigned(t1->clampt),t1->fult,points[0].t,points[1].t,points[2].t,proof.bounds[2],proof.bounds[3]);

 static unsigned periods=0;if(periods++<8)LOG(LOG_MINIMAL,"1.04L SKY-MATERIAL-PERIOD active=%u mask=%u clamp=%u mirror=%u source-s=[%.7g %.7g] scale=%.7g bounds=[%.7g %.7g] phase=%.7g",unsigned(periodic),t1->masks,unsigned(t1->clamps),unsigned(t1->mirrors),points[0].s,points[1].s,gSP.texture.scales,proof.bounds[0],proof.bounds[1],proof.phase);

 static unsigned notes=0;if(notes++<8)LOG(LOG_MINIMAL,"1.04H MIXED-RASTER-ENVIRONMENT source-RGB copy; generated base + texture-alpha layer; phase-independent surround");return proof;
}
// Read-only depth-tested sky fan: a wrapped plane with an opaque-in-alpha
// zenith and two fading far endpoints. Recover the live UV law, not its image.
template<class Params>EnvironmentProof ObserveFadingSkyLayer(const Params&p,bool lle){
 using namespace ::rmgxr;
 if(!DirectEnabled()||!overlay::SharedCandidate()||two_d::TargetGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),false,false})!=two_d::UiGate::Eligible||lle||p.rmgxrRoute==2||p.rmgxrScreenSpace||
    !p.vertices||!gSP.texture.on||!gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||gDP.otherMode.depthSource!=G_ZS_PIXEL||
    (gSP.geometryMode&(G_LIGHTING|G_FOG))||(p.elements?p.elementsCount:p.verticesCount)!=3||!gDP.otherMode.texturePersp)return {};
 if(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U)return {};
 if(!std::equal(&gSP.matrix.projection[0][0],&gSP.matrix.projection[0][0]+16,&gSP.matrix.combined[0][0]))return {};
 const auto*tile=gSP.textureTile[0];if(!tile||tile->textureMode!=TEXTUREMODE_NORMAL||!tile->masks||!tile->maskt||tile->clamps||tile->clampt)return {};
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return {};
 const float w=float(VI.width),h=float(two_d::LogicalHeight(VI.height));
 if(std::abs(2*gSP.viewport.vscale[0]-w)>1||std::abs(2*gSP.viewport.vscale[1]-h)>4||
    std::abs(gSP.viewport.vtrans[0]-w/2)>1||std::abs(gSP.viewport.vtrans[1]-h/2)>2||
    gDP.scissor.ulx>1||gDP.scissor.uly>1||gDP.scissor.lrx<w-1||gDP.scissor.lry<h-4)return {};
 camera::Matrix lens;if(!camera::InverseCameraProjection(&gSP.matrix.projection[0][0],lens,true))return {};
 std::array<projective_sky::Sample,3>samples{};std::array<float,3>alpha{};unsigned peak=0;
 for(unsigned i=0;i<3;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];
  if(j>=p.verticesCount)return {};const auto&v=p.vertices[j];
  if(v.modify||!std::isfinite(v.w)||!std::isfinite(v.z)||!std::isfinite(v.a)||v.a<0||v.a>1)return {};
  samples[i]={v.x,v.y,v.w,v.s,v.t,{v.r,v.g,v.b}};alpha[i]=v.a;if(alpha[i]>alpha[peak])peak=i;
 }
 if(alpha[peak]<.1f||samples[peak].y<std::abs(samples[peak].w))return {};
 for(unsigned i=0;i<3;++i)if(i!=peak&&(alpha[i]>.001f||samples[i].w<=1))return {};
 // A source sky plane can arrive as narrow adjacent fan sectors.
 // UV/plane recovery and angular fade prove it independently of camera crop.
 EnvironmentProof proof;if(!projective_sky::RecoverHomogeneous(samples.data(),proof.plane))return {};
 for(unsigned c=0;c<3;++c)if(proof.plane.hi[c]-proof.plane.lo[c]>.02f)return {};
 const double fx=1/lens[0],fy=1/lens[5];const auto&q=proof.plane.q;
 const double normal=std::sqrt(std::pow(q[0]*fx,2)+std::pow(q[1]*fy,2)+q[2]*q[2]);if(normal<=0||q[1]*fy<normal*.5)return {};
 const auto elevation=[&](unsigned i){const auto&v=samples[i];return 1/(std::sqrt(std::pow(v.x/fx,2)+std::pow(v.y/fy,2)+v.w*v.w)*normal);};
 proof.plane.fadeHigh=elevation(peak);proof.plane.fadeLow=0;
 for(unsigned i=0;i<3;++i)if(i!=peak)proof.plane.fadeLow=std::max(proof.plane.fadeLow,elevation(i));
 if(proof.plane.fadeHigh<.9||proof.plane.fadeHigh-proof.plane.fadeLow<.2)return {};
 proof.plane.depthLayer=true;proof.plane.sourceFx=float(fx);proof.plane.sourceFy=float(fy);proof.plane.alphaPeak=alpha[peak];
 std::uint64_t key=1469598103934665603ULL;const auto add=[&](const void*ptr,size_t size){const auto*bytes=static_cast<const unsigned char*>(ptr);for(size_t i=0;i<size;++i)key=(key^bytes[i])*1099511628211ULL;};
 add(&gDP.colorImage.address,sizeof(gDP.colorImage.address));add(&gDP.colorImage.width,sizeof(gDP.colorImage.width));
 add(&gDP.combine.mux,sizeof(gDP.combine.mux));add(&gDP.otherMode._u64,sizeof(gDP.otherMode._u64));add(&gDP.textureImage.address,sizeof(gDP.textureImage.address));
 add(&gSP.matrix.projection[0][0],sizeof(gSP.matrix.projection));add(&proof.plane.alphaPeak,sizeof(proof.plane.alphaPeak));
 // Sectors share the exact authored zenith and material phase, while their
 // independently rounded far-vertex UVs need not fit one common affine map.
 for(double value:{samples[peak].x,samples[peak].y,samples[peak].w,samples[peak].s,samples[peak].t})add(&value,sizeof(value));
 add(samples[peak].color.data(),sizeof(samples[peak].color));
 for(unsigned t=0;t<2;++t)if(const auto*material=gSP.textureTile[t])for(unsigned value:{unsigned(material->masks),unsigned(material->maskt),unsigned(material->shifts),unsigned(material->shiftt),unsigned(material->clamps),unsigned(material->clampt)})add(&value,sizeof(value));
 proof.plane.layerKey=key?key:1;
 proof.active=proof.canvas=proof.raster=proof.projective=true;
 static unsigned notes=0;if(notes++<6)LOG(LOG_MINIMAL,"1.05Q FADING-SKY-LAYER signed homogeneous live UV plane; rotation-only all-azimuth coverage, depth-tested behind world");
 return proof;
}
// Current-frame cylindrical background panels keep their authored UVs/topology.
// Only a complete radial quad around a camera-centred, unlit/no-Z shell seeds it.
template<class Params>EnvironmentProof ObserveCylindricalSky(const Params&p,bool lle){
 if(p.rmgxrRoute==2)return {};
 const float w=VI.width,h=two_d::LogicalHeight(VI.height);
 bool eligible=DirectEnabled()&&overlay::SharedCandidate()&&overlay::GenericUiTarget()&&!lle&&!p.rmgxrScreenSpace&&p.vertices&&
  gSP.texture.on&&!gDP.otherMode.depthCompare&&!gDP.otherMode.depthUpdate&&gDP.otherMode.depthSource==G_ZS_PIXEL&&
  !(gSP.geometryMode&(G_LIGHTING|G_FOG))&&!gSP.matrix.rmgxrForcedCombined&&
  (p.elements?p.elementsCount:p.verticesCount)==6&&(!p.elements||unsigned(p.elementsType)==0x1401U||unsigned(p.elementsType)==0x1403U)&&
  ::rmgxr::cylindrical_sky::Aperture(w,h,gSP.viewport.vscale,gSP.viewport.vtrans,
   {float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)});
 if(!eligible){gCylindricalSky.End();return {};}
 std::array<::rmgxr::cylindrical_sky::Point,6>points{};
 for(unsigned i=0;i<6&&eligible;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];
  if(j>=p.verticesCount){eligible=false;break;}const auto&v=p.vertices[j];
  if(v.modify&(MODIFY_XY|MODIFY_Z)||!std::isfinite(v.a)||v.a<.999f||v.a>1.001f){eligible=false;break;}
  points[i]={v.x,v.y,v.z,v.w};
 }
 camera::Matrix projection{},combined{};std::copy(&gSP.matrix.projection[0][0],&gSP.matrix.projection[0][0]+16,projection.begin());std::copy(&gSP.matrix.combined[0][0],&gSP.matrix.combined[0][0]+16,combined.begin());
 EnvironmentProof proof;
 if(!gCylindricalSky.Observe(eligible,!overlay::gSharedPhase.world,gDP.colorImage.address,projection,combined,points,proof.inverse))return {};
 proof.active=proof.dma=true; // Supply the factored angular lens, including reflected camera axes.
 std::array<unsigned,2>edge{};
 if(gCylindricalSky.Cap(points,proof.cap,edge)){
  const auto vertex=[&](unsigned i)->const SPVertex&{const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];return p.vertices[j];};
  const auto&a=vertex(edge[0]);const auto&b=vertex(edge[1]);
  for(float v:{a.s,a.t,a.r,a.g,a.b,b.s,b.t,b.r,b.g,b.b})if(!std::isfinite(v))return proof;
  const float xy[6][2]={{-1,-1},{1,-1},{-1,1},{-1,1},{1,-1},{1,1}};
  for(unsigned i=0;i<6;++i){auto&v=proof.live[i];v.position[0]=xy[i][0];v.position[1]=xy[i][1];v.position[3]=1;
   v.uv[0]=(a.s+b.s)*.5f;v.uv[1]=(a.t+b.t)*.5f;v.color[0]=(a.r+b.r)*.5f;v.color[1]=(a.g+b.g)*.5f;v.color[2]=(a.b+b.b)*.5f;v.color[3]=1;}
  proof.capFill=true;
 }

 static unsigned notes=0;if(notes++<6)LOG(LOG_MINIMAL,"1.09H CYLINDRICAL-SKY-CLIP-INVARIANT radial panel around source camera; rotation-only, source UV/topology unchanged");
 return proof;
}
template<class Params>EnvironmentProof ObserveCameraBackdrop(const Params&p,bool lle){
 using namespace ::rmgxr;
 const auto scope=overlay::DmaMenuScope();
 if(!DirectEnabled()||!overlay::SharedCandidate()||lle||p.rmgxrRoute==2||p.rmgxrScreenSpace||!p.vertices||
    !gSP.texture.on||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||gDP.otherMode.depthSource!=G_ZS_PIXEL||
    (gSP.geometryMode&(G_LIGHTING|G_FOG|G_ZBUFFER))||gSP.matrix.rmgxrForcedCombined||gSP.matrix.modelViewi>=32||
    !overlay::gSharedPhase.CanObservePreDepth(scope)||
    two_d::SourceRasterGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,0,false,false})!=two_d::UiGate::Eligible)return {};
 const float w=VI.width,h=two_d::LogicalHeight(VI.height);
 if(std::abs(gSP.viewport.vscale[0]*2-w)>1||std::abs(gSP.viewport.vscale[1]*2-h)>4||
    std::abs(gSP.viewport.vtrans[0]-w/2)>1||std::abs(gSP.viewport.vtrans[1]-h/2)>2||
    gDP.scissor.ulx<0||gDP.scissor.uly<0||gDP.scissor.lrx>w||gDP.scissor.lry>h||
    gDP.scissor.lrx-gDP.scissor.ulx<w*.9f||gDP.scissor.lry-gDP.scissor.uly<h*.85f)return {};
 for(unsigned tile=0;tile<2;++tile)if(gSP.textureTile[tile]&&gSP.textureTile[tile]->textureMode!=TEXTUREMODE_NORMAL)return {};
 const unsigned count=p.elements?p.elementsCount:p.verticesCount;
 if(count<6||count>96||count%3||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return {};
 std::array<camera_backdrop::Point,96>points{};
 for(unsigned i=0;i<count;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];if(j>=p.verticesCount)return {};const auto&v=p.vertices[j];points[i]={v.x,v.y,v.z,v.w,v.a,unsigned(v.modify&(MODIFY_XY|MODIFY_Z))};}
 const float requiredTop=(gSP.viewport.vtrans[1]-float(gDP.scissor.uly))/gSP.viewport.vscale[1];
 if(!camera_backdrop::Cover(&gSP.matrix.projection[0][0],&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0],points.data(),count,requiredTop))return {};
 camera::Matrix projection,model;std::copy(&gSP.matrix.projection[0][0],&gSP.matrix.projection[0][0]+16,projection.begin());std::copy(&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0],&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0]+16,model.begin());
 const auto expected=camera::Multiply(projection,model);float peak=1;for(float v:expected)peak=std::max(peak,std::abs(v));
 for(unsigned i=0;i<16;++i){const float actual=(&gSP.matrix.combined[0][0])[i];if(!std::isfinite(actual)||std::abs(actual-expected[i])>peak*.00002f)return {};}

 EnvironmentProof proof(true);proof.cameraBackdrop=true;overlay::gSharedPhase.cameraBackdropScope=scope;
 overlay::gSharedPhase.cameraBackdropScissor={float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)};
 for(unsigned i=0;i<3;++i){overlay::gSharedPhase.cameraBackdropViewport[i]=gSP.viewport.vscale[i];overlay::gSharedPhase.cameraBackdropViewport[i+3]=gSP.viewport.vtrans[i];}
 std::copy(&gSP.matrix.projection[0][0],&gSP.matrix.projection[0][0]+16,overlay::gSharedPhase.cameraBackdropProjection.begin());
 std::copy(&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0],&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0]+16,overlay::gSharedPhase.cameraBackdropModelView.begin());
 static unsigned notes=0;if(notes++<4)LOG(LOG_MINIMAL,"1.13M CAMERA-SLOT-BACKDROP: opaque upper cover reaches source scissor top %.8g; same-target camera/raster scope; original XY/W aligned with background plane",requiredTop);
 return proof;
}

template<class Params>EnvironmentProof ObserveOffsetSky(const Params&p,bool lle){
 using namespace ::rmgxr;
 if(!DirectEnabled()||!overlay::SharedCandidate()||!overlay::GenericUiTarget()||lle||p.rmgxrScreenSpace||p.rmgxrRoute==2||!p.vertices||overlay::gSharedPhase.world||
    !gSP.texture.on||gSP.matrix.rmgxrForcedCombined||gSP.matrix.modelViewi>=32||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||(gSP.geometryMode&(G_LIGHTING|G_FOG|G_ZBUFFER)))return {};
 const unsigned count=p.elements?p.elementsCount:p.verticesCount;if(count!=6||p.elements&&(unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return {};
 const float width=VI.width,height=two_d::LogicalHeight(VI.height);
 if(width<64||height<64)return {};
 for(float v:{gSP.viewport.vscale[0],gSP.viewport.vscale[1],gSP.viewport.vtrans[0],gSP.viewport.vtrans[1],gDP.scissor.ulx,gDP.scissor.uly,gDP.scissor.lrx,gDP.scissor.lry})if(!std::isfinite(v))return {};
 for(unsigned axis=0;axis<2;++axis){const float half=(axis?height:width)*.5f;if(std::abs(gSP.viewport.vscale[axis]-half)>1||std::abs(gSP.viewport.vtrans[axis]-half)>1)return {};}
 if(gDP.scissor.ulx<0||gDP.scissor.uly<0||gDP.scissor.lrx>width||gDP.scissor.lry>height||gDP.scissor.lrx-gDP.scissor.ulx<width*.9f||gDP.scissor.lry-gDP.scissor.uly<height*.9f||std::abs(gDP.scissor.ulx+gDP.scissor.lrx-width)>1||std::abs(gDP.scissor.uly+gDP.scissor.lry-height)>1)return {};
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return {};
 for(unsigned i=0;i<count;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];if(j>=p.verticesCount)return {};const auto&v=p.vertices[j];if(v.modify||!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w)||!std::isfinite(v.a)||v.a<.999f)return {};}
 offset_sky::Sample sample;if(!offset_sky::Read(&gSP.matrix.projection[0][0],&gSP.matrix.combined[0][0],sample))return {};
 const uint64_t key=(uint64_t(gDP.colorImage.address)<<32)|gDP.depthImageAddress;
 if(!gOffsetSky.Observe(gDirectSerial,key,sample))return {};
 static unsigned notes=0;if(notes++<6)LOG(LOG_MINIMAL,"1.15B OFFSET-CAMERA-SKY motion confirmed; height=%.6g near=%.6g; angular draw, original source unchanged",sample.height,sample.nearDistance);
 return EnvironmentProof(true);
}
// Some engines draw remote, sometimes translated/fogged skies before the depth-bearing scene and
// rely on source far-Z clamping. Its large enclosing geometry can exceed the
// native eye far plane. Prove the target-pre-depth/no-depth/remote family;
// keep original angular XYZ/UV/fog and use existing angular far-depth rendering.
template<class Params>EnvironmentProof ObserveFarFogEnvironment(const Params&p,bool lle){
 using namespace ::rmgxr;
 if(!DirectEnabled()||!overlay::SharedCandidate()||!overlay::GenericUiTarget()||lle||p.rmgxrRoute==2||p.rmgxrScreenSpace||!p.vertices||
    !overlay::gSharedPhase.CanObservePreDepth(overlay::DmaMenuScope())||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||gDP.otherMode.depthSource!=G_ZS_PIXEL||
    (gSP.geometryMode&G_LIGHTING)||gSP.matrix.modelViewi>=32||gSP.matrix.rmgxrForcedCombined||gSP.matrix.rmgxrDmaMatrix[gSP.matrix.modelViewi])return {};
 const float w=VI.width,h=two_d::LogicalHeight(VI.height),sx=gSP.viewport.vscale[0],sy=gSP.viewport.vscale[1],cx=gSP.viewport.vtrans[0],cy=gSP.viewport.vtrans[1];
 for(float v:{sx,sy,cx,cy,float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)})if(!std::isfinite(v))return {};
 if(sx<w*.45f||sx>w*.505f||sy<h*.425f||sy>h*.505f||std::abs(cx-w*.5f)>1||std::abs(cy-h*.5f)>1||
    gDP.scissor.ulx<cx-sx-1||gDP.scissor.lrx>cx+sx+1||gDP.scissor.uly<cy-sy-1||gDP.scissor.lry>cy+sy+1||
    std::abs(gDP.scissor.ulx+gDP.scissor.lrx-w)>2||std::abs(gDP.scissor.uly+gDP.scissor.lry-h)>2||
    gDP.scissor.lrx-gDP.scissor.ulx<w*.85f||gDP.scissor.lry-gDP.scissor.uly<h*.8f)return {};
 for(unsigned i=0;i<2;++i)if(gSP.textureTile[i]&&gSP.textureTile[i]->textureMode!=TEXTUREMODE_NORMAL)return {};
 const float*model=&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0];
 for(unsigned i=0;i<16;++i)if(!std::isfinite(model[i])||((i<12||i==15)&&std::abs(model[i]-(i%5==0?1.f:0.f))>1e-5f))return {};
 const bool fog=(gSP.geometryMode&G_FOG)!=0;
 if(!fog&&(std::abs(model[12])+std::abs(model[13])+std::abs(model[14])>1e-5f))return {};
 const float*projection=&gSP.matrix.projection[0][0];camera::Matrix inverse;
 if(!camera::InverseCameraProjection(projection,inverse,true))return {};
 camera::Matrix source;std::copy_n(projection,16,source.begin());const auto view=camera::Multiply(inverse,source);
 float centre2=0;for(unsigned i=12;i<15;++i)centre2+=view[i]*view[i];const float nearW=-inverse[11]+inverse[15];if(std::abs(nearW)<1e-8f)return {};
 const float nearDistance=std::abs((-inverse[10]+inverse[14])/nearW),minimum=nearDistance*128;if(!std::isfinite(minimum)||minimum<=0||(!fog&&centre2<nearDistance*nearDistance*16))return {};
 const unsigned count=p.elements?p.elementsCount:p.verticesCount;if(count<3||count>96||count%3||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return {};
 for(unsigned i=0;i<count;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];if(j>=p.verticesCount)return {};const auto&v=p.vertices[j];
  if(v.modify||!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w)||!std::isfinite(v.a)||v.a<.999f||v.a>1.001f)return {};
  const float clip[]{v.x,v.y,v.z,v.w};double q[4]{};for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)q[r]+=double(inverse[c*4+r])*clip[c];if(!std::isfinite(q[3])||q[3]<=1e-8)return {};
  double distance2=0;for(unsigned r=0;r<3;++r)distance2+=q[r]*q[r]/(q[3]*q[3]);if(!std::isfinite(distance2)||distance2<double(minimum)*minimum)return {};
 }
 static unsigned notes=0;if(notes++<4)LOG(LOG_MINIMAL,"1.22U REMOTE-ENVIRONMENT: remote no-depth sky before target depth; original angular geometry/fog, native far clamp");
 return EnvironmentProof(true);
}

// Resolve a complete camera-slot canvas before general remote-sky recognition.
// The latter correctly preserves authored far geometry but cannot expand a flat cover.
template<class Params> EnvironmentProof ObserveCameraSlotFarCanvas(const Params& p, bool lle)
{
 using namespace ::rmgxr;
 if(lle||p.rmgxrRoute==2||p.rmgxrScreenSpace||!p.vertices||
    (p.elements?p.elementsCount:p.verticesCount)!=6||
    (p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U)||
    !DirectEnabled()||!overlay::SharedCandidate()||!overlay::GenericUiTarget()||
    overlay::gSharedPhase.world||!gSP.texture.on||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||
    (gSP.geometryMode&(G_LIGHTING|G_FOG))||gSP.matrix.rmgxrForcedCombined||
    gSP.matrix.modelViewi>=32||gSP.matrix.rmgxrDmaMatrix[gSP.matrix.modelViewi])return {};
 const float width=2*std::abs(gSP.viewport.vscale[0]),height=2*std::abs(gSP.viewport.vscale[1]);
 const float logicalHeight=two_d::LogicalHeight(VI.height);
 if(!std::isfinite(width)||!std::isfinite(height)||width<1||height<1||
    !(std::abs(width-VI.width)<=1&&std::abs(height-logicalHeight)<=4&&
      std::abs(gSP.viewport.vtrans[0]-width/2)<=1&&std::abs(gSP.viewport.vtrans[1]-height/2)<=1&&
      gDP.scissor.ulx>=0&&gDP.scissor.uly>=0&&gDP.scissor.lrx<=width&&gDP.scissor.lry<=height&&
      gDP.scissor.lrx-gDP.scissor.ulx>=width*.9f&&gDP.scissor.lry-gDP.scissor.uly>=height*.8f&&
      std::abs(gDP.scissor.ulx+gDP.scissor.lrx-width)<=1&&std::abs(gDP.scissor.uly+gDP.scissor.lry-height)<=1))return {};
 std::array<environment_mesh::FarCorner,6>corners{};bool valid=true;
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)valid=false;
 for(unsigned i=0;i<6&&valid;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];
  if(j>=p.verticesCount){valid=false;break;}const auto&v=p.vertices[j];
  if(v.modify&(MODIFY_XY|MODIFY_Z)){valid=false;break;}corners[i]={v.x,v.y,v.z,v.w,v.a};
 }
 EnvironmentProof proof;
 if(valid&&environment_mesh::FarCanvas(&gSP.matrix.projection[0][0],&gSP.matrix.combined[0][0],corners,proof.bounds)){
  proof.active=proof.canvas=true;camera::Matrix lens;
  camera::InverseCameraProjection(&gSP.matrix.projection[0][0],lens,true);
  proof.lens={1/lens[0],1/lens[5]};
  static unsigned notes=0;if(notes++<6)LOG(LOG_MINIMAL,"0.95F FAR-CAMERA-CANVAS complete two-triangle far cover; angular coverage; source unchanged");
  return proof;
 }
 return {};
}

template<class Params>EnvironmentProof ObserveEnvironmentMesh(const Params&p,bool lle){
 // An explicit Hunter class owns this draw, before any automatic sky/canvas
 // recognition or tracker mutation. Its original native geometry is retained.
 if(::rmgxr::manual_draw::current.active)return {};
 if(overlay::ReflectedSceneViewport())return {};
 if(const auto cover=ObserveCameraSlotFarCanvas(p,lle))return cover;
 if(const auto farFog=ObserveFarFogEnvironment(p,lle))return farFog;
 if(const auto artwork=ObserveCameraBackdrop(p,lle))return artwork; // Secondary camera cannot seed main sky/focus.
 if(const auto offset=ObserveOffsetSky(p,lle))return offset;
 if(const auto shell=ObserveCylindricalSky(p,lle))return shell;
 if(const auto layer=ObserveFadingSkyLayer(p,lle))return layer;
 if(const auto mixed=ObserveMixedRaster(p,lle))return mixed;
 using namespace ::rmgxr;environment_mesh::Evidence e;
 // Scene depth comes from world geometry, including ordinary Z-tested models.
 // Retain main-color/size/cycle guards; the HUD's no-depth gate is unrelated.
 if(telephoto::SceneSurfaceEnabled()&&p.rmgxrRoute!=2&&DirectEnabled()&&overlay::SharedCandidate()&&
    two_d::TargetGate({VI.width,VI.height,gDP.colorImage.width,gDP.colorImage.address==gDP.depthImageAddress,unsigned(gDP.otherMode.cycleType),false,false})==two_d::UiGate::Eligible&&!lle&&!p.rmgxrScreenSpace){
  camera::Matrix sourceLens;if(camera::InversePerspective(&gSP.matrix.projection[0][0],sourceLens))telephoto::sceneFocus.Observe(sourceLens,telephoto::FocusSample(p));
 }

 if((telephoto::RuntimeFocus()>0||telephoto::SceneSurfaceEnabled())&&p.rmgxrRoute!=2&&DirectEnabled()&&overlay::SharedCandidate()&&overlay::GenericUiTarget()&&!lle&&!p.rmgxrScreenSpace&&
    gSP.texture.on&&!gDP.otherMode.depthCompare&&!gDP.otherMode.depthUpdate&&!(gSP.geometryMode&(G_LIGHTING|G_FOG))&&
    (p.elements?p.elementsCount:p.verticesCount)==6){
     camera::Matrix lens;
     if(camera::InversePerspective(&gSP.matrix.projection[0][0],lens))telephoto::ground.Observe(lens,inspector::ViewPlaneEvidence::Read(p,&gSP.matrix.projection[0][0]));
 }

 // Capture-only farCandidate-mesh evidence: bounded, no routing or geometry changes.
 const unsigned diagnosticCount=p.elements?p.elementsCount:p.verticesCount;
 if(inspector::CurrentRoute()&&p.rmgxrRoute!=2&&!overlay::gSharedPhase.world&&p.vertices&&
    diagnosticCount>=6&&diagnosticCount<=96&&diagnosticCount%3==0&&
    (!p.elements||unsigned(p.elementsType)==0x1401U||unsigned(p.elementsType)==0x1403U)){
  camera::Matrix diagnosticLens;
  const bool closedBoxCandidate=diagnosticCount==36&&overlay::SharedCandidate()&&overlay::GenericUiTarget()&&
   gSP.texture.on&&!(gSP.geometryMode&(G_LIGHTING|G_FOG))&&!gDP.otherMode.depthCompare&&!gDP.otherMode.depthUpdate&&
   camera::InversePerspective(&gSP.matrix.projection[0][0],diagnosticLens);
  bool farCandidate=true,finiteCandidate=true;unsigned indices[96]{};
  for(unsigned i=0;i<diagnosticCount&&finiteCandidate;++i){
   const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];
   indices[i]=j;if(j>=p.verticesCount){finiteCandidate=false;break;}const auto&v=p.vertices[j];
   finiteCandidate=std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z)&&std::isfinite(v.w)&&!(v.modify&(MODIFY_XY|MODIFY_Z));
   farCandidate&=finiteCandidate&&v.w>0&&v.z/v.w>.99f&&v.z/v.w<=1;
  }
  static unsigned frame=~0U,samples=0;const unsigned current=inspector::CurrentRoute()->Frame();
  if(frame!=current){frame=current;samples=0;}
  if(finiteCandidate&&(farCandidate||closedBoxCandidate)&&samples++<2){
   if(closedBoxCandidate&&!farCandidate)LOG(LOG_MINIMAL,"1.04F EARLY-BOX-PROBE frame=%u refs=%u; signed W retained for topology evidence ONLY, no sky classification",current,diagnosticCount);
   LOG(LOG_MINIMAL,"1.04A FAR-MESH frame=%u refs=%u target=%x texture=%u mode=%llu",current,diagnosticCount,gDP.colorImage.address,unsigned(gSP.texture.on),static_cast<unsigned long long>(gDP.otherMode._u64));
   for(unsigned i=0;i<diagnosticCount;++i){const auto&v=p.vertices[indices[i]];
    LOG(LOG_MINIMAL,"1.04A FAR-VERTEX ref=%u clip=[%.9g %.9g %.9g %.9g] rgba=[%.9g %.9g %.9g %.9g] st=[%.9g %.9g] modify=%x",i,v.x,v.y,v.z,v.w,v.r,v.g,v.b,v.a,v.s,v.t,unsigned(v.modify));
   }
  }
 }
 if(const auto raster=ObserveRasterEnvironment(p,lle))return raster;
 if(p.rmgxrRoute==2)return {}; // Source-only postclip callbacks cannot close an eye environment group.
 const bool dma=gSP.matrix.modelViewi<32&&gSP.matrix.rmgxrDmaMatrix[gSP.matrix.modelViewi];
 const auto reject=[&]{return gEnvironmentMeshes.Observe(e);};
 if(!DirectEnabled()||!overlay::SharedCandidate()||!overlay::GenericUiTarget()||lle||p.rmgxrScreenSpace||!p.vertices||
    gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||(gSP.geometryMode&(G_LIGHTING|(dma?0:G_FOG)))||gSP.matrix.rmgxrForcedCombined||gSP.matrix.modelViewi>=32)return reject();
 const float width=2*std::abs(gSP.viewport.vscale[0]),height=2*std::abs(gSP.viewport.vscale[1]);
 const float logicalHeight=two_d::LogicalHeight(VI.height);
 if(!std::isfinite(width)||!std::isfinite(height)||width<1||height<1||!std::isfinite(gSP.viewport.vtrans[0])||!std::isfinite(gSP.viewport.vtrans[1]))return reject();
 const bool regularViewport=std::abs(width-VI.width)<=1&&std::abs(height-logicalHeight)<=4&&std::abs(gSP.viewport.vtrans[0]-width/2)<=1&&std::abs(gSP.viewport.vtrans[1]-height/2)<=1&&std::abs(gDP.scissor.ulx)<=1&&std::abs(gDP.scissor.uly)<=1&&std::abs(gDP.scissor.lrx-width)<=1&&std::abs(gDP.scissor.lry-height)<=1;
 // Some far canvases overscan the visible raster. Accept bounded coverage only
 // after proving fixed far depth; never use it for ordinary world/DMA meshes.
 const float left=gSP.viewport.vtrans[0]-width/2,top=gSP.viewport.vtrans[1]-height/2;
 const bool overscanViewport=VI.width>0&&logicalHeight>0&&width>=VI.width*.98f&&width<=VI.width*1.1f&&height>=logicalHeight*.98f&&height<=logicalHeight*1.1f&&std::abs(gSP.viewport.vtrans[0]-VI.width/2.f)<=VI.width*.02f&&std::abs(gSP.viewport.vtrans[1]-logicalHeight/2)<=logicalHeight*.02f&&
  std::abs(gDP.scissor.ulx)<=VI.width*.02f&&std::abs(gDP.scissor.uly)<=logicalHeight*.02f&&std::abs(gDP.scissor.lrx-VI.width)<=VI.width*.02f&&std::abs(gDP.scissor.lry-logicalHeight)<=logicalHeight*.02f&&gDP.scissor.ulx>=left-1&&gDP.scissor.uly>=top-1&&gDP.scissor.lrx<=left+width+1&&gDP.scissor.lry<=top+height+1;
 const bool insetViewport=std::abs(width-VI.width)<=1&&std::abs(height-logicalHeight)<=4&&std::abs(gSP.viewport.vtrans[0]-width/2)<=1&&std::abs(gSP.viewport.vtrans[1]-height/2)<=1&&gDP.scissor.ulx>=0&&gDP.scissor.uly>=0&&gDP.scissor.lrx<=width&&gDP.scissor.lry<=height&&gDP.scissor.lrx-gDP.scissor.ulx>=width*.9f&&gDP.scissor.lry-gDP.scissor.uly>=height*.9f&&std::abs(gDP.scissor.ulx-(width-gDP.scissor.lrx))<=1&&std::abs(gDP.scissor.uly-(height-gDP.scissor.lry))<=1;
 const bool cinematicViewport=environment_mesh::CinematicCrop(VI.width,unsigned(logicalHeight),gSP.viewport.vscale,gSP.viewport.vtrans,{float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)});
 // Tooie uses the actual VI raster (304x228), shrinking the viewport and
 // scissor together during letterboxing. Do not change the logical HUD size.
 const bool tooieViewport=!dma&&gSP.geometryMode==0x00200404U&&overlay::TooieUS()&&
  environment_mesh::CenteredRaster(VI.width,VI.height,gSP.viewport.vscale,gSP.viewport.vtrans,
   {float(gDP.scissor.ulx),float(gDP.scissor.uly),float(gDP.scissor.lrx),float(gDP.scissor.lry)});
 if(!regularViewport&&!overscanViewport&&!insetViewport&&!cinematicViewport&&!tooieViewport)return reject();
 if(gSP.texture.on)for(unsigned tile=0;tile<2;++tile)if(gSP.textureTile[tile]&&gSP.textureTile[tile]->textureMode!=TEXTUREMODE_NORMAL)return reject();
 const float*projection=&gSP.matrix.projection[0][0],*combined=&gSP.matrix.combined[0][0];camera::Matrix inverse;
 if(dma){if(!camera::gForcedProjection.EnvironmentDmaDraw(projection,combined,true,(uint64_t(gDP.colorImage.address)<<32)|gDP.colorImage.width,inverse))return reject();e.dmaCentered=true;}
 else if(!camera::InversePerspective(projection,inverse)&&!camera::InverseCameraProjection(projection,inverse,true))return reject();
 float peak=1;for(unsigned i=0;i<16;++i){if(!std::isfinite(projection[i])||!std::isfinite(combined[i]))return reject();peak=std::max(peak,std::abs(projection[i]));}
 bool sameCombined=true;for(unsigned i=0;i<16;++i)sameCombined&=std::abs(projection[i]-combined[i])<=peak*.00002f;
 camera::Matrix canonical;bool translated=!dma&&camera::InversePerspective(projection,canonical)&&combined[15]>.001f;
 for(unsigned i=0;i<12;++i)translated&=std::abs(projection[i]-combined[i])<=peak*.00002f;
 // Recover even tiny rolls: the broad matrix-equality tolerance must not
 // suppress a rotation that the stricter complete-corner proof can observe.
 std::array<float,2>canvasRoll{1,0};if(!dma&&environment_mesh::PlanarRoll(projection,combined,canvasRoll))translated=true;
 if(!dma&&!sameCombined){
  camera::Matrix pMatrix{},cMatrix{};
  std::copy(projection,projection+16,pMatrix.begin());std::copy(combined,combined+16,cMatrix.begin());
  e.cameraCancelled=environment_mesh::CameraCancelled(pMatrix,cMatrix,inverse,tooieViewport);
  if(!e.cameraCancelled&&gEnvironmentMeshes.AngularOpen()){
   e.cameraCancelled=environment_mesh::CenteredRotation(pMatrix,cMatrix,inverse);
   if(e.cameraCancelled){static unsigned notes=0;if(notes++<6)LOG(LOG_MINIMAL,"0.93E ROTATED-ENVIRONMENT-DETAIL same sky projection/target; unit-rigid origin, rotation only");}
  }
  if(!e.cameraCancelled&&!translated)return reject();
 }
 const unsigned count=p.elements?p.elementsCount:p.verticesCount;if(count<3||count>65536||count%3||(p.elements&&unsigned(p.elementsType)!=0x1401U&&unsigned(p.elementsType)!=0x1403U))return reject();
 float minDepth=1e30f,maxDepth=-1e30f,minX=1e30f,maxX=-1e30f,minY=1e30f,maxY=-1e30f;bool positiveW=true;
 e.minW=1e30f;e.maxW=-1e30f;e.opaque=true;
 for(unsigned i=0;i<count;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];if(j>=p.verticesCount)return reject();const auto&v=p.vertices[j];
  if((v.modify&(MODIFY_XY|MODIFY_Z))||!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w)||!std::isfinite(v.a)||v.a<0||v.a>1.001f)return reject();
  if(v.w<=.001f)positiveW=false;else{const float z=v.z/v.w;const auto point=environment_mesh::UnrollPoint(v.x/v.w,v.y/v.w,projection,canvasRoll);const float x=point[0],y=point[1];if(!std::isfinite(z)||!std::isfinite(x)||!std::isfinite(y))return reject();minDepth=std::min(minDepth,z);maxDepth=std::max(maxDepth,z);minX=std::min(minX,x);maxX=std::max(maxX,x);minY=std::min(minY,y);maxY=std::max(maxY,y);}
  e.minW=std::min(e.minW,v.w);e.maxW=std::max(e.maxW,v.w);e.opaque&=v.a>=.999f;
 }
 const bool constantPlane=!dma&&(sameCombined||translated)&&gSP.texture.on&&count>=6&&positiveW&&minDepth>=-1.f&&maxDepth<=1.f&&maxDepth-minDepth<=.00002f&&maxX-minX>.0001f&&maxY-minY>.0001f;
 e.fixedDepth=constantPlane&&minDepth>=.5f&&maxDepth<.99999f;
 e.bounds={minX,maxX,minY,maxY};
 // Require the first six references to form a complete axis-aligned rectangle,
 // not just a bounding box around a sparse object. Ordinary sky meshes stay angular.
 bool complete=constantPlane&&count==6&&e.maxW-e.minW<=std::max(1.f,e.maxW)*.00002f&&camera::InversePerspective(projection,canonical);
 if(complete){
  unsigned corners=0;float area=0;float xy[6][2]{};
  for(unsigned i=0;i<6&&complete;++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];const auto&v=p.vertices[j];const auto point=environment_mesh::UnrollPoint(v.x/v.w,v.y/v.w,projection,canvasRoll);const float x=point[0],y=point[1];xy[i][0]=x;xy[i][1]=y;
   const bool right=std::abs(x-maxX)<.0001f,top=std::abs(y-maxY)<.0001f;
   if((!right&&std::abs(x-minX)>.0001f)||(!top&&std::abs(y-minY)>.0001f))complete=false;corners|=1U<<((right?1:0)+(top?2:0));
  }
  for(unsigned i=0;i<6;i+=3)area+=std::abs((xy[i+1][0]-xy[i][0])*(xy[i+2][1]-xy[i][1])-(xy[i+1][1]-xy[i][1])*(xy[i+2][0]-xy[i][0]))/2;
  complete&=corners==15&&std::abs(area-(maxX-minX)*(maxY-minY))<.0001f*(maxX-minX)*(maxY-minY);
 }
 e.translatedCanvas=complete&&translated&&!sameCombined&&e.opaque&&minDepth>=.99f&&maxDepth<.99999f&&std::abs(e.minW-combined[15])<=e.minW*.00002f&&std::abs(minDepth-combined[14]/combined[15])<.00002f&&maxX-minX>=1.9f&&maxY-minY>=1.5f&&minX>=-64&&maxX<=64&&minY>=-64&&maxY<=64;
 e.canvas=complete&&((sameCombined&&minX<=-1.5f&&maxX>=1.5f&&minY<=-1.5f&&maxY>=1.5f)||e.translatedCanvas);
 if(!dma&&!sameCombined&&!e.cameraCancelled&&!e.translatedCanvas)return reject();
 const bool cancelledCrop=(cinematicViewport||tooieViewport)&&e.cameraCancelled;
 if(!regularViewport&&!overscanViewport&&!e.translatedCanvas&&!cancelledCrop)return reject();
 if(e.translatedCanvas)e.material=gDP.combine.mux^(gDP.otherMode._u64*1099511628211ULL)^(uint64_t(gDP.textureImage.address)<<1);
 e.roll=canvasRoll;
 // Full perspective canvases may explicitly clear clip Z. Only a complete
 // seed or its strict current-frame continuation may bypass the far-Z gate.
 e.fixedDepth|=e.canvas||(gEnvironmentMeshes.Canvas()&&constantPlane);
 e.ndcDepth=(minDepth+maxDepth)/2;
 if(((!regularViewport&&!cancelledCrop)||(gSP.geometryMode&G_ZBUFFER))&&!e.fixedDepth)return reject();
 if(cancelledCrop&&!tooieViewport){static unsigned notes=0;if(notes++<6)LOG(LOG_MINIMAL,"1.21A CINEMATIC-ENVIRONMENT: symmetric source crop plus rigid camera cancellation; angular sky, source scissor unchanged");}
 std::copy(dma?combined:projection,(dma?combined:projection)+16,e.projection.begin());e.admissible=true;e.beforeWorld=!overlay::gSharedPhase.world;e.references=count;e.target=gDP.colorImage.address;
 const bool hadCanvas=gEnvironmentMeshes.Canvas();const bool accepted=gEnvironmentMeshes.Observe(e);
 if(accepted&&!hadCanvas&&e.translatedCanvas&&(minY>=0||maxY<=0)){static unsigned pitches=0;if(pitches++<6)LOG(LOG_MINIMAL,"0.82E PITCHED-SKY-SEED y=[%.6f %.6f]; original raster overlap without centre crossing",minY,maxY);}
 if(accepted&&e.translatedCanvas&&std::abs(canvasRoll[1])>.0001f){static unsigned rolls=0;if(rolls++<6)LOG(LOG_MINIMAL,"0.82D ROLLED-SKY-CANVAS roll=[%.6f %.6f]; rigid far rectangle in bank-aligned coordinates",canvasRoll[0],canvasRoll[1]);}
 if(accepted&&!hadCanvas&&e.translatedCanvas&&(maxX<=0||minX>=0)){static unsigned seeds=0;if(seeds++<6)LOG(LOG_MINIMAL,"0.82C OFF-AXIS-SKY-SEED bounds=[%.6f %.6f %.6f %.6f]; complete far repeat retained across camera seam",minX,maxX,minY,maxY);}
 if(accepted&&gEnvironmentMeshes.Canvas()&&::rmgxr::inspector::CurrentRoute()){const char*dir=std::getenv("RMG_XR_CANVAS_DIAGNOSTICS");static unsigned captures=0;if(dir&&*dir&&captures++<2)for(unsigned i=0;i<std::min(count,21U);++i){const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];const auto&v=p.vertices[j];LOG(LOG_MINIMAL,"0.78G CANVAS-VERTEX ref=%u clip=[%.7g %.7g %.7g %.7g] rgba=[%.7g %.7g %.7g %.7g] st=[%.7g %.7g]",i,v.x,v.y,v.z,v.w,v.r,v.g,v.b,v.a,v.s,v.t);}}

 if(accepted&&e.cameraCancelled){static unsigned logs=0;if(logs++<6)LOG(LOG_MINIMAL,"1.01C CANCELLED-CAMERA-ENVIRONMENT refs=%u target=%x; rigid camera-origin cancellation",count,e.target);}
 if(accepted&&e.fixedDepth){static unsigned logs=0;if(logs++<6)LOG(LOG_MINIMAL,"0.78D FIXED-DEPTH-ENVIRONMENT refs=%u target=%x; far canvas rotation only",count,e.target);}
 EnvironmentProof proof(accepted);
 proof.finiteSky=accepted&&tooieViewport&&e.cameraCancelled&&gEnvironmentMeshes.AngularOpen();
 if(accepted&&gEnvironmentMeshes.Canvas()){proof.canvas=true;proof.roll=canvasRoll;proof.bounds=e.translatedCanvas?e.bounds:gEnvironmentMeshes.Bounds();if(e.translatedCanvas){proof.phase=-(e.bounds[0]+e.bounds[1])/(2*(e.bounds[1]-e.bounds[0]));static unsigned panels=0;if(panels++<6)LOG(LOG_MINIMAL,"0.82A TRANSLATED-SKY-CANVAS original far panel; periodic same-material continuation; phase=%.6f",proof.phase);}static unsigned logs=0;if(logs++<6)LOG(LOG_MINIMAL,"0.78F ENVIRONMENT-CANVAS complete canvas independent of clip depth; no ROM key; source unchanged");}if(accepted&&dma){proof.dma=true;proof.inverse=inverse;}return proof;
}

// Full-raster procedural sky: perspective scene, primitive-depth source with
// no Z activity, early fog-colour blender, ordinary wrapped texture material.
// RDP texrects have no perspective vertices: capture their original shader,
// then use the existing rotation-only sky canvas rather than a finite plane.
// Early intensity material interpolates two opaque colours over the source
// raster. Keep the original shader/UVs and capture only the clipped aperture.
// Its RGB-copy blender ignores texture alpha; no previous-frame sky is retained.
template<class Params>EnvironmentProof ObserveIntensityRasterSky(const Params&p){
 if(!DirectEnabled()||!overlay::SharedCandidate()||!p.texrect||p.rmgxrCopyPass||p.rmgxrHud||overlay::gSharedPhase.world||overlay::gSharedPhase.geometry||
    !p.vertices||p.verticesCount!=4||gDP.colorImage.width!=VI.width||gDP.colorImage.address==gDP.depthImageAddress||
    gDP.textureImage.format!=G_IM_FMT_I||gDP.otherMode.cycleType!=G_CYC_1CYCLE||gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate||gDP.otherMode.depthSource!=G_ZS_PIXEL||gDP.otherMode.alphaCompare!=G_AC_NONE||
    gDP.otherMode.c1_m1a!=0||gDP.otherMode.c1_m1b!=3||gDP.otherMode.c1_m2a!=0||gDP.otherMode.c1_m2b!=2)return {};
 const auto&c=gDP.combine;if(c.saRGB1!=3||c.sbRGB1!=5||c.mRGB1!=1||c.aRGB1!=5||c.saA1!=1||c.sbA1!=7||c.mA1!=3||c.aA1!=7)return {};
 for(float v:{gDP.primColor.r,gDP.primColor.g,gDP.primColor.b,gDP.envColor.r,gDP.envColor.g,gDP.envColor.b,gDP.primColor.a})if(!std::isfinite(v)||v<0||v>1.001f)return {};
 if(gDP.primColor.a<.999f)return {};
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return {};
 const float w=VI.width,h=two_d::LogicalHeight(VI.height),l=gDP.scissor.ulx,t=gDP.scissor.uly,r=gDP.scissor.lrx,b=gDP.scissor.lry;
 for(float v:{w,h,l,t,r,b})if(!std::isfinite(v))return {};
 if(w<64||h<64||l<0||t<0||r>w||b>h||r-l<w*.8f||b-t<h*.8f||std::abs(l+r-w)>2||std::abs(t+b-h)>2)return {};
 for(unsigned a=0;a<2;++a){const float half=(a?h:w)*.5f;if(!std::isfinite(gSP.viewport.vscale[a])||!std::isfinite(gSP.viewport.vtrans[a])||std::abs(gSP.viewport.vscale[a]-half)>1||std::abs(gSP.viewport.vtrans[a]-half)>1)return {};}
 const auto*v=p.vertices;for(unsigned i=0;i<4;++i){for(float x:{v[i].x,v[i].y,v[i].z,v[i].w,v[i].s0,v[i].t0})if(!std::isfinite(x))return {};if(std::abs(v[i].w-1)>1e-5f||std::abs(v[i].z)>1e-5f)return {};}
 if(v[0].x>l+1||v[1].x<r-1||v[0].y>t+1||v[2].y<b-1||v[0].x<l-w*.125f||v[1].x>r+w*.125f||v[0].y< -h||v[2].y>h*4||
    v[0].x!=v[2].x||v[1].x!=v[3].x||v[0].y!=v[1].y||v[2].y!=v[3].y||v[0].s0!=v[2].s0||v[1].s0!=v[3].s0||v[0].t0!=v[1].t0||v[2].t0!=v[3].t0||
    v[1].s0<=v[0].s0||v[2].t0<=v[0].t0||v[1].s0-v[0].s0>64||v[2].t0-v[0].t0>64)return {};
 camera::Matrix inverse;if(!camera::InverseCameraProjection(&gSP.matrix.projection[0][0],inverse,true)||inverse[0]<=0||inverse[5]<=0)return {};
 EnvironmentProof proof(true);proof.canvas=proof.raster=proof.poleFill=proof.opaqueLive=true;proof.bounds={2*l/w-1,2*r/w-1,1-2*b/h,1-2*t/h};proof.lens={1/inverse[0],1/inverse[5]};return proof;
}

template<class Params>EnvironmentProof ObserveWrappedRasterSky(const Params&p,bool accurate=true,std::array<float,2>cacheScale={1,1}){
 if(auto intensity=ObserveIntensityRasterSky(p))return intensity;
 if(!DirectEnabled()||!overlay::SharedCandidate()||!p.texrect||!p.rmgxrBackdrop||p.rmgxrCopyPass||p.rmgxrHud||
    overlay::gSharedPhase.world||!overlay::GenericUiTarget()||gDP.otherMode.depthSource!=G_ZS_PRIM||
    gDP.otherMode.cycleType!=G_CYC_2CYCLE||gDP.otherMode.c1_m1a!=3||gDP.otherMode.c2_m1a!=0||
    !p.vertices||p.verticesCount!=4)return {};
 camera::Matrix inverse;if(!camera::InversePerspective(&gSP.matrix.projection[0][0],inverse))return {};
 const float sx=gSP.viewport.vscale[0],sy=gSP.viewport.vscale[1],cx=gSP.viewport.vtrans[0],cy=gSP.viewport.vtrans[1];
 for(float v:{sx,sy,cx,cy})if(!std::isfinite(v))return {};
 if(std::abs(sx*2-VI.width)>1||std::abs(sy*2-VI.height)>1||std::abs(cx-sx)>1||std::abs(cy-sy)>1||
    gDP.scissor.ulx>1||gDP.scissor.uly>1||gDP.scissor.lrx<VI.width-1.f||gDP.scissor.lry<VI.height-1.f)return {};
 const auto*tile=gSP.textureTile[0];
 if(!tile||tile->textureMode!=TEXTUREMODE_NORMAL||tile->clamps||tile->clampt||!tile->masks||!tile->maskt)return {};
 for(unsigned t=0;t<2;++t)if(gSP.textureTile[t]&&gSP.textureTile[t]->textureMode!=TEXTUREMODE_NORMAL)return {};
 const auto*v=p.vertices;
 for(unsigned i=0;i<4;++i)for(float value:{v[i].x,v[i].y,v[i].z,v[i].w,v[i].s0,v[i].t0})if(!std::isfinite(value))return {};
 if(std::abs(v[0].x)>1||std::abs(v[0].y)>1||std::abs(v[1].x-VI.width)>1||std::abs(v[1].y)>1||
    std::abs(v[2].x)>1||std::abs(v[2].y-VI.height)>1||std::abs(v[3].x-VI.width)>1||std::abs(v[3].y-VI.height)>1)return {};
 for(unsigned i=0;i<4;++i)if(std::abs(v[i].w-1)>.00001f||std::abs(v[i].z)>.00001f)return {};
 if(v[0].s0!=v[2].s0||v[1].s0!=v[3].s0||v[0].t0!=v[1].t0||v[2].t0!=v[3].t0||
    v[1].s0<=v[0].s0||v[2].t0<=v[0].t0)return {};
 EnvironmentProof proof(true);proof.canvas=proof.raster=proof.poleFill=true;proof.bounds={-1,1,-1,1};
 std::array<float,2>periods{};unsigned used=0;
 if(p.combiner)for(unsigned t=0;t<2;++t)if(p.combiner->usesTile(t)){
  const auto*material=gSP.textureTile[t];if(!material||material->clamps){periods[used++]=0;continue;}
  const float span=accurate||t==0?v[1].s0-v[0].s0:v[1].s1-v[0].s1;
  periods[used++]=::rmgxr::mixed_raster::RasterPeriodFraction(span,material->masks,material->shifts,material->mirrors!=0,accurate,cacheScale[t]);
 }
 proof.periodic=::rmgxr::mixed_raster::RasterMaterialWindow(periods,used,proof.bounds,proof.phase);
 if(proof.periodic){static unsigned joins=0;if(joins++<6)LOG(LOG_MINIMAL,"1.05D RASTER-MATERIAL-PERIOD bounds=[%.6f %.6f] phase=%.6f textures=%u; complete live cycles, no stretch",proof.bounds[0],proof.bounds[1],proof.phase,used);}

 static unsigned notes=0;if(notes++<6)LOG(LOG_MINIMAL,"1.05B WRAPPED-RASTER-SKY full source texrect; fog blender and wrapped material; live rotation-only canvas");
 return proof;
}
