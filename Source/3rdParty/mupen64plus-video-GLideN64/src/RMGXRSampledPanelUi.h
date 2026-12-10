#pragma once
#include "RMGXR2DSemantics.h"
#include <mutex>
#include <array>
#include <atomic>
namespace rmgxr::sampled_panel {
struct Image{unsigned start=0,end=0,width=0,height=0,size=0;bool depth=false;};
// Explicit consumer provenance: a same-width short UI image is still an
// auxiliary producer. Scope to game, image extent and actual GL storage token.
class ProducerHistory {
 struct Entry {Image image{};unsigned texture=0;};
 std::mutex mutex;std::array<Entry,8> entries{};std::uint64_t game=0;unsigned next=0;
 std::atomic<std::uint64_t> possible{0};
 static std::uint64_t Bit(unsigned address){return std::uint64_t(1)<<(((address>>6)^(address>>15))&63);}
 void Scope(std::uint64_t key){if(game!=key){entries={};next=0;game=key;possible.store(0,std::memory_order_relaxed);}}
public:
 void Reset(){std::lock_guard<std::mutex> lock(mutex);entries={};next=0;game=0;possible.store(0,std::memory_order_relaxed);}
 bool MightContain(unsigned address)const{return (possible.load(std::memory_order_acquire)&Bit(address))!=0;}
 void Remember(std::uint64_t key,const Image&image,unsigned texture){
  if(!key||!texture||image.depth||!image.start||image.end<=image.start)return;
  std::lock_guard<std::mutex> lock(mutex);Scope(key);
  possible.fetch_or(Bit(image.start),std::memory_order_release);
  for(auto&e:entries)if(e.image.start==image.start){e={image,texture};return;}
  entries[next]={image,texture};next=(next+1)%entries.size();
 }
 bool Contains(std::uint64_t key,const Image&image,unsigned texture){
  if(!key||!texture)return false;std::lock_guard<std::mutex> lock(mutex);Scope(key);
  for(const auto&e:entries)if(e.texture==texture&&e.image.start==image.start&&e.image.end==image.end&&
     e.image.width==image.width&&e.image.height==image.height&&e.image.size==image.size&&!image.depth)return true;
  return false;
 }
};
inline ProducerHistory producers;
// A separate full-width short image copied into the strip reserved below a
// live world viewport is an explicit HUD canvas, including readonly Z tests.
inline bool ReservedStrip(const two_d::UiTarget&t,const Image&dst,const Image&src,unsigned imageAddress,
 bool world,bool rgba,bool pixelDepth,unsigned alphaCompare,const float*scale,const float*trans,
 float x0,float y0,float x1,float y1,const float*uv){
 if(!world||!rgba||!pixelDepth||alphaCompare!=1||t.cycle>=2||t.depthUpdate||!scale||!trans||!uv||
    t.width<64||t.height<64||t.width>2048||t.height>2048||t.colorWidth!=t.width||t.depthTarget||dst.depth||src.depth||dst.width!=t.width||
    dst.end<=dst.start||src.end<=src.start||!(src.end<dst.start||dst.end<src.start)||
    src.width!=t.width||src.height<8||src.height>t.height/2||(src.size!=2&&src.size!=3)||imageAddress!=src.start)return false;
 for(unsigned i=0;i<2;++i)if(!std::isfinite(scale[i])||!std::isfinite(trans[i])||scale[i]<=0||std::abs(trans[i]-scale[i])>.01f)return false;
 const float bottom=2*scale[1];
 if(std::abs(2*scale[0]-t.width)>.01f||bottom<t.height*.5f||std::abs(bottom+src.height-t.height)>.01f)return false;
 for(float v:{x0,y0,x1,y1})if(!std::isfinite(v))return false;
 for(unsigned i=0;i<8;++i)if(!std::isfinite(uv[i]))return false;
 if(x0<0||x1>x0+t.width||x1>t.width||x1-x0<t.width*.9f||y0<bottom||y1<=y0||y1>t.height+2||y1-y0>src.height/4.f)return false;
 const auto close=[](float a,float b){return std::abs(a-b)<=.01f;};
 if(!close(uv[0],x0)||!close(uv[2],x1)||!close(uv[4],uv[0])||!close(uv[6],uv[2])||
    !close(uv[1],y0-bottom)||!close(uv[5],y1-bottom)||!close(uv[3],uv[1])||!close(uv[7],uv[5]))return false;
 const auto bytes=std::uint64_t(1)<<(src.size-1);
 return bytes*src.width*src.height<=std::uint64_t(src.end)-src.start+1;
}
// An original RDP COPY samples a separate small RGBA producer into a bounded
// screen panel. Its inherited RSP camera describes the producer, not this copy.
inline bool Eligible(const two_d::UiTarget&t,const Image&dst,const Image&src,unsigned imageAddress,
                     bool rgba,bool pixelDepth,float x0,float y0,float x1,float y1){
 if(t.cycle!=2||!rgba||!pixelDepth||two_d::SourceRasterGate(t)!=two_d::UiGate::Eligible||dst.depth||src.depth||
    dst.width!=t.width||dst.end<=dst.start||src.end<=src.start||src.start==dst.start||
    !(src.end<dst.start||dst.end<src.start)||(src.size!=2&&src.size!=3)||
    src.width<8||src.height<8||src.width>t.width/2||src.height>two_d::LogicalHeight(t.height)/2||
    !two_d::Rect(x0,y0,x1,y1,t.width,t.height))return false;
 const auto bytes=std::uint64_t(1)<<(src.size-1),row=bytes*src.width,total=row*src.height;
 if(total>std::uint64_t(src.end)-src.start+1||imageAddress<src.start||imageAddress>src.end||
    (std::uint64_t(imageAddress)-src.start)%row||std::abs((x1-x0)-float(src.width))>1)return false;
 const float lines=y1-y0;if(lines<=0||lines>src.height)return false;
 return std::uint64_t(imageAddress)+row*std::uint64_t(std::ceil(lines))<=std::uint64_t(src.end)+1;
}
// Filtered 1/2-cycle portraits can be uniformly resized, with a small source
// gutter. Validate actual source UVs and row ownership instead of guessing from
// destination width. Original framebuffer feedback/depth targets still decline.
inline bool ScaledEligible(const two_d::UiTarget&t,const Image&dst,const Image&src,unsigned imageAddress,
                           bool rgba,bool pixelDepth,float x0,float y0,float x1,float y1,const float*uv){
 if(t.cycle>=2||!rgba||!pixelDepth||!uv||two_d::SourceRasterGate(t)!=two_d::UiGate::Eligible||dst.depth||src.depth||
    dst.width!=t.width||dst.end<=dst.start||src.end<=src.start||src.start==dst.start||
    !(src.end<dst.start||dst.end<src.start)||(src.size!=2&&src.size!=3)||
    src.width<8||src.height<8||src.width>t.width/2||src.height>two_d::LogicalHeight(t.height)/2||
    !two_d::Rect(x0,y0,x1,y1,t.width,t.height))return false;
 for(unsigned i=0;i<8;++i)if(!std::isfinite(uv[i]))return false;
 const float u0=uv[0],u1=uv[2],v0=uv[1],v1=uv[5];
 if(u0<0||u0>2||u1<=u0||u1>src.width||src.width-u1>2||v0<0||v0>2||v1<=v0||
    std::abs(uv[4]-u0)>.001f||std::abs(uv[6]-u1)>.001f||std::abs(uv[3]-v0)>.001f||std::abs(uv[7]-v1)>.001f)return false;
 const float sx=(u1-u0)/(x1-x0),sy=(v1-v0)/(y1-y0);
 if(sx<.25f||sx>4||sy<.25f||sy>4||std::abs(sx-sy)>std::max(sx,sy)*.0001f)return false;
 const auto bytes=std::uint64_t(1)<<(src.size-1),row=bytes*src.width;
 if(row*src.height>std::uint64_t(src.end)-src.start+1||imageAddress<src.start||imageAddress>src.end||
    (std::uint64_t(imageAddress)-src.start)%row)return false;
 const auto firstRow=(std::uint64_t(imageAddress)-src.start)/row;
 return double(firstRow)+double(v1)<=src.height;
}

}
