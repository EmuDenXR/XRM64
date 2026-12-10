#include "RMGXRStageRasterOverlay.h"
#include "fixtures/stage_overlay.h"
#include "fixtures/double_cursor_mask.h"
#include "fixtures/cursor_surface_6680.h"
#include <cassert>
#include <iostream>
struct Vertex{float x,y,z,w;unsigned modify=0;};
struct Params{Vertex*vertices;unsigned verticesCount=6;void*elements=nullptr;unsigned elementsCount=0,elementsType=0;};
int main(){namespace a=rmgxr::screen_attachment;a::View view;view.frame=7;view.colour=3887104;view.viewport={160,120,.499f,160,120,.499f};std::copy_n(stageProjection,16,view.projection.begin());
 a::StageOverlay stage;std::array<rmgxr::camera::Matrix,2>native{};for(auto&m:native)m[0]=m[5]=m[10]=m[15]=1;native[0][12]=-.03f;native[1][12]=.03f;
 for(const auto&row:stageVertices){Vertex v[6];for(unsigned i=0;i<6;++i)v[i]={row[i][0],row[i][1],row[i][2],row[i][3],0};stage.Observe(view,Params{v},native,true);}
 assert(stage.draws==72&&!stage.blocked);std::array<rmgxr::camera::Matrix,2>out;
 std::array<float,4> cursor{142,170,198,193};assert(stage.RouteCursor(view,cursor,true,out));float picked;assert(stage.PickDepth(cursor,picked));
 rmgxr::camera::Matrix plane;assert(rmgxr::screen_geometry::RasterPlaneAtDepth(view.viewport.data(),view.viewport.data()+3,picked,plane));
 for(unsigned eye=0;eye<2;++eye)assert(out[eye]==rmgxr::camera::Multiply(native[eye],plane));
 const auto proven=stage;std::array<float,4>r=cursor;std::array<float,8>uv{0,0,320,0,0,4,320,4};
 for(unsigned bad=0;bad<8;++bad){stage=proven;auto v=view;auto rect=r;auto tex=uv;
  if(bad==0)++v.frame;if(bad==1)++v.colour;if(bad==2)v.projection[0]*=1.1f;if(bad==3)stage.blocked=true;
  if(bad==4)stage.draws=1;if(bad==5)rect={100,0,220,4};if(bad==6)rect={0,0,320,4};if(bad==7)stage.bounds={0,0,320,240};
  assert(!stage.RouteCursor(v,rect,true,out));
 }
 std::array<unsigned char,64*32*4>rgba{};
 for(unsigned y=0;y<24;++y)for(unsigned x=0;x<56;++x)if((x<7||x>=49)&&(y<7||y>=17)&&((x<2||x>=54)||(y<2||y>=22))){auto*q=rgba.data()+(y*64+x)*4;q[0]=q[1]=q[2]=q[3]=255;}
 assert(a::CursorShape(rgba.data(),64,32));auto solid=rgba;for(auto&v:solid)v=255;assert(!a::CursorShape(solid.data(),64,32));
 for(unsigned i=0;i<64*32;++i)rgba[i*4+1]=0;assert(!a::CursorShape(rgba.data(),64,32));
 std::array<unsigned char,cursorMaskWidth*cursorMaskHeight*4>observed{};
 for(const auto&q:capturedCursorPixels){auto*p=observed.data()+(q[1]*cursorMaskWidth+q[0])*4;p[0]=p[1]=p[2]=p[3]=255;}
 assert(a::CursorShape(observed.data(),cursorMaskWidth,cursorMaskHeight));
 // Removing one of the eight L corners must not become a complete cursor.
 for(unsigned missing=0;missing<8;++missing){auto broken=observed;
  for(const auto&q:capturedCursorPixels){const unsigned cell=unsigned(q[0]>=22),side=unsigned((q[0]-(cell?22:3))>=9),bottom=unsigned(q[1]>=12);
   if(cell*4+side+2*bottom==missing)broken[(q[1]*cursorMaskWidth+q[0])*4+3]=0;
  }assert(!a::CursorShape(broken.data(),cursorMaskWidth,cursorMaskHeight));
 }
 a::StageOverlay current;auto currentView=view;currentView.frame=8;currentView.colour=4040704;std::copy_n(observedCursorStageProjection,16,currentView.projection.begin());
 for(const auto&row:observedCursorStageVertices){Vertex v[6];for(unsigned i=0;i<6;++i)v[i]={row[i][0],row[i][1],row[i][2],row[i][3],0};current.Observe(currentView,Params{v},native,true);}
 assert(current.RouteCursor(currentView,{142,95,198,118},a::CursorShape(observed.data(),cursorMaskWidth,cursorMaskHeight),out));

 stage.Reset();assert(!stage.RouteCursor(view,r,true,out));std::cout<<"Stage overlay PASS:72 captured world batches,actual small cursor, triangle ray picks, shared front-depth/source viewport, independent eyes; frame/target/lens/partial/nonstage/full-image negatives\n";
}
