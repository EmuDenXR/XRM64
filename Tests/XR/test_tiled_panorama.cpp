#include <cassert>
#include <iostream>
#include "RMGXRTiledPanorama.h"
namespace p=rmgxr::panorama;
void word(std::vector<uint8_t>&ram,unsigned at,unsigned value){std::memcpy(ram.data()+at,&value,4);}
int main(){
 std::vector<uint8_t>ram(4*1024*1024);unsigned segments[16]{};unsigned cases=0;
 for(unsigned segment:{3U,11U}){
  std::fill(ram.begin(),ram.end(),0);std::fill(segments,segments+16,0);const unsigned base=0x100000,table=0x22a44;segments[segment]=base;
  for(unsigned row=0;row<8;++row)for(unsigned col=0;col<10;++col)word(ram,base+table+(row*10+col)*4,(segment<<24)|(row*8+col%8)*2048);
  const unsigned texture=base+28*2048;p::Grid grid;assert(p::Find(ram.data(),ram.size(),segments,texture,grid));assert(grid.base==base&&grid.table==table&&grid.segment==segment);++cases;
  assert(!p::Validate(ram.data(),base+table+319,base,table,segment,texture,grid));assert(!p::Validate(nullptr,ram.size(),base,table,segment,texture,grid));assert(!p::Validate(ram.data(),ram.size(),base+1,table,segment,texture,grid));assert(!p::Validate(ram.data(),ram.size(),base,table,segment,base+0x21000,grid));cases+=3;
  word(ram,base+table+8*4,(segment<<24)|2048);assert(!p::Find(ram.data(),ram.size(),segments,texture,grid));word(ram,base+table+8*4,segment<<24);++cases;
  assert(p::Validate(ram.data(),ram.size(),base,table,segment,texture,grid));
  const float m[]={.00624084473f,0,0,0,0,.00833129883f,0,0,0,0,-.666656494f,0,-5,-3.71665955f,-1,1};float u=0,pitch=0;assert(p::Origin(m,320,240,u,pitch));assert(u>.62f&&u<.64f);++cases;
  struct Vertex{float x,y;};Vertex vertices[]={{-1,.282364f},{-.007324f,.282364f},{-.007324f,1},{-1,1}};
  unsigned short indices[]={0,1,2,0,2,3};struct Params{Vertex*vertices;unsigned verticesCount;const void*elements;unsigned elementsCount;unsigned elementsType;}params{vertices,4,indices,6,0x1403};
  assert(p::Matches(grid,texture,params,m,320,240));assert(!p::Matches(grid,base,params,m,320,240));indices[0]=100;assert(!p::Matches(grid,texture,params,m,320,240));indices[0]=0;cases+=3;
  std::vector<uint8_t>pixels;auto hash=p::Fingerprint(ram.data(),grid);ram[(texture+0)^3]=0xf8;ram[(texture+1)^3]=1;assert(p::Fingerprint(ram.data(),grid)!=hash);p::DecodeLayers(ram.data(),grid,pixels);assert(pixels.size()==64*32*32*4);assert(pixels[28*4096]==255&&pixels[28*4096+1]==0&&pixels[28*4096+2]==0&&pixels[28*4096+3]==255);++cases;
 }
 std::cout<<cases<<" tiled panorama checks PASS: relocated tables, arbitrary segments, wrapped topology/member/extent/bounds guards, source projection/tile coupling, independent layers and live updates\n";
}
