#include "RMGXRFlatRepeat.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace rmgxr;
 raster_panorama::Command c{true,0x200210,296,200,2,1,0,12,20,296,200,0,0,true};
 unsigned plans=0;
 for(float split:{103.f,199.f,263.f})for(unsigned row=0;row<34;++row)for(unsigned side=0;side<2;++side){
  float top=20+row*6,bottom=std::min(220.f,top+6);
  raster_panorama::Tile t{c,{side?split:12,top,side?308:split,bottom},true};flat_repeat::Plan p;
  assert(flat_repeat::Make(t,320,240,p,4)&&p.mesh.size()==54);
  for(unsigned copy=0;copy<9;++copy)for(unsigned i=0;i<6;++i){const auto&v=p.mesh[copy*6+i];const auto&centre=p.mesh[4*6+i];
   assert(std::abs(v[0]-centre[0]-(int(copy)-4)*1.85f)<.00001f&&v[1]==centre[1]&&v[2]==centre[2]&&v[3]==centre[3]);
   for(float x:v)assert(std::isfinite(x));}
  ++plans;
 }
 raster_panorama::Tile t{c,{12,20,263,26},true};flat_repeat::Plan p;
 assert(flat_repeat::SourceSafe(c,320,240,0x300000,2,0x350000));
 assert(!flat_repeat::SourceSafe(c,320,240,c.source-200,2,0x350000));
 assert(!flat_repeat::SourceSafe(c,320,240,0x300000,2,c.source+100));
 assert(!flat_repeat::SourceSafe(c,320,240,0x300000,4,0x350000));
 t.command.inferred=false;assert(!flat_repeat::Make(t,320,240,p));
 t.command=c;t.command.x=0;t.command.width=320;t.command.w=320;assert(!flat_repeat::Make(t,320,240,p));
 t.command=c;t.command.width=32;assert(!flat_repeat::Make(t,320,240,p));
 t.command=c;t.command.format=0;assert(!flat_repeat::Make(t,320,240,p));
 t.command=c;t.pixels[3]=NAN;assert(!flat_repeat::Make(t,320,240,p));
 for(unsigned copies:{0u,1u,4u,16u})for(float shift:{0.f,45.f,-100.f,140.f}){
  std::vector<std::array<float,2>> intervals;
  for(unsigned side=0;side<2;++side){raster_panorama::Tile tile{c,{side?263.f:12.f,20,side?308.f:263.f,26},true};
   assert(flat_repeat::Make(tile,320,240,p,copies,shift));
   for(unsigned i=0;i<p.mesh.size();i+=6){intervals.push_back({p.mesh[i][0],p.mesh[i+1][0]});for(unsigned j=0;j<6;++j){const auto&v=p.mesh[i+j];assert(v[1]>=.78332f&&v[1]<=.83334f&&v[2]>=-.00001f&&v[2]<=1.00001f);}}
  }
  std::sort(intervals.begin(),intervals.end());float cursor=-.925f-copies*1.85f;
  for(auto interval:intervals){assert(std::abs(interval[0]-cursor)<.00001f);cursor=interval[1];}
  assert(std::abs(cursor-(.925f+copies*1.85f))<.00001f);
 }
 flat_repeat::PhaseControl phase;c.wrapPhaseValid=true;c.wrapPhase=10;
 assert(phase.Update(1,7,c,0)==0);c.wrapPhase=40;assert(phase.Update(2,7,c,0)==30);
 c.wrapPhase=50;assert(phase.Update(2,7,c,0)==30); // Same-source-frame latch.
 c.wrapPhase=90;assert(phase.Update(3,7,c,0)==80);assert(phase.Update(4,7,c,2)==80); // No speed-change jump.
 c.wrapPhase=100;assert(phase.Update(5,7,c,2)==70);c.wrapPhase=280;assert(phase.Update(6,7,c,1)==0);
 c.wrapPhase=4;assert(phase.Update(7,7,c,0)==20); // Correct wrap direction: 280 -> 4 is +20.
 ++c.source;assert(phase.Update(8,7,c,0)==0);c.wrapPhaseValid=false;assert(phase.Update(9,7,c,0)==0);
 raster_panorama::RowStream rows;raster_panorama::Command inferred;
 auto feed=[&](bool inconsistent){for(unsigned row=0;row<34;++row)for(unsigned side=0;side<2;++side){float split=263+(inconsistent&&row==10?3:0),top=20+6*row;assert(rows.Observe(8,320,240,0x200210+296*6*row,296,{side?split:12,top,side?308:split,std::min(220.f,top+6)}));}};
 feed(false);rows.Finish(true,0x7fffff);feed(false);rows.Finish(true,0x7fffff);feed(false);assert(rows.Current(inferred,0x7fffff)&&inferred.wrapPhaseValid&&inferred.wrapPhase==45);rows.Finish(true,0x7fffff);
 feed(true);rows.Finish(true,0x7fffff);feed(false);assert(rows.Current(inferred,0x7fffff)&&!inferred.wrapPhaseValid);

 // Captured main-screen full-width I8/CI8 layers: 33px is not a COPY row.
 struct V {float x,y,s0,s1=0;};
 struct P {bool texrect=true,rmgxrCopyPass=false,rmgxrBackdrop=true;V*vertices;unsigned verticesCount=4;raster_panorama::Command rmgxrRasterCommand{};};
 V verts[]={{10,10,4},{310,10,304},{10,43,4},{310,43,304}};P input;input.vertices=verts;
 raster_panorama::Tile strip;
 {raster_panorama::DrawScope scope(input);strip=raster_panorama::drawTile;assert(strip.valid&&std::abs(strip.phase-4)<1e-5f&&strip.phasePeriod==1);}
 auto& sc=strip.command;sc.source=3422672;sc.width=300;sc.height=172;sc.x=10;sc.y=10;sc.w=300;sc.h=172;sc.format=4;sc.size=1;sc.screenStrip=true;sc.wrapPhaseValid=true;sc.wrapPhase=4;sc.phasePeriod=32;
 assert(flat_repeat::Make(strip,320,240,p,4));
 sc.format=2;assert(flat_repeat::Make(strip,320,240,p,0));
 strip.pixels[2]=200;assert(!flat_repeat::Make(strip,320,240,p,4));strip.pixels[2]=310;
 sc.h=30;assert(!flat_repeat::Make(strip,320,240,p,4));sc.h=172;
 strip.pixels[3]=80;assert(!flat_repeat::Make(strip,320,240,p,4));strip.pixels[3]=43;
 flat_repeat::StripPhases layerPhases;
 assert(layerPhases.Update(1,1,strip,0)==0);sc.wrapPhase=14;assert(layerPhases.Update(2,1,strip,0)==10);
 auto second=strip;second.command.source+=2048;second.command.wrapPhase=23;
 assert(layerPhases.Update(2,1,second,0)==0);second.command.wrapPhase=3;
 assert(layerPhases.Update(3,1,second,0)==12); // texture period wrap, separate from screen width
 sc.wrapPhase=24;assert(layerPhases.Update(3,1,strip,0)==-12);
 strip.pixels[3]=41;sc.wrapPhase=26;assert(layerPhases.Update(4,1,strip,0)==-10); // Vertical camera cropping cannot restart horizontal phase.
 assert(layerPhases.Update(7,1,strip,0)==0); // Scene gap invalidates phase history.
 verts[3].s0=300;{raster_panorama::DrawScope scope(input);assert(raster_panorama::drawTile.phasePeriod==0);}
 std::cout<<"Full-width planar strips PASS: captured I8/CI8 geometry, live UV phase, separate layers, wrap and scene reset, local/HUD/oversize/rotated-UV exclusions\n";
 std::cout<<plans<<" flat repeat plans PASS: nine identical coplanar copies, original centre/UV/vertical bounds, moving split/final partial row, explicit-command/menu/HUD/format/invalid guards\n";
 std::cout<<"Variable copies and phase PASS: fixed coverage at 0/1/4/16 per side, clipped UV seams, freeze/half/normal/double controller, source-frame latch, non-native speed continuity, native-speed reset, wrap and source reset; consistent-row phase evidence\n";
}
