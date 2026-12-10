#pragma once
#include <cstddef>
#include <vector>
namespace rmgxr::software_scratch {
// One retained scratch set per rendering thread. Nested/reentrant calls keep
// their own vectors. Lifetimes bound callback pointer validity exactly as in
// the original local vectors. Cap retained memory, not an individual draw.
template<class Draw,class Clip>
class Pool {
 std::vector<Draw> draw_;
 std::vector<Clip> clip_;
 bool leased_=false;
public:
 static constexpr std::size_t MaxDrawBytes=1024U*1024U;
 static constexpr std::size_t MaxClipBytes=64U*1024U;
 class Lease {
  Pool* shared_;
  std::vector<Draw> local_;
 public:
  Lease(Pool& pool,bool enabled):shared_(enabled&&!pool.leased_?&pool:nullptr){
   if(shared_)shared_->leased_=true;
  }
  Lease(const Lease&)=delete;Lease& operator=(const Lease&)=delete;
  ~Lease(){
   if(!shared_)return;
   shared_->draw_.clear();shared_->clip_.clear();
   if(shared_->draw_.capacity()>MaxDrawBytes/sizeof(Draw))std::vector<Draw>().swap(shared_->draw_);
   if(shared_->clip_.capacity()>MaxClipBytes/sizeof(Clip))std::vector<Clip>().swap(shared_->clip_);
   shared_->leased_=false;
  }
  std::vector<Draw>& DrawVertices(){return shared_?shared_->draw_:local_;}
  std::vector<Clip>& ClipVertices(std::vector<Clip>& fallback,std::size_t count){
   auto& clip=shared_?shared_->clip_:fallback;
   clip.clear();clip.resize(count); // preserve original value initialization per polygon
   return clip;
  }
  bool Shared()const{return shared_!=nullptr;}
 };
 std::size_t DrawCapacity()const{return draw_.capacity();}
 std::size_t ClipCapacity()const{return clip_.capacity();}
};
}
