#include <cassert>
#include <iostream>
#include "RMGXRForcedProjection.h"
using namespace rmgxr::camera;
int main(){
 Matrix id{};id[0]=id[5]=id[10]=id[15]=1;
 const Matrix seed={1.81065369f,0.f,0.f,0.f,0.f,2.27301025f,-0.33732605f,-0.336883545f,0.f,-0.813308716f,-0.942764282f,-0.941513062f,3.62132263f,-426.531403f,145.380432f,165.173401f},object={-0.00337219238f,0.609802246f,0.0612640381f,0.0611724854f,-0.196304321f,0.132415771f,-0.230056763f,-0.229751587f,0.427688599f,0.0655975342f,-0.105117798f,-0.104980469f,-18.0652924f,62.3591309f,411.416168f,430.854675f};
 ForcedProjection cache;Matrix out{},expected{};
 assert(InverseCameraProjection(seed.data(),expected));
 assert(cache.ResolveDma(id.data(),seed.data(),seed.data(),true,false,1,out));
 for(unsigned i=0;i<16;++i)assert(std::abs(out[i]-expected[i])<.00001f);
 cache.Reset(1);assert(cache.ResolveDma(id.data(),object.data(),object.data(),true,false,1,out));
 for(unsigned i=0;i<16;++i)assert(std::abs(out[i]-expected[i])<.00001f);
 // Keep the object's full scaled transform: inverse(P)*PVM, not inverse(PVM).
 const auto preserved=Multiply(out,object);assert(std::abs(preserved[0]-1)>.1f&&std::abs(preserved[12])>1);
 cache.Reset(3);assert(!cache.ResolveDma(id.data(),id.data(),id.data(),true,false,1,out));
 assert(cache.ResolveDma(id.data(),object.data(),object.data(),true,false,1,out));
 for(unsigned origin:{0U,4U,5U,8U}){assert(cache.ResolveDma(id.data(),seed.data(),seed.data(),true,false,1,out));cache.Reset(origin);assert(!cache.ResolveDma(id.data(),object.data(),object.data(),true,false,1,out));}
 assert(cache.ResolveDma(id.data(),seed.data(),seed.data(),true,false,1,out));assert(!cache.ResolveDma(id.data(),object.data(),object.data(),true,false,2,out));
 auto wrong=id;wrong[0]=2;assert(!cache.ResolveDma(wrong.data(),seed.data(),seed.data(),true,false,1,out));
 wrong=seed;wrong[12]+=1;assert(!cache.ResolveDma(id.data(),wrong.data(),seed.data(),true,false,1,out));
 assert(!cache.ResolveDma(id.data(),seed.data(),seed.data(),false,false,1,out));assert(!cache.ResolveDma(id.data(),seed.data(),seed.data(),true,true,1,out));
 // Actual rotating tiny-logo matrices: ratio-based depth comparison rejected
 // the second capture. Both obey the same encoded homogeneous depth law.
 Matrix logoLens{};logoLens[0]=1.81f;logoLens[5]=2.41f;logoLens[10]=-1.00133514f;logoLens[11]=-1;logoLens[14]=-20.0127f;
 const Matrix logos[]={-0.019821167f,-3.05175781e-05f,-0.000518798828f,-0.000518798828f,0.f,0.0264434814f,-0.000198364258f,-0.000198364258f,-0.000946044922f,0.00048828125f,0.0109558105f,0.0109405518f,1.10778809f,41.2893066f,129.783661f,149.597412f,0.0143127441f,0.00112915039f,-0.00636291504f,-0.00634765625f,0.f,0.0244445801f,0.000747680664f,0.000747680664f,-0.0115356445f,0.00140380859f,-0.00788879395f,-0.00788879395f,0.322570801f,10.3092651f,114.124619f,133.959229f};
 for(const auto&m:logos){
  cache.EndFrame();assert(cache.ResolveDma(id.data(),logoLens.data(),logoLens.data(),true,false,1,out));
  assert(cache.ResolveDma(id.data(),m.data(),m.data(),true,false,1,out));
  auto bad=m;bad[14]+=1;assert(!cache.ResolveDma(id.data(),bad.data(),bad.data(),true,false,1,out));
 }
 // Quantized animated rotations/scales retain one verified seed. Materially
 // different depth or missing frame provenance still cannot borrow that seed.
 for(float scale:{.005f,.01f,.02f,.1f,1.f,4.f})for(unsigned angle=0;angle<360;angle+=5){
  const float rad=angle*.01745329252f;Matrix model=id;model[0]=std::cos(rad)*scale;model[2]=-std::sin(rad)*scale;
  model[5]=scale;model[8]=std::sin(rad)*scale;model[10]=std::cos(rad)*scale;model[14]=-150;
  auto m=Multiply(logoLens,model);for(auto&v:m)v=std::round(v*65536)/65536;
  cache.EndFrame();assert(cache.ResolveDma(id.data(),logoLens.data(),logoLens.data(),true,false,1,out));
  assert(cache.ResolveDma(id.data(),m.data(),m.data(),true,false,1,out));
 }
 // World billboards are affine local offsets around a verified projected
 // anchor. Their full clip coordinates use the same lens; zero-depth HUD
 // anchors and stale scopes cannot acquire a native world lens.
 Matrix affine=id;affine[0]=3;affine[5]=4;affine[10]=3;
 cache.EndFrame();assert(cache.ResolveDma(id.data(),logoLens.data(),logoLens.data(),true,false,1,out));
 assert(cache.ResolveDma(id.data(),affine.data(),affine.data(),true,false,1,out,true,754.5354f,773.511719f));
 auto expectedBillboard=out;
 for(float w:{90.f,200.f,3000.f}){
  const float z=-logoLens[10]*w+logoLens[14];cache.Reset(3);
  assert(cache.ResolveDma(id.data(),affine.data(),affine.data(),true,false,1,out,true,z,w));
  for(unsigned i=0;i<16;++i)assert(out[i]==expectedBillboard[i]);
 }
 assert(!cache.ResolveDma(id.data(),affine.data(),affine.data(),true,false,1,out,false,754.5354f,773.511719f));
 assert(!cache.ResolveDma(id.data(),affine.data(),affine.data(),true,false,1,out,true,0,160));
 assert(!cache.ResolveDma(id.data(),affine.data(),affine.data(),true,false,1,out,true,NAN,160));
 assert(!cache.ResolveDma(id.data(),affine.data(),affine.data(),true,false,2,out,true,754.5354f,773.511719f));
 cache.EndFrame();assert(!cache.ResolveDma(id.data(),affine.data(),affine.data(),true,false,1,out,true,754.5354f,773.511719f));
 // Captured adjacent object matrices. Drain the previous batch before
 // replacing its bank, retaining the same-frame camera for the next object.
 const Matrix previous={0.337463379f,0.000930786133f,0.0640869141f,0.0639953613f,0.00765991211f,0.461090088f,-0.0261993408f,-0.0261688232f,0.0827789307f,-0.0464630127f,-0.258804321f,-0.258453369f,-1.28131104f,-56.1047211f,58.6994019f,78.6078796f},next={0.347564697f,0.f,0.f,0.f,0.f,0.461196899f,-0.0262145996f,-0.026184082f,0.f,-0.0453338623f,-0.266616821f,-0.266265869f,-0.0102844238f,-56.1245117f,58.6420898f,78.5506592f};
 cache.EndFrame();assert(cache.ResolveDma(id.data(),logoLens.data(),logoLens.data(),true,false,1,out));
 assert(cache.ResolveDma(id.data(),previous.data(),previous.data(),true,false,1,out));
 cache.Reset(3);assert(cache.ResolveDma(id.data(),next.data(),next.data(),true,false,1,out));
 cache.Reset(1);assert(cache.ResolveDma(id.data(),next.data(),next.data(),true,false,1,out));
 // A queued batch with changed bank/pending matrix still fails; the runtime
 // correction must prevent this state, not weaken consistency validation.
 assert(!cache.ResolveDma(id.data(),previous.data(),next.data(),true,true,1,out));
 // Resolve a previously transformed batch even after selecting a future
 // bank. Snapshot identity is exact, same-frame/target, and never seeds from
 // the pending bank. Existing direct ResolveDma guard remains strict above.
 cache.EndFrame();assert(cache.ResolveDma(id.data(),logoLens.data(),logoLens.data(),true,false,1,out));
 assert(cache.CaptureDma(id.data(),previous.data(),previous.data(),true,1));const auto oldLens=out;
 cache.Reset(3);assert(cache.ResolveDma(id.data(),next.data(),next.data(),true,false,1,out));
 assert(cache.ResolveDmaDraw(id.data(),previous.data(),next.data(),true,true,1,out));
 for(unsigned i=0;i<16;++i)assert(std::abs(out[i]-oldLens[i])<.00001f);
 auto foreignBatch=previous;foreignBatch[12]+=.25f;
 assert(!cache.ResolveDmaDraw(id.data(),foreignBatch.data(),previous.data(),true,true,1,out));
 assert(cache.CaptureDma(id.data(),logoLens.data(),logoLens.data(),true,1));
 assert(!cache.ResolveDmaDraw(id.data(),logoLens.data(),next.data(),true,true,2,out));
 assert(cache.CaptureDma(id.data(),logoLens.data(),logoLens.data(),true,1));cache.EndFrame();
 assert(!cache.ResolveDmaDraw(id.data(),logoLens.data(),next.data(),true,true,1,out));
 // A newly loaded camera can even change FOV within the same target/frame;
 // old transformed vertices must retain the old lens, not the future seed.
 cache.EndFrame();assert(cache.CaptureDma(id.data(),logoLens.data(),logoLens.data(),true,1));
 Matrix oldInverse{};assert(InversePerspective(logoLens.data(),oldInverse));
 auto futureLens=logoLens;futureLens[0]*=.7f;futureLens[5]*=.8f;cache.Reset(3);
 assert(cache.ResolveDma(id.data(),futureLens.data(),futureLens.data(),true,false,1,out));
 assert(std::abs(out[0]-oldInverse[0])>.1f);
 assert(cache.ResolveDmaDraw(id.data(),logoLens.data(),futureLens.data(),true,true,1,out));
 for(unsigned i=0;i<16;++i)assert(out[i]==oldInverse[i]);
 // Captured unit-scale encoded camera with accumulated W-basis norm drift:
 // norm0.99927975 exceeded the former0.0005 seed threshold.
 const Matrix drifted={.587158203f,.350524902f,-.75340271f,-.75239563f,-.160522461f,1.25639343f,.213394165f,.213104248f,-.76499939f,.00579833984f,-.622970581f,-.622131348f,478.623566f,-182.304062f,880.377502f,899.191162f};
 const Matrix localObject={-.350878447f,-.067955561f,.0309551209f,.0309153646f,-.0398794264f,.091556713f,-.355024278f,-.354548037f,-.0438983664f,.460902333f,.0752105936f,.0751082897f,20.3255615f,-29.3538208f,77.0690308f,96.9620056f};
 cache.EndFrame();assert(InverseCameraProjection(drifted.data(),expected));assert(cache.ResolveDma(id.data(),drifted.data(),drifted.data(),true,false,1,out));
 for(unsigned i=0;i<16;++i)assert(std::abs(out[i]-expected[i])<.00001f);
 cache.Reset(3);assert(cache.ResolveDma(id.data(),localObject.data(),localObject.data(),true,false,1,out));
 for(unsigned i=0;i<16;++i)assert(std::abs(out[i]-expected[i])<.00001f);
 cache.EndFrame();assert(!cache.ResolveDma(id.data(),localObject.data(),localObject.data(),true,false,1,out));
 // The modest encoded norm bound is not a licence to seed scaled/sheared objects.
 Matrix zero{};assert(!cache.Resolve(zero.data(),drifted.data(),id.data(),true,false,1,out));
 for(float scale:{.99f,1.01f,.5f,2.f}){auto bad=drifted;for(unsigned c=0;c<3;++c)for(unsigned r=0;r<4;++r)bad[c*4+r]*=scale;cache.EndFrame();assert(!cache.ResolveDma(id.data(),bad.data(),bad.data(),true,false,1,out));}
 auto shear=drifted;shear[0]+=.1f;cache.EndFrame();assert(!cache.ResolveDma(id.data(),shear.data(),shear.data(),true,false,1,out));
 // A later cutscene exposed the overly tight norm-only gate again while
 // the stronger proper-handed perspective basis remained valid.
 const Matrix cinematic={-.212890625f,-.505661011f,-.930709839f,-.929458618f,0,1.65470886f,-.299484253f,-.299072266f,-.953414917f,.112915039f,.207824707f,.207550049f,0,.0000152587891f,-20.0133362f,0};
 cache.EndFrame();assert(InverseCameraProjection(cinematic.data(),expected));assert(cache.ResolveDma(id.data(),cinematic.data(),cinematic.data(),true,false,1,out));for(unsigned i=0;i<16;++i)assert(std::abs(out[i]-expected[i])<.00001f);
 // Camera rotation and small encoded basis drift must not switch visibility.
 for(float gain:{.998f,1.f,1.001f,1.003f}){auto camera=cinematic;for(unsigned c=0;c<3;++c)for(unsigned r=0;r<4;++r)camera[c*4+r]*=gain;cache.EndFrame();assert(cache.ResolveDma(id.data(),camera.data(),camera.data(),true,false,1,out));}
 auto invalidCamera=cinematic;invalidCamera[0]+=.1f;cache.EndFrame();assert(!cache.ResolveDma(id.data(),invalidCamera.data(),invalidCamera.data(),true,false,1,out));
 // A far-translated encoded reference camera estimates B using its own W.
 // Reuse that correlated reference when checking small spacecraft transforms.
 const Matrix distant={.076461792f,.0185699463f,-.998092651f,-.996765137f,0,1.7348175f,.0107574463f,.0107421875f,-.975234985f,.00144958496f,-.0782470703f,-.0781555176f,8279.09473f,89.5510406f,3506.47144f,3521.78613f};
 const Matrix craft={-.130579978f,.30979979f,.0655242279f,.0654353052f,.145349219f,.256653726f,-.100211978f,-.100077078f,.11603944f,.0272110775f,.199495569f,.199231893f,-1.37457275f,26.653965f,556.285889f,575.416016f};
 cache.EndFrame();assert(cache.ResolveDma(id.data(),distant.data(),distant.data(),true,false,1,out));const auto distantLens=out;
 for(auto translation: {Matrix{0,0,0,0,0,0,0,0,0,0,0,0,-1.37457275f,26.653965f,556.285889f,575.416016f},Matrix{0,0,0,0,0,0,0,0,0,0,0,0,-47.6976318f,154.477081f,591.34082f,610.423584f},Matrix{0,0,0,0,0,0,0,0,0,0,0,0,57.6040802f,-95.3527069f,538.504883f,557.659668f}}){
  auto object=craft;std::copy(translation.begin()+12,translation.end(),object.begin()+12);const auto source=object;
  cache.Reset(3);assert(cache.ResolveDma(id.data(),object.data(),object.data(),true,false,1,out));assert(object==source);assert(out==distantLens);
 }
 // A real depth-plane change still fails, and neither wrong target nor a new
 // source frame can borrow the old reference. Re-seed for independent checks.
 auto changed=craft;changed[14]+=2;cache.Reset(3);assert(!cache.ResolveDma(id.data(),changed.data(),changed.data(),true,false,1,out));
 cache.EndFrame();assert(cache.ResolveDma(id.data(),distant.data(),distant.data(),true,false,1,out));cache.Reset(3);assert(!cache.ResolveDma(id.data(),craft.data(),craft.data(),true,false,2,out));
 cache.EndFrame();assert(!cache.ResolveDma(id.data(),craft.data(),craft.data(),true,false,1,out));
 std::cout<<"Encoded reference depth PASS: far camera plus body/appendages retain source transforms and same lens; changed depth, target and seedless frame reject\n";
 // Independently captured yellow-vehicle dropout: canonical depth B differs
 // because the encoded seed carries a tiny X/Y depth component. Exact affine
 // products must retain that camera plane, not be dropped or used as new seeds.
 const Matrix yellowCamera={-.321105957f,-.072845459f,-.944366455f,-.943099976f,0,1.73309326f,-.0445251465f,-.0444641113f,-.92364502f,.0253295898f,.328292847f,.327865601f,7819.60498f,-343.66922f,748.674194f,767.66333f};
 const Matrix yellowBody={-.114168972f,.0281616263f,.213584125f,.213300049f,.000254822895f,.422062367f,-.0183783825f,-.0183534473f,.209292322f,.0148450369f,.116547845f,.116389409f,-11.9828491f,54.4712219f,443.732178f,463.227539f};
 cache.EndFrame();assert(cache.ResolveDma(id.data(),yellowCamera.data(),yellowCamera.data(),true,false,1,out));const auto yellowLens=out;
 cache.Reset(3);assert(cache.ResolveDma(id.data(),yellowBody.data(),yellowBody.data(),true,false,1,out));assert(out==yellowLens);
 // Large translations amplify encoded X/Y leakage. The full plane remains
 // invariant under affine rotation/scale/translation, retaining source data.
 for(float x:{-20000.f,-8000.f,0.f,8000.f,20000.f})for(float z:{-5000.f,0.f,5000.f}){
  auto model=id;model[0]=.25f;model[5]=.2f;model[10]=.3f;model[12]=x;model[13]=80;model[14]=z;
  auto product=Multiply(yellowCamera,model);const auto source=product;
  cache.Reset(3);assert(cache.ResolveDma(id.data(),product.data(),product.data(),true,false,1,out));assert(out==yellowLens);assert(product==source);
 }
 auto differentPlane=yellowBody;differentPlane[14]+=2;
 cache.Reset(3);assert(!cache.ResolveDma(id.data(),differentPlane.data(),differentPlane.data(),true,false,1,out));
 cache.EndFrame();assert(!cache.ResolveDma(id.data(),yellowBody.data(),yellowBody.data(),true,false,1,out));
 cache.EndFrame();assert(cache.ResolveDma(id.data(),yellowCamera.data(),yellowCamera.data(),true,false,1,out));cache.Reset(3);assert(!cache.ResolveDma(id.data(),yellowBody.data(),yellowBody.data(),true,false,2,out));
 std::cout<<"Encoded affine depth plane PASS: captured yellow craft,15 large translated/scaled products preserve original lens; genuine plane/scope/frame failures reject\n";
 // Products must retain their actual parent's lens when another bank supplies
 // a different rigid camera. Test scales/rotations/translations, not vehicle IDs.
 const Matrix parentCamera={.964950562f,-.0852050781f,-.155975342f,-.155776978f,0,1.65391541f,-.300949097f,-.300537109f,-.159866333f,-.514282227f,-.941513062f,-.940246582f,-1913.48767f,4810.85303f,9580.64062f,9587.8623f};
 auto unrelatedCamera=cinematic;unrelatedCamera[0]*=1.3f;unrelatedCamera[4]*=1.3f;unrelatedCamera[8]*=1.3f;
 Matrix parentLens{};assert(InverseCameraProjection(parentCamera.data(),parentLens));
 for(float scale:{.005f,.2f,1.f,4.f})for(float angle:{0.f,.7f,1.5f}){
  auto local=id;local[0]=std::cos(angle)*scale;local[2]=-std::sin(angle)*scale;local[5]=scale;local[8]=std::sin(angle)*scale;local[10]=std::cos(angle)*scale;
  local[12]=8000;local[13]=-600;local[14]=9000;auto product=Multiply(parentCamera,local);const auto source=product;
  cache.EndFrame();assert(cache.RememberDmaProduct(3,parentCamera.data(),local.data(),product.data(),1));
  assert(cache.ResolveDma(id.data(),unrelatedCamera.data(),unrelatedCamera.data(),true,false,1,out));cache.Reset(3);
  assert(cache.ResolveDma(id.data(),product.data(),product.data(),true,false,1,out));assert(out==parentLens);assert(product==source);
  assert(cache.DmaProductReadyFor(1,product.data()));assert(!cache.DmaProductReadyFor(2,product.data()));
  assert(cache.CaptureDma(id.data(),product.data(),product.data(),true,1));
  assert(cache.ResolveDmaDraw(id.data(),product.data(),unrelatedCamera.data(),true,true,1,out));assert(out==parentLens);
  auto edit=product;edit[12]+=1;assert(!cache.DmaProductReadyFor(1,edit.data()));
  cache.ForgetDmaProduct(3);assert(!cache.DmaProductReadyFor(1,product.data()));
  assert(!cache.RememberDmaProduct(3,parentCamera.data(),local.data(),edit.data(),1));
  auto projective=local;projective[3]=.01f;assert(!cache.RememberDmaProduct(3,parentCamera.data(),projective.data(),product.data(),1));
  auto invalidParent=parentCamera;invalidParent[0]+=.5f;assert(!cache.RememberDmaProduct(3,invalidParent.data(),local.data(),product.data(),1));
  assert(!cache.RememberDmaProduct(32,parentCamera.data(),local.data(),product.data(),1));
  assert(cache.RememberDmaProduct(3,parentCamera.data(),local.data(),product.data(),1));cache.EndFrame();assert(!cache.DmaProductReadyFor(1,product.data()));
  assert(cache.RememberDmaProduct(3,parentCamera.data(),local.data(),product.data(),1));assert(!cache.ResolveDma(id.data(),product.data(),product.data(),true,true,1,out));assert(!cache.DmaProductReadyFor(1,product.data()));
 }
 std::cout<<"DMA product provenance PASS:12 original affine products inherit actual parent across unrelated camera banks; original transforms, batch snapshot, scope/frame/pending/overwrite/edit and nonaffine-parent guards retained\n";
 std::cout<<"Cinematic encoded basis PASS: captured0.99820567 camera and bounded motion variations no longer drop; full rigid/shear proof retained\n";
 std::cout<<"Encoded camera drift PASS: captured0.99927975 unit seed, same-frame scaled object inherits lens; ordinary forced, >0.5% norm, shear and seedless objects reject\n";
 std::cout<<"DMA projection PASS: captured rigid camera/scaled object, exact bank recombination, retained object pose/scale, affine-bank transition, scope/frame/viewport/insert/provenance/pending guards\n";
}
