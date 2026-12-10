#pragma once
#include "RMGXRCameraProjectionFactor.h"
#include "RMGXREnvironmentMesh.h"
#include <cstdint>
#include <limits>
namespace rmgxr::camera {
// Seed only from a unit-scale rigid perspective factor. A verified lens can
// cross ordinary RSP state resets inside ONE source frame, never a display-list
// replay or a previous source frame. Scaled objects keep their own transforms.
class ForcedProjection {
    // Full encoded camera depth covector. Rounding can leave tiny X/Y
    // components in Z; multiplying by a large local translation propagates
    // those components even when canonical Z+aW appears to change its B.
    struct EncodedPlane {
        double coefficient[3]{},constant=0;bool valid=false;
        void Seed(const float*m){
            valid=false;double a[3][4]{};const unsigned rows[3]={0,1,3};
            for(unsigned c=0;c<3;++c){for(unsigned r=0;r<3;++r)a[c][r]=m[c*4+rows[r]];a[c][3]=m[c*4+2];}
            for(unsigned c=0;c<3;++c){
                unsigned pivot=c;for(unsigned r=c+1;r<3;++r)if(std::abs(a[r][c])>std::abs(a[pivot][c]))pivot=r;
                if(std::abs(a[pivot][c])<1e-10)return;
                for(unsigned k=0;k<4;++k)std::swap(a[c][k],a[pivot][k]);
                const double divisor=a[c][c];for(unsigned k=0;k<4;++k)a[c][k]/=divisor;
                for(unsigned r=0;r<3;++r)if(r!=c){const double factor=a[r][c];for(unsigned k=0;k<4;++k)a[r][k]-=factor*a[c][k];}
            }
            constant=m[14];for(unsigned r=0;r<3;++r){coefficient[r]=a[r][3];constant-=coefficient[r]*m[12+rows[r]];}
            valid=std::isfinite(constant)&&constant<0;
        }
        bool Matches(const float*m)const{
            if(!valid)return false;const unsigned rows[3]={0,1,3};
            double quantum=1.;for(double v:coefficient)quantum+=std::abs(v);quantum/=65536.;
            for(unsigned c=0;c<4;++c){
                double residual=m[c*4+2],magnitude=std::abs(residual);
                for(unsigned r=0;r<3;++r){const double term=coefficient[r]*m[c*4+rows[r]];residual-=term;magnitude+=std::abs(term);}
                if(c==3){residual-=constant;magnitude+=std::abs(constant);}
                // One encoded step plus roundoff in a four-term float product.
                if(std::abs(residual)>quantum+8*std::numeric_limits<float>::epsilon()*magnitude)return false;
            }
            return true;
        }
    } depthPlane{},framePlane{};
    struct DmaProduct {Matrix matrix{},lens{};std::uint64_t scope=0;bool valid=false;};
    std::array<DmaProduct,32> dmaProducts{};
    Matrix inverse{},frameInverse{},batchMatrix{},batchInverse{};
    bool batchValid=false;std::uint64_t batchScope=0;
    bool environmentValid=false;std::uint64_t environmentScope=0;Matrix environmentMatrix{},environmentInverse{};
    bool valid=false,frameValid=false;
    std::uint64_t target=0,frameTarget=0;
    double depthA=0,depthB=0,frameA=0,frameB=0;
    double depthReferenceW=0,frameReferenceW=0;
    unsigned resetCount=0,seedCount=0,resetOrigin=0;
    static bool SameDepth(double a,double b,double x,double y){
        return std::abs(a-x)<=.0001*std::max(1.,std::abs(x))&&std::abs(b-y)<=.002*std::max(1.,std::abs(y));
    }
    // DMA matrices are encoded as signed 16.16. Dividing two tiny object
    // rows amplifies one quantization step into a false change in lens/depth.
    // Compare the original homogeneous depth law instead. The seed is unit
    // rigid, so its slope uncertainty is bounded independently of object scale.
    static bool EncodedDepth(const float*m,double a,double b,double referenceW){
        constexpr double quantum=1./65536.;
        const double step=quantum*(1+std::abs(a));
        const double seedSlope=2*std::sqrt(3.)*step;
        for(unsigned c=0;c<3;++c)
            if(std::abs(double(m[c*4+2])+a*m[c*4+3])>step+std::abs(m[c*4+3])*seedSlope)return false;
        // B was estimated with the SAME slope at the reference camera W.
        // Its correlated slope error scales with the difference in W, not
        // with object W alone. Retain the row, depth and provenance guards.
        return std::abs(double(m[14])+a*m[15]-b)<=step+std::abs(double(m[15])-referenceW)*seedSlope+.002*std::max(1.,std::abs(b));
    }
public:
    // Only ordinary matrix/task resets retain the same-frame candidate. Input
    // failures, changed effective viewport, inserted edits and teardown clear it.
    void Reset(unsigned origin=0){
        valid=false;target=0;++resetCount;resetOrigin=origin;
        if(origin!=1&&origin!=2&&origin!=3&&origin!=6)frameValid=false;
        if(origin!=1&&origin!=2&&origin!=3){batchValid=false;environmentValid=false;for(auto&p:dmaProducts)p.valid=false;}
    }
    void EndFrame(){Reset(8);}
    bool Ready()const{return valid;}
    bool ReadyFor(std::uint64_t scope)const{return valid&&target==scope;}
    unsigned Resets()const{return resetCount;}
    unsigned Seeds()const{return seedCount;}
    unsigned ResetOrigin()const{return resetOrigin;}
    // DMA microcodes store P*V*M in a modelview bank and set P to identity.
    // Accept only explicit bank provenance and exact pending-free recombination.
    // Reuse the same unit-rigid seed/depth/scope/frame rules as forced matrices;
    // never invert the complete object matrix to synthesize a camera.
    // A DMA bank can change after vertex transformation but before its
    // triangles are issued. Snapshot only the verified lens and exact combined
    // matrix at recombination, never vertices/callbacks/display lists.
    void ForgetDmaProduct(unsigned bank){if(bank<dmaProducts.size())dmaProducts[bank].valid=false;}
    // Called at the original DMA multiplication, where parent/local provenance
    // is known. No object inversion, guessed camera or new rendering callback.
    bool RememberDmaProduct(unsigned bank,const float*parent,const float*local,const float*product,std::uint64_t scope){
        if(bank>=dmaProducts.size())return false;
        auto&entry=dmaProducts[bank];entry.valid=false;
        for(unsigned i=0;i<16;++i)if(!std::isfinite(parent[i])||!std::isfinite(local[i])||!std::isfinite(product[i]))return false;
        if(local[3]!=0||local[7]!=0||local[11]!=0||local[15]!=1)return false;
        double n2=0;for(unsigned c=0;c<3;++c)n2+=double(parent[c*4+3])*parent[c*4+3];
        if(std::abs(std::sqrt(n2)-1)>EncodedCameraBasisTolerance||!InverseCameraProjection(parent,entry.lens))return false;
        for(unsigned c=0;c<4;++c)for(unsigned r=0;r<4;++r){
            double sum=0,magnitude=0;
            for(unsigned k=0;k<4;++k){const double term=double(parent[k*4+r])*local[c*4+k];sum+=term;magnitude+=std::abs(term);}
            if(std::abs(sum-product[c*4+r])>8*std::numeric_limits<float>::epsilon()*std::max(1.,magnitude))return false;
        }
        std::copy(product,product+16,entry.matrix.begin());entry.scope=scope;entry.valid=true;return true;
    }
    bool DmaBatchReadyFor(std::uint64_t scope,const float*combined)const{
        return batchValid&&batchScope==scope&&std::equal(batchMatrix.begin(),batchMatrix.end(),combined);
    }
    bool DmaProductReadyFor(std::uint64_t scope,const float*combined)const{
        for(const auto&p:dmaProducts)if(p.valid&&p.scope==scope&&std::equal(p.matrix.begin(),p.matrix.end(),combined))return true;
        return false;
    }
    bool CaptureDma(const float*projection,const float*combined,const float*bank,bool dma,std::uint64_t scope){
        batchValid=false;Matrix out{};
        const bool resolved=ResolveDma(projection,combined,bank,dma,false,scope,out);
        // Snapshot only current recombined matrix provenance. Keep world result
        // and its unit-rigid lens cache completely independent.
        environmentValid=false;bool sourceValid=dma;
        for(unsigned i=0;i<16;++i)sourceValid&=std::isfinite(projection[i])&&projection[i]==(i%5==0?1.f:0.f)&&std::isfinite(combined[i])&&combined[i]==bank[i];
        if(sourceValid&&std::abs(combined[15])<=std::abs(combined[14])*.001f){Matrix matrix{};std::copy(combined,combined+16,matrix.begin());
            if(::rmgxr::environment_mesh::CenteredDmaLens(matrix,environmentInverse)){environmentMatrix=matrix;environmentScope=scope;environmentValid=true;}}
        if(!resolved)return false;
        std::copy(combined,combined+16,batchMatrix.begin());batchInverse=out;batchScope=scope;batchValid=true;return true;
    }
    bool EnvironmentReadyFor(std::uint64_t scope,const float*combined)const{
        return environmentValid&&environmentScope==scope&&std::equal(environmentMatrix.begin(),environmentMatrix.end(),combined);
    }
    bool EnvironmentDmaDraw(const float*projection,const float*combined,bool dma,std::uint64_t scope,Matrix&out)const{
        if(!dma||!environmentValid||environmentScope!=scope)return false;
        for(unsigned i=0;i<16;++i)if(projection[i]!=(i%5==0?1.f:0.f)||combined[i]!=environmentMatrix[i])return false;
        out=environmentInverse;return true;
    }
    bool ResolveDmaDraw(const float*projection,const float*combined,const float*bank,bool dma,bool pending,
                        std::uint64_t scope,Matrix&out,bool billboard=false,float anchorZ=0,float anchorW=0){
        bool identity=true;for(unsigned i=0;i<16;++i)if(projection[i]!=(i%5==0?1.f:0.f))identity=false;
        if(dma&&identity&&batchValid&&batchScope==scope&&std::equal(batchMatrix.begin(),batchMatrix.end(),combined)){
            out=batchInverse;return true;
        }
        // A future bank is never a substitute camera for already transformed
        // vertices. A miss retains the ordinary rejection/provenance checks.
        return ResolveDma(projection,combined,bank,dma,pending,scope,out,billboard,anchorZ,anchorW);
    }
    bool ResolveDma(const float*projection,const float*combined,const float*bank,
                    bool dma,bool pending,std::uint64_t scope,Matrix&out,bool billboard=false,float anchorZ=0,float anchorW=0){
        if(!dma||pending){Reset();return false;}
        for(unsigned i=0;i<16;++i)if(!std::isfinite(projection[i])||projection[i]!=(i%5==0?1.f:0.f)||
            !std::isfinite(bank[i])||combined[i]!=bank[i]){Reset();return false;}
        // Each product retains its actual parent's verified lens even when
        // another bank has since supplied a different camera. Exact bank,
        // pending, scope and source-frame guards remain above/in Reset.
        for(const auto&p:dmaProducts)if(p.valid&&p.scope==scope&&std::equal(p.matrix.begin(),p.matrix.end(),combined)){
            out=p.lens;return true;
        }
        double wNorm=0;for(unsigned c=0;c<3;++c)wNorm+=double(combined[c*4+3])*combined[c*4+3];
        // An affine UI bank cannot supply a lens; ordinary DMA bank loading
        // may retain the verified same-frame candidate for the next object.
        if(wNorm<1e-12){
            Reset(3);
            // DMA billboards add a perspective-transformed vertex0 anchor to
            // affine local offsets. Recover the original clip coordinates with
            // the same-frame lens only when that anchor obeys its depth law.
            if(!billboard||!frameValid||frameTarget!=scope||!std::isfinite(anchorZ)||!std::isfinite(anchorW)||anchorW<=.00001f)return false;
            const double error=std::abs(double(anchorZ)+frameA*anchorW-frameB);
            if(error>.002*std::max(1.,std::abs(frameB))+.0002*std::abs(anchorW))return false;
            inverse=frameInverse;depthA=frameA;depthB=frameB;depthReferenceW=frameReferenceW;depthPlane=framePlane;target=scope;valid=true;out=inverse;return true;
        }
        Matrix zero{},identity{};identity[0]=identity[5]=identity[10]=identity[15]=1;
        return Resolve(zero.data(),combined,identity.data(),true,false,scope,out,true);
    }
    bool Resolve(const float*projection,const float*combined,const float*modelview,
                 bool forced,bool pending,std::uint64_t scope,Matrix&out,bool encoded=false){
        if(!forced||pending){Reset();return false;}
        for(unsigned i=0;i<16;++i){
            if(!std::isfinite(projection[i])||projection[i]!=0 ||
               !std::isfinite(modelview[i])||modelview[i]!=(i%5==0?1.f:0.f) ||
               !std::isfinite(combined[i])){Reset();return false;}
        }
        if(target!=scope){valid=false;target=scope;++resetCount;if(frameTarget!=scope)frameValid=false;}
        double n2=0,zw=0;
        for(unsigned c=0;c<3;++c){n2+=double(combined[c*4+3])*combined[c*4+3];zw+=double(combined[c*4+2])*combined[c*4+3];}
        if(n2<1e-12){Reset();return false;}
        const double a=-zw/n2,b=combined[14]+a*combined[15];
        double residual=0;
        for(unsigned c=0;c<3;++c){double v=combined[c*4+2]+a*combined[c*4+3];residual+=v*v;}
        if(a>=-.9||a<=-4||b>=-1e-8||residual>n2*.0001){Reset();return false;}
        if(valid&&!(encoded?(EncodedDepth(combined,depthA,depthB,depthReferenceW)||depthPlane.Matches(combined)):SameDepth(a,b,depthA,depthB)))valid=false;
        if(!valid){
            // Prefer a fresh rigid lens after state reset. Never normalize a
            // scaled/sheared object into a new camera just to make it visible.
            // Encoded DMA camera banks use the same bounded basis accuracy as
            // the full rigidity proof. Keep handedness/orthogonality/depth and
            // retain the stricter bound for ordinary forced-matrix provenance.
            const double unitTolerance=encoded?EncodedCameraBasisTolerance:.0005;
            if(std::abs(std::sqrt(n2)-1.)<=unitTolerance&&InverseCameraProjection(combined,inverse)){
                depthA=a;depthB=b;depthReferenceW=combined[15];depthPlane.Seed(combined);valid=true;++seedCount;
                frameInverse=inverse;frameA=a;frameB=b;frameReferenceW=depthReferenceW;framePlane=depthPlane;frameTarget=scope;frameValid=true;
            }else if(frameValid&&frameTarget==scope&&(encoded?(EncodedDepth(combined,frameA,frameB,frameReferenceW)||framePlane.Matches(combined)):SameDepth(a,b,frameA,frameB))){
                inverse=frameInverse;depthA=frameA;depthB=frameB;depthReferenceW=frameReferenceW;depthPlane=framePlane;valid=true;
            }else return false;
        }
        out=inverse;return true;
    }
};
inline ForcedProjection gForcedProjection{};
}
