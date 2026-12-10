#include <cassert>
#include <iostream>
#include <limits>
#include "RMGXRForcedProjection.h"
using namespace rmgxr::camera;
Matrix Identity(){Matrix m{};m[0]=m[5]=m[10]=m[15]=1;return m;}
void Close(const Matrix&a,const Matrix&b,float eps=.002f){for(unsigned i=0;i<16;++i)assert(std::abs(a[i]-b[i])<eps);}
int main(){
 Matrix zero{},id=Identity(),p{};p[0]=2.5f;p[5]=3.375f;p[10]=-1.004f;p[11]=-1;p[14]=-32;
 Matrix view=Identity();const float angle=.6f;view[0]=view[10]=std::cos(angle);view[2]=-std::sin(angle);view[8]=std::sin(angle);view[12]=17;view[13]=-8;view[14]=-600;
 auto seed=Multiply(p,view);ForcedProjection cache;Matrix out{},expected{};assert(InversePerspective(p.data(),expected));
 assert(cache.Resolve(zero.data(),seed.data(),id.data(),true,false,1,out));Close(out,expected);
 unsigned checks=1;
 // The recovered inverse must preserve every object's scale, shear, pose and
 // translation; inverting the combined matrix would instead return identity.
 for(float sx:{.35f,1.f,1.01f,2.f})for(float sy:{.5f,1.f,3.f})for(float sz:{.25f,1.f,1.05f}){
  auto object=Identity();object[0]=sx;object[5]=sy;object[10]=sz;object[4]=.2f;object[12]=30;object[13]=-15;object[14]=7;
  auto vm=Multiply(view,object),m=Multiply(p,vm);
  assert(cache.Resolve(zero.data(),m.data(),id.data(),true,false,1,out));Close(Multiply(out,m),vm);++checks;
 }
 // Wrong provenance, pending ordinary recombination, nonempty projection,
 // nonidentity modelview and scope/task changes cannot reuse a stale lens.
 assert(!cache.Resolve(zero.data(),seed.data(),id.data(),false,false,1,out));++checks;
 assert(!cache.Resolve(zero.data(),seed.data(),id.data(),true,true,1,out));++checks;
 assert(!cache.Resolve(id.data(),seed.data(),id.data(),true,false,1,out));++checks;
 auto translated=id;translated[12]=1;assert(!cache.Resolve(zero.data(),seed.data(),translated.data(),true,false,1,out));++checks;
 assert(cache.Resolve(zero.data(),seed.data(),id.data(),true,false,1,out));
 auto scaled=id;scaled[0]=scaled[5]=scaled[10]=2;auto scaledSeed=Multiply(seed,scaled);
 assert(!cache.Resolve(zero.data(),scaledSeed.data(),id.data(),true,false,2,out));++checks;
 assert(cache.Resolve(zero.data(),seed.data(),id.data(),true,false,1,out));cache.Reset();
 assert(!cache.Resolve(zero.data(),scaledSeed.data(),id.data(),true,false,1,out));++checks;
 // Changed depth invalidates the previous lens; a scaled draw cannot reseed it.
 assert(cache.Resolve(zero.data(),seed.data(),id.data(),true,false,1,out));
 auto other=p;other[14]=-64;auto m=Multiply(other,Multiply(view,scaled));
 assert(!cache.Resolve(zero.data(),m.data(),id.data(),true,false,1,out));++checks;
 for(auto invalid:{zero,id}){assert(!cache.Resolve(zero.data(),invalid.data(),id.data(),true,false,1,out));++checks;}
 auto invalid=seed;invalid[0]=std::numeric_limits<float>::quiet_NaN();assert(!cache.Resolve(zero.data(),invalid.data(),id.data(),true,false,1,out));++checks;
 // Nonorthogonal or reflected seeds must not invent a camera.
 invalid=seed;invalid[4]+=1;assert(!cache.Resolve(zero.data(),invalid.data(),id.data(),true,false,1,out));++checks;
 auto reflected=id;reflected[0]=-1;invalid=Multiply(seed,reflected);assert(!cache.Resolve(zero.data(),invalid.data(),id.data(),true,false,1,out));++checks;
 // A proven lens survives ordinary RSP resets within this source frame, with
 // original object scale/pose preserved. It cannot cross the publish boundary.
 for(unsigned origin:{1U,2U,3U,6U}){
  cache.Reset();assert(cache.Resolve(zero.data(),seed.data(),id.data(),true,false,1,out));
  auto object=id;object[0]=object[5]=object[10]=1.0265f;object[12]=25;
  const auto vm=Multiply(view,object),m=Multiply(p,vm);const auto seedCount=cache.Seeds();cache.Reset(origin);
  assert(cache.Resolve(zero.data(),m.data(),id.data(),true,false,1,out));Close(Multiply(out,m),vm);
  assert(cache.Seeds()==seedCount);cache.EndFrame();assert(!cache.Resolve(zero.data(),m.data(),id.data(),true,false,1,out));++checks;
 }
 for(unsigned origin:{0U,4U,5U,7U,8U}){
  assert(cache.Resolve(zero.data(),seed.data(),id.data(),true,false,1,out));cache.Reset(origin);
  assert(!cache.Resolve(zero.data(),scaledSeed.data(),id.data(),true,false,1,out));++checks;
 }
 const auto seeds=cache.Seeds(),resets=cache.Resets();cache.Reset(99);
 assert(!cache.Ready()&&cache.Seeds()==seeds&&cache.Resets()==resets+1&&cache.ResetOrigin()==99);++checks;
 std::cout<<checks<<" forced projection checks PASS: rigid lens seed, scaled/sheared object preservation, provenance/epoch/target/depth guards, invalid seeds\n";
}
