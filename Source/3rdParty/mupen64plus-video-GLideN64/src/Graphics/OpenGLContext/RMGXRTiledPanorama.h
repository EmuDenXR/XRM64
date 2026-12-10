#pragma once
#include "RMGXRNativeSkyMath.h"
namespace rmgxr::panorama {
// Headerless wrapped tilemap family: eight unique columns, two wrap columns,
// eight rows, independent RGBA16 32-square tiles. No ROM/segment/offset keys.
struct Grid {uint32_t base=0,table=0,segment=0;std::array<uint32_t,80> tiles{};};
inline bool Validate(const uint8_t*ram,uint32_t size,uint32_t base,uint32_t table,unsigned segment,uint32_t texture,Grid&out){
 if(!ram||(base&3)||(table&3)||base>=size||table>size-base||size-base-table<320||segment>15)return false;
 Grid grid;grid.base=base;grid.table=table;grid.segment=segment;bool member=false;
 for(unsigned i=0;i<80;++i){
  const auto pointer=sky::Word(ram,base+table+i*4),offset=pointer&0xffffffU;
  if((pointer>>24)!=segment||offset%2048||offset>table||table-offset<2048||offset>size-base||size-base-offset<2048)return false;
  grid.tiles[i]=base+offset;member|=grid.tiles[i]==texture;
  if(i%10>=8&&grid.tiles[i]!=grid.tiles[i-8])return false;
 }
 if(!member)return false;out=grid;return true;
}
inline bool Find(const uint8_t*ram,uint32_t size,const uint32_t*segments,uint32_t texture,Grid&out){
 if(!ram||!segments||size<320)return false;bool found=false;
 for(unsigned segment=0;segment<16;++segment){
  const uint32_t base=segments[segment]&0xffffffU;
  if(base>=size||texture<base||texture-base>=0x40000U)continue;
  const auto bound=std::min<uint32_t>(0x40000U,size-base);
  for(uint32_t offset=2048;offset+320<=bound;offset+=4){
   const auto first=sky::Word(ram,base+offset);
   if((first>>24)!=segment||(first&0xffffffU)%2048||
      first!=sky::Word(ram,base+offset+32)||sky::Word(ram,base+offset+4)!=sky::Word(ram,base+offset+36))continue;
   Grid candidate;if(!Validate(ram,size,base,offset,segment,texture,candidate))continue;
   if(found&&(out.base!=candidate.base||out.table!=candidate.table))return false;
   out=candidate;found=true;
  }
 }
 return found;
}
inline bool Origin(const float*p,float width,float height,float&u,float&pitch){
 if(!p||width<1||height<1)return false;
 for(unsigned i=0;i<16;++i)if(!std::isfinite(p[i]))return false;
 for(unsigned i:{1U,2U,3U,4U,6U,7U,8U,9U,11U})if(std::abs(p[i])>.000001f)return false;
 if(std::abs(p[0]*width-2)>.02f||std::abs(p[5]*height-2)>.02f||std::abs(p[15]-1)>.001f||std::abs(p[10]+2.f/3)>.003f||std::abs(p[14]+1)>.003f)return false;
 const float left=(-1-p[12])/p[0],bottom=(-1-p[13])/p[5];
 if(left< -2||left>4*width+2||bottom< -2||bottom>3*height+2)return false;
 u=(left+width*.5f)/(4*width);pitch=(bottom-height*1.5f)*sky::Pi/(height*3);return true;
}
template<class Params>bool Matches(const Grid&grid,uint32_t texture,const Params&p,const float*m,float width,float height){
 const unsigned count=p.elements?p.elementsCount:p.verticesCount;if(!count||!p.vertices)return false;
 for(unsigned tile=0;tile<80;++tile){
  if(grid.tiles[tile]!=texture)continue;
  const float left=(tile%10)*width*.5f,right=left+width*.5f,top=4*height-(tile/10)*height*.5f,bottom=top-height*.5f;
  bool okay=true;
  for(unsigned i=0;i<count;++i){
   const unsigned j=!p.elements?i:unsigned(p.elementsType)==0x1401U?static_cast<const uint8_t*>(p.elements)[i]:unsigned(p.elementsType)==0x1403U?static_cast<const uint16_t*>(p.elements)[i]:p.verticesCount;
   if(j>=p.verticesCount){okay=false;break;}const auto&v=p.vertices[j];
   const float x=(v.x-m[12])/m[0],y=(v.y-m[13])/m[5];
   if(!std::isfinite(x)||!std::isfinite(y)||x<left-4||x>right+4||y<bottom-4||y>top+4){okay=false;break;}
  }
  if(okay)return true;
 }
 return false;
}
inline uint32_t Fingerprint(const uint8_t*ram,const Grid&grid){uint32_t h=2166136261U;for(unsigned r=0;r<8;++r)for(unsigned c=0;c<8;++c){const auto at=grid.tiles[r*10+c];for(unsigned i=0;i<2048;++i){h^=ram[at+i];h*=16777619U;}}return h;}
inline void DecodeLayers(const uint8_t*ram,const Grid&grid,std::vector<uint8_t>&pixels){
 pixels.resize(64*32*32*4);
 for(unsigned layer=0;layer<64;++layer){const auto at=grid.tiles[(layer/8)*10+layer%8];for(unsigned i=0;i<1024;++i){const unsigned value=(unsigned(ram[(at+i*2)^3])<<8)|ram[(at+i*2+1)^3];for(unsigned k=0;k<3;++k){unsigned c=(value>>(11-k*5))&31;pixels[(layer*1024+i)*4+k]=uint8_t((c<<3)|(c>>2));}pixels[(layer*1024+i)*4+3]=255;}}
}
// One-texel gutters contain the actual neighbouring source pixels. Hardware
// bilinear filtering then crosses a layer edge exactly as the reference does.
inline void DecodeBorderedLayers(const uint8_t*ram,const Grid&grid,std::vector<uint8_t>&pixels){
 pixels.resize(64*34*34*4);
 for(int layer=0;layer<64;++layer)for(int y=0;y<34;++y)for(int x=0;x<34;++x){
  const int gx=((layer%8)*32+x-1+256)%256,gy=std::clamp((layer/8)*32+y-1,0,255);
  const auto tile=grid.tiles[(gy/32)*10+gx/32],at=tile+((gy%32)*32+gx%32)*2;
  const unsigned value=(unsigned(ram[at^3])<<8)|ram[(at+1)^3];const auto out=((layer*34+y)*34+x)*4;
  for(unsigned k=0;k<3;++k){const unsigned c=(value>>(11-k*5))&31;pixels[out+k]=uint8_t((c<<3)|(c>>2));}pixels[out+3]=255;
 }
}
inline const char* Fragment(){return R"GLSL(#version 330 core
in vec2 skyNdc;out vec4 skyColor;
uniform sampler2DArray skyTiles;
uniform vec4 skyRays[3];uniform vec2 skyOrigin;uniform vec3 skyTint;
void main(){
 vec3 d=normalize(mat3(skyRays[0].xyz,skyRays[1].xyz,skyRays[2].xyz)*vec3(skyNdc,1));
 float cp=cos(skyOrigin.y),sp=sin(skyOrigin.y);vec3 world=vec3(d.x,cp*d.y-sp*d.z,-sp*d.y-cp*d.z);
 vec2 uv=vec2(skyOrigin.x+atan(world.x,world.z)/6.28318530718,0.5-asin(clamp(world.y,-1.0,1.0))*0.75/3.14159265359);
 vec2 texel=vec2(fract(uv.x),clamp(uv.y,0.0,1.0))*256.0;
 vec2 tile=min(floor(texel/32.0),vec2(7));vec2 local=texel-tile*32.0;
 vec3 color=texture(skyTiles,vec3((local+1.0)/34.0,tile.y*8.0+tile.x)).rgb;
 skyColor=vec4(color*skyTint,1);
}
)GLSL";}
} // namespace rmgxr::panorama
