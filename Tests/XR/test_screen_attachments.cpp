#include "RMGXRScreenAttachments.h"
#include "RMGXREnvironmentMesh.h"
#include "RMGXRGameCameraPolicy.h"
#include <cassert>
#include <iostream>
#include <vector>
unsigned char dummy=0;unsigned char*HEADER=&dummy;
using namespace rmgxr;
std::vector<unsigned char> glow(unsigned n,bool corner=false,bool ring=false){std::vector<unsigned char>p(n*n*4);for(unsigned y=0;y<n;++y)for(unsigned x=0;x<n;++x){auto i=(y*n+x)*4;float r=std::hypot((x+.5f)/n-(corner?0:.5f),(y+.5f)/n-(corner?0:.5f));float a=ring?std::exp(-std::pow((r-.33f)/.12f,2)):std::exp(-r*r/(corner?.15f:.04f));p[i]=p[i+1]=p[i+2]=255;p[i+3]=unsigned(a*255);}return p;}
int main(){_putenv_s("RMG_XR_GENERIC_PROJECTION","1");using namespace screen_attachment;
 auto p=glow(32);assert(GlowShape(p.data(),32,32)==Glow::Whole);auto q=glow(32,true);assert(GlowShape(q.data(),32,32)==Glow::Partial);auto ring=glow(32,false,true);assert(GlowShape(ring.data(),32,32)==Glow::Partial);
 auto plain=p;for(unsigned i=0;i<1024;++i)plain[i*4+3]=255;assert(GlowShape(plain.data(),32,32)==Glow::None);auto coloured=p;for(unsigned i=0;i<1024;++i)coloured[i*4]=0;assert(GlowShape(coloured.data(),32,32)==Glow::None);auto striped=p;for(unsigned y=0;y<32;++y)for(unsigned x=0;x<32;++x)striped[(y*32+x)*4+3]=(x/4)%2?255:0;assert(GlowShape(striped.data(),32,32)==Glow::None);assert(GlowShape(nullptr,32,32)==Glow::None);
 View v;v.frame=18761;v.colour=0x1000;v.depth=0x2000;v.viewport={154,226,.142578125f,160,240,.85546875f};v.projection={1.00186157f,0,0,0,0,0,1.0019989f,1,0,1.35968018f,0,0,0,0,-10.0100098f,0};
 OpticalRun run;assert(!run.Accept(v,10,Glow::Partial));assert(run.Accept(v,10,Glow::Whole));assert(run.Accept(v,10,Glow::Partial));assert(!run.Accept(v,11,Glow::Partial));run.Accept(v,10,Glow::Whole);auto other=v;++other.frame;assert(!run.Accept(other,10,Glow::Partial));

 // 1.13N captured failure: two proved discs and ring ghosts reached the eyes,
 // but artist-drawn halo quarters 485..488/495..498 remained on HUD. Their
 // textures may correctly fail the radial-shape test. Recover their source
 // relationship to the emitter, never a texture-address whitelist.
 const std::array<float,4>sunA{119.75f,79.5f,158,156.25f},sunB{96.5f,123,125.25f,180.75f};
 const std::array<std::array<float,4>,8>halo{{{110.25f,60.5f,139,118},{139,60.5f,167.5f,118},{110.25f,118,139,175.25f},{139,118,167.5f,175.25f},{90.5f,111,111,152},{111,111,131.25f,152},{90.5f,152,111,192.75f},{111,152,131.25f,192.75f}}};
 OpticalRun optical;auto seed=[&]{optical.Reset();assert(optical.Accept(v,123,Glow::Whole,&sunA,1,true));assert(optical.Accept(v,123,Glow::Whole,&sunB,1,true));};seed();
 for(unsigned i=0;i<4;++i)assert(optical.Accept(v,123,Glow::None,&halo[i],.113725498f,true));
 const std::array<float,4>ghost{126,112,161.75f,183.75f};for(unsigned i=0;i<6;++i)assert(optical.Accept(v,123,Glow::Whole,&ghost,.113725498f,true));
 assert(optical.emitterCount==2); // Translucent ghosts cannot replace the two emitters.
 for(unsigned i=4;i<8;++i)assert(optical.Accept(v,123,Glow::None,&halo[i],.18f,true));
 assert(optical.emitters[0].quadrants==15&&optical.emitters[1].quadrants==15);
 assert(!optical.Accept(v,123,Glow::None,&halo[7],.18f,true)); // No duplicate quadrant.
 seed();assert(!optical.Accept(v,124,Glow::None,&halo[0],.1f,true));
 seed();assert(!optical.Accept(other,123,Glow::None,&halo[0],.1f,true));
 seed();assert(!optical.Accept(v,123,Glow::None,&halo[0],1,true));
 seed();assert(!optical.Accept(v,123,Glow::None,&halo[0],.1f,false));
 seed();auto unrelated=halo[0];unrelated[0]+=8;unrelated[2]+=8;assert(!optical.Accept(v,123,Glow::None,&unrelated,.1f,true));
 seed();auto huge=halo[0];huge[0]-=100;assert(!optical.Accept(v,123,Glow::None,&huge,.1f,true));
 optical.Reset();assert(!optical.Accept(v,123,Glow::None,&halo[0],.1f,true));
 seed();for(unsigned i=0;i<30;++i)assert(optical.Accept(v,123,Glow::Whole,&ghost,.1f,true));assert(!optical.Accept(v,123,Glow::Whole,&ghost,.1f,true));
 camera::Matrix identity{};identity[0]=identity[5]=identity[10]=identity[15]=1;std::array<camera::Matrix,2>eyes{identity,identity};eyes[0][12]=-.03f;eyes[1][12]=.03f;
 Actors actors;View actorView=v;actorView.projection={.840179443f,-.0110473633f,.0628509521f,.0626068115f,-.0527038574f,.000396728516f,1.00202942f,.998031616f,.00813293457f,1.14248657f,.000244140625f,.000244140625f,0,0,-10.0200348f,0};assert(!actorView.Same(v)&&actorView.SameScope(v));float origin[]={89.72f,-14.01f,828.80f,837.131714f};origin[0]=(176.50494f-160)/154*origin[3];origin[1]=(240-243.78314f)/226*origin[3];actors.Observe(actorView,origin,eyes);assert(actors.count==1);actors.Observe(actorView,origin,eyes);assert(actors.count==1);
 Actor actor;ShadowPair pair;const std::array<float,4>black{0,0,0,.501960814f},white{1,1,1,.501960814f};assert(pair.Route(v,{174,232,181,246},649448,black,actors,actor));assert(pair.Route(v,{173,230,180,244},649448,white,actors,actor));assert(std::abs(actor.w-837.131714f)<.001f);
 assert(!pair.Route(v,{173,230,180,244},649448,white,actors,actor));assert(!pair.Route(v,{10,10,17,24},649448,black,actors,actor));assert(!pair.Route(v,{174,232,176,236},649448,{0,1,0,1},actors,actor));assert(!pair.Route(other,{174,232,181,246},649448,black,actors,actor));
 assert(pair.Route(v,{174,232,181,246},649448,black,actors,actor));assert(!pair.Route(v,{173,230,180,244},649449,white,actors,actor));
 std::array<camera::Matrix,2>clip;assert(LabelClip(actor,v,clip));float x=176.5f,y=237;for(unsigned eye=0;eye<2;++eye){assert(std::abs((clip[eye][0]*x+clip[eye][12])-((x-160)/154+eyes[eye][12]))<1e-5f);assert(clip[eye][14]==actor.z);}
 // Captured Stage One: opaque 8-neighbour outlined glyph12px high
 // on a240-line viewport sat near a real actor, so the old absolute36px
 // gate moved the outline into world while its yellow centre stayed HUD.
 // The smaller Racer rank glyph14px on452 viewport lines must remain admitted.
 View narrative=v;narrative.viewport={160,120,.499023438f,160,120,.499023438f};Actors sceneActors;
 float nearby[]={-.17f,0,98.f,100.f};nearby[0]=(133.f-160)/160*100;nearby[1]=(120-130.f)/120*100;sceneActors.Observe(narrative,nearby,eyes);
 const std::array<std::array<float,4>,8>outline{{{129,111,134,123},{131,113,136,125},{131,111,136,123},{129,113,134,125},{129,112,134,124},{131,112,136,124},{130,111,135,123},{130,113,135,125}}};
 for(float opacity:{1.f,.5f,.1f})for(const auto&r:outline){screen_attachment::Actor wouldAttach;assert(sceneActors.Near(narrative,r,wouldAttach));ShadowPair hud;assert(!hud.Route(narrative,r,897696,{0,0,0,opacity},sceneActors,actor));assert(!hud.Route(narrative,{130,112,135,124},897696,{1,1,0,opacity},sceneActors,actor));}
 // Relative sizing is invariant when the same raster image is doubled.
 View doubled=narrative;for(unsigned i:{0U,1U,3U,4U})doubled.viewport[i]*=2;Actors doubleActors;doubleActors.Observe(doubled,nearby,eyes);ShadowPair doublePair;assert(!doublePair.Route(doubled,{258,222,268,246},897696,black,doubleActors,actor));
 camera::Matrix inverse;assert(camera_policy::Inverse(v.projection.data(),inverse));camera::Matrix rayA,rayB,plane;auto translated=eyes[0];translated[12]+=100;translated[13]-=200;assert(environment_mesh::RotationOnly(inverse,eyes[0],rayA));assert(environment_mesh::RotationOnly(inverse,translated,rayB));assert(rayA==rayB);assert(screen_geometry::RasterPlaneAtDepth(v.viewport.data(),v.viewport.data()+3,1,plane));auto sky=camera::Multiply(rayA,plane);for(unsigned c=0;c<4;++c)assert(std::abs(sky[c*4+2]-.9999f*sky[c*4+3])<1e-5);
 actors.Reset();assert(!actors.Near(v,{174,232,181,246},actor));
 std::cout<<"Screen attachments PASS: captured Racer lens/viewport and rank glyphs, radial disc/ring/quarter positives, opaque/coloured/striped negatives, optical run boundaries/captured two-emitter eight-tile halos and negatives, same-frame actor/depth plane, shadow pairs and fixed HUD/outlined Stage One negatives across opacity/resolution, sky translation/IPD invariance\n";
}
