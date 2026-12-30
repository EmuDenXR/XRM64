#pragma once
#include "gSP.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <limits>
namespace rmgxr::eye_cull {
struct Batch {const SPVertex*vertices=nullptr;unsigned count=0;const void*indices=nullptr;unsigned references=0,indexType=0,mode=0;};
inline thread_local const Batch*current=nullptr;
class Scope{
 const Batch*previous;Batch batch;
public:
 template<class P>explicit Scope(const P&p):previous(current),batch{p.vertices,p.verticesCount,p.elements,p.elements?p.elementsCount:p.verticesCount,unsigned(p.elementsType),unsigned(p.mode)}{current=&batch;}
 ~Scope(){current=previous;}
};
inline bool Enabled(){static const bool enabled=[]{const char*p=std::getenv("RMG_XR_NATIVE_EYE_CULL");return !p||p[0]!='0';}();return enabled;}
// Use the exact two matrices that will reach the shader, not the game camera.
// A common outside plane for every referenced vertex proves trivial rejection.
// Expanded bounds plus a roundoff bound retain edge/uncertain geometry.
inline std::array<bool,2> Visible(const std::array<std::array<float,16>,2>&matrix){
 const auto*b=current;
 if(!b||!b->vertices||!b->count||b->references<3||b->references>65536||(b->mode!=4&&b->mode!=5&&b->mode!=6)||
    (b->indices&&b->indexType!=0x1401&&b->indexType!=0x1403))return {true,true};
 for(const auto&m:matrix)for(float v:m)if(!std::isfinite(v))return {true,true};
 // The outside masks only lose bits. Repeating a referenced vertex cannot
 // change the proof for either eye. Keep the visited set local to this draw.
 std::uint64_t seen=0;
 unsigned outside[2]{63,63};
 for(unsigned i=0;i<b->references;++i){
  const unsigned index=!b->indices?i:b->indexType==0x1401?static_cast<const unsigned char*>(b->indices)[i]:static_cast<const unsigned short*>(b->indices)[i];
  if(index>=b->count)return {true,true};
  if(b->indices && index<64){
   const auto bit=std::uint64_t(1)<<index;
   if(seen&bit)continue;
   seen|=bit;
  }
  const auto&v=b->vertices[index];
  if(v.modify||!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(v.w))return {true,true};
  const double input[]{v.x,v.y,v.z,v.w};
  for(unsigned eye=0;eye<2;++eye){
   if(!outside[eye])continue;
   // Once only one plane remains, the other axes cannot affect rejection.
   // Keep the original term order, error bounds and strict inequalities.
   const unsigned planes=outside[eye];
   if(!(planes&(planes-1))){
    const unsigned row=planes<4?0:planes<16?1:2;
    double a=0,w=0,ea=0,ew=0;
    for(unsigned col=0;col<4;++col){
     const double x=double(matrix[eye][col*4+row])*input[col],y=double(matrix[eye][col*4+3])*input[col];
     a+=x;w+=y;
     ea+=std::abs(x)*16*std::numeric_limits<float>::epsilon();
     ew+=std::abs(y)*16*std::numeric_limits<float>::epsilon();
    }
    const double margin=std::max(.0001,std::abs(w)*.02)+ea+ew;
    const bool negative=planes==(1U<<(2*row));
    if(!(negative ? a< -w-margin : a>w+margin))outside[eye]=0;
    continue;
   }
   double q[4]{},error[4]{};
   for(unsigned row=0;row<4;++row)for(unsigned col=0;col<4;++col){const double term=double(matrix[eye][col*4+row])*input[col];q[row]+=term;error[row]+=std::abs(term)*16*std::numeric_limits<float>::epsilon();}
   const double guard=std::max(.0001,std::abs(q[3])*.02);unsigned mask=0;
   for(unsigned axis=0;axis<3;++axis){const double margin=guard+error[axis]+error[3];if(q[axis]<-q[3]-margin)mask|=1U<<(axis*2);if(q[axis]>q[3]+margin)mask|=2U<<(axis*2);}
   outside[eye]&=mask;
  }
  if(!outside[0]&&!outside[1])return {true,true};
 }
 return {outside[0]==0,outside[1]==0};
}
}
