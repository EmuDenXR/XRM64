#include "RMGXRScreenAttachments.h"
#include <cassert>
#include <iostream>
#include <vector>
using namespace rmgxr::screen_attachment;
std::vector<unsigned char> box(unsigned n,bool cross){std::vector<unsigned char>p(n*n*4);unsigned lo=n/8,hi=n-1-lo;for(unsigned y=0;y<n;++y)for(unsigned x=0;x<n;++x){bool a=x>=lo&&x<=hi&&y>=lo&&y<=hi&&(x==lo||x==hi||y==lo||y==hi||(cross&&(x==n/2||y==n/2)));unsigned i=(y*n+x)*4;p[i]=p[i+1]=p[i+2]=255;p[i+3]=a?255:0;}return p;}
int main(){
 for(unsigned n:{16U,24U,32U,64U,128U})for(bool cross:{false,true}){auto p=box(n,cross);assert(!CursorShape(p.data(),n,n));assert(TargetOutlineShape(p.data(),n,n));}
 auto p=box(32,true);for(unsigned i=0;i<32*32;++i)p[i*4]=0;assert(!TargetOutlineShape(p.data(),32,32));p=box(32,true);for(unsigned i=0;i<32*32;++i)p[i*4+3]=20;assert(!TargetOutlineShape(p.data(),32,32));
 p=box(32,false);for(unsigned i=0;i<32*32;++i)p[i*4+3]=255;assert(!TargetOutlineShape(p.data(),32,32));
 for(unsigned kind=0;kind<4;++kind){std::vector<unsigned char>v(32*32*4);for(unsigned y=0;y<32;++y)for(unsigned x=0;x<32;++x){bool a=false;float r=std::hypot(float(x)-15.5f,float(y)-15.5f);if(kind==0)a=r>10&&r<12;if(kind==1)a=x==16||y==16;if(kind==2)a=(x==4||x==27||y==16)&&x>=4&&x<=27&&y>=4&&y<=27;if(kind==3)a=x/4%2;unsigned i=(y*32+x)*4;v[i]=v[i+1]=v[i+2]=255;v[i+3]=a?255:0;}assert(!TargetOutlineShape(v.data(),32,32));}
 assert(!TargetOutlineShape(nullptr,32,32));std::cout<<"Closed target outline PASS: closed frames with/without interior cross at5 scales reproduce old open-corner rejection; new topology accepted; circle, central cross, H glyph, stripes, filled/tinted/faint icons rejected\n";
 for(unsigned n:{16U,24U,32U,64U,128U})for(unsigned kind:{0U,1U}){std::vector<unsigned char>q(n*n*4);for(unsigned y=0;y<n;++y)for(unsigned x=0;x<n;++x){float dx=(x+.5f)/n-.5f,dy=(y+.5f)/n-.5f;bool a=kind?std::abs(std::hypot(dx,dy)-.38f)<.8f/n:std::abs(std::abs(dx)+std::abs(dy)-.4f)<.8f/n;unsigned i=(y*n+x)*4;q[i]=q[i+1]=q[i+2]=255;q[i+3]=a?255:0;}auto shape=AimContourShape(q.data(),n,n);assert(shape==(kind?Glow::AimReticle:Glow::AimDiamond));}
 auto full=box(32,true);assert(AimContourShape(full.data(),32,32)==Glow::None);
 std::cout<<"Aim contour PASS: hollow diamond and ring at5 source scales, separate from existing optical/cursor class; filled/crossed square is not a new aim silhouette\n";

}
