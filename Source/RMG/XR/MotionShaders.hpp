#pragma once
namespace rmgxr::async_xr {
// Fit one transform per eye. A camera turn also changes perspective.
// Skip the warp when a single fit is ambiguous.
inline constexpr char MotionSearch[] = R"(#version 430 core
layout(local_size_x=16,local_size_y=16)in;
layout(binding=0)uniform sampler2D a[2];
layout(binding=2)uniform sampler2D b[2];
layout(rgba32f,binding=0)writeonly uniform image2D field;
layout(location=0)uniform mat3 headRotation[2];
layout(location=2)uniform vec4 lens[2];
// A moving camera needs enough samples across near and distant surfaces
// to avoid locking onto a different depth in each eye. Narrow regions
// keep the cheaper 56-point target. Reserve room for a final full grid.
const uint goal=96u;
shared vec4 samples[goal+128u];
shared vec4 projected[goal+128u];
shared vec4 scores[256];
shared uint changed,alphaChange,conflicts;
shared int x0,y0,x1,y1;
shared vec4 best;
shared bool turning;
shared float support[256],votes;
float diff(vec3 d){return dot(abs(d),vec3(.25,.5,.25));}
void main(){
    // Workgroup-uniform index. Each eye has its own shared search state.
    int eye=int(gl_WorkGroupID.z);
    uint id=gl_LocalInvocationIndex;
    ivec2 size=textureSize(a[eye],0);
    if(id==0u){
        turning=false;
        changed=0u;alphaChange=0u;conflicts=0u;x0=size.x;y0=size.y;x1=0;y1=0;best=vec4(0,0,0,1);votes=0.;
    }
    barrier();
    // Align each sparse sample for head rotation before fitting motion.
    // The remaining shift belongs to the scene. Subtracting a constant
    // yaw offset after the search is inaccurate near the edges of a wide FOV.
    vec2 invSize=1./vec2(size);
    // Interleaved grids give small worlds enough correspondences.
    for(int grid=0;grid<=8;++grid){
        ivec2 cell=ivec2(gl_LocalInvocationID.xy)*ivec2(2,4);
        cell+=ivec2((int(id/16u)+grid/4)&1,(int(id)+grid)&3);
        ivec2 p=ivec2((vec2(cell)+.5)*vec2(size)/32.);
        // A single moving character can straddle only a handful of
        // grid points. Spend one last grid on its padded bounds so it
        // does not flick between a valid fit and a held image as it moves.
        if(grid==8){
            vec2 low=max(vec2(0),vec2(x0,y0)-vec2(size)/32.);
            vec2 high=min(vec2(size),vec2(x1,y1)+vec2(size)/32.);
            if(changed<6u || any(greaterThan(high-low,vec2(size)*.5)))break;
            vec2 local=(vec2(gl_LocalInvocationID.xy)+.5)/vec2(16,8);
            p=ivec2(mix(low,high,local));
        }
        // Every lane must cross the same barrier before bounds can be
        // updated. A barrier inside the final-grid branch can desynchronize
        // later score reductions on llvmpipe.
        barrier();
        vec3 ray=headRotation[eye]*vec3((vec2(p)+.5)*invSize,1.);
        vec2 uv=ray.xy/max(.001,ray.z);
        if(id<128u && ray.z>.001 &&
           all(greaterThanEqual(uv,vec2(0))) && all(lessThan(uv,vec2(1)))){
            vec4 old=texelFetch(a[eye],p,0),cur=textureLod(b[eye],uv,0.);
            float error=diff(cur.rgb-old.rgb);
            if(abs(cur.a-old.a)>.05)atomicAdd(alphaChange,1u);
            if(error>.028){
                atomicMin(x0,p.x);atomicMin(y0,p.y);atomicMax(x1,p.x);atomicMax(y1,p.y);
                uint idx=atomicAdd(changed,1u);
                samples[idx]=vec4(old.rgb,error);
                projected[idx]=vec4(uv,vec2(p)+.5-vec2(size)*.5);
            }
        }
        barrier();
        // Snapshot both counters before any lane can start the next grid.
        bool full=all(greaterThan(vec2(x1-x0,y1-y0)*invSize,vec2(.75,.65))) &&
                  all(greaterThan(lens[eye].zw,vec2(0)));
        bool done=changed>=(full?goal:56u) || alphaChange!=0u;
        barrier();
        if(done)break;
    }
    if(changed<16u || alphaChange!=0u){
        if(id==0u){
            imageStore(field,ivec2(0,eye),vec4(0));
            imageStore(field,ivec2(1,eye),vec4(0));
        }
        return;
    }
    float unit=max(1.,round(float(max(size.x,size.y))/256.));
    float scale=.5*float(max(size.x,size.y));
    // The reference error is identical in every refinement pass.
    float baseline=0.;
    for(uint j=0u;j<changed;++j)baseline+=min(.2,samples[j].w);
    // Test camera rotation only when changes cover most of the eye.
    // In tangent space a small yaw/pitch also changes ray depth. In UV
    // this gives a projective denominator, strongest at the outer edges.
    vec4 fov=lens[eye];
    bool wide=all(greaterThan(vec2(x1-x0,y1-y0)*invSize,vec2(.75,.65))) &&
              all(greaterThan(fov.zw,vec2(0)));
    for(int pass=wide?-1:0;pass<5;++pass){
        bool turn=pass<0 || (pass>=2 && turning);
        vec3 candidate;
        if(pass<=0){
            candidate=vec3(vec2(ivec2(gl_LocalInvocationID.xy)-8)*max(unit,2.),0.);
            // Resolve slow yaw between coarse samples before competing
            // with the affine fit. Reuse the outer row of the turn grid.
            if(pass<0 && id<16u)
                candidate=vec3((float(id)-7.5)*max(unit,2.),0.,0.);
        }else{
            vec3 delta=vec3(int(id%6u)-3,int(id/6u%6u)-3,int(id/36u)-3);
            if(pass==1)candidate=vec3(delta.xy*.5,delta.z*1.5)*unit;
            else if(pass==2)candidate=best.xyz+delta*vec3(.25,.25,.5)*unit;
            else if(pass==3)candidate=best.xyz+delta*vec3(.125,.125,.25)*unit;
            else candidate=best.xyz+delta*vec3(.25,.25,.5);
        }
        float sum=0.,agree=0.;
        bool valid=all(lessThanEqual(abs(candidate.xy),vec2(size/20))) &&
                   abs(candidate.z)<=.05*scale;
        if(valid){
            vec2 delta=candidate.xy*invSize;
            vec2 tilt=delta*fov.zw*fov.zw;
            for(uint j=0u;j<changed;++j){
                vec2 dest;
                if(turn){
                    vec2 d=projected[j].xy-fov.xy;
                    dest=fov.xy+(d*(1.+candidate.z/scale)+delta)/max(.1,1.-dot(d,tilt));
                }else dest=projected[j].xy+(candidate.xy+projected[j].zw*(candidate.z/scale))*invSize;
                float err=samples[j].w;
                if(all(greaterThanEqual(dest,vec2(0)))&&all(lessThan(dest,vec2(1))))
                    err=diff(samples[j].rgb-textureLod(b[eye],dest,0.).rgb);
                sum+=min(.2,err);
                if(err<samples[j].w*.65 && err<.075)agree+=1.;
            }
        }
        float relative=valid && baseline>0.?sum/baseline:1.;
        scores[id]=vec4(candidate,relative+.00015*length(candidate));
        support[id]=agree/float(changed);
        barrier();
        if(id<16u){
            uint k=16u*id;
            for(uint j=k+1u;j<16u*(id+1u);++j)if(scores[j].w<scores[k].w)k=j;
            scores[16u*id]=scores[k];support[16u*id]=support[k];
        }
        barrier();
        if(id==0u)for(int i=0;i<256;i+=16)if(scores[i].w<best.w){
            best=scores[i];votes=support[i];turning=turn;
        }
        barrier();
    }
    // Tiny shifts need stronger evidence or they drag static detail.
    bool confident=(best.w<.68 && votes>=.55) ||
        (abs(best.z)>.006*scale && changed>=48u && votes>=.50 && best.w<.67);
    if(length(best.xyz)<.0035*scale && best.w>.31)confident=false;
    // A dominant pan can hide a smaller object moving the other way.
    // Validate the winning fit on 16x16 regions, with 4x4 probes per
    // region. Regions can veto the entire fit before refinement.
    if(confident){
        // During forward motion nearby ground and distant scenery move
        // at different speeds along the same radial path. Count a match
        // at a neighboring depth as support for the camera motion.
        // Bound the farther probe by the original 5% scale limit too.
        bool radial=wide && !turning && abs(best.z)>.006*scale &&
                    abs(best.z)>length(best.xy) && changed>=48u;
        int agree=0,disagree=0;
        for(int y=0;y<4;++y)for(int x=0;x<4;++x){
            ivec2 cell=4*ivec2(gl_LocalInvocationID.xy)+ivec2(x,y);
            ivec2 p=ivec2((vec2(cell)+.5)*vec2(size)/64.);
            vec2 uv=(vec2(p)+.5)*invSize;
            vec3 ray=headRotation[eye]*vec3(uv,1.);
            vec2 q=ray.xy/max(.001,ray.z);
            vec2 shift=best.xy*invSize+(uv-.5)*(best.z/scale);
            if(any(lessThan(q,vec2(0))) || any(greaterThanEqual(q,vec2(1))))continue;
            vec4 old=texelFetch(a[eye],p,0),cur=textureLod(b[eye],q,0.);
            if(abs(cur.a-old.a)>.05)atomicAdd(alphaChange,1u);
            if(diff(old.rgb-cur.rgb)<.05)continue;
            // A silhouette can hide one endpoint. Require disagreement
            // in both directions before counting evidence against the fit.
            vec2 dst=q+shift,src=uv-shift/(1.+best.z/scale);
            if(turning){
                vec2 d=q-fov.xy,delta=best.xy*invSize,tilt=delta*fov.zw*fov.zw;
                float z=1.+best.z/scale;
                dst=fov.xy+(d*z+delta)/max(.1,1.-dot(d,tilt));
                float factor=(z+dot(delta,tilt))/max(.1,z+dot(d,tilt));
                src=uv-d+(d*factor-delta)/z;
            }
            if(any(lessThan(min(dst,src),vec2(0))) ||
               any(greaterThanEqual(max(dst,src),vec2(1))))continue;
            if(diff(old.rgb-textureLod(b[eye],dst,0.).rgb)<.075 ||
               diff(cur.rgb-textureLod(a[eye],src,0.).rgb)<.075){++agree;continue;}
            if(radial){
                vec2 nearUV=uv-shift*min(1.5,.05*scale/abs(best.z));
                if(diff(old.rgb-textureLod(b[eye],q+shift*.55,0.).rgb)<.05 ||
                   (all(greaterThanEqual(nearUV,vec2(0))) && all(lessThan(nearUV,vec2(1))) &&
                    diff(cur.rgb-textureLod(a[eye],nearUV,0.).rgb)<.05)){++agree;continue;}
            }
            ++disagree;
        }
        if(disagree>=6 && disagree>agree)atomicAdd(conflicts,1u);
    }
    barrier();
    if(conflicts>=2u || alphaChange!=0u)confident=false;
    if(id==0u){
        bool depthFit=wide && !turning && abs(best.z)>.004*scale &&
                      abs(best.z)>length(best.xy) && changed>=48u;
        vec2 margin=vec2(size)/16.;
        imageStore(field,ivec2(0,eye),confident?vec4(best.xyz,depthFit?2.:float(turning)):vec4(0));
        imageStore(field,ivec2(1,eye),vec4(vec2(x0,y0)-margin,vec2(x1,y1)+margin));
    }
}
)";
// Model w identifies affine (0), turn (1) or refined zoom (2).
// One bounded adjustment per region, computed once per pair. Only a
// confident full-field zoom needs this pass. A single global transform
// moves the near ground and distant walls by the same amount at equal
// radii, causing a jump at the switch between real source images.
inline constexpr char MotionDepth[] = R"(#version 430 core
layout(local_size_x=9,local_size_y=8)in;
layout(binding=0)uniform sampler2D a[2];
layout(binding=2)uniform sampler2D b[2];
layout(rgba32f,binding=0)uniform image2D field;
layout(location=0)uniform mat3 headRotation[2];
shared float cost[8][9];
shared vec2 offset[8];
shared float initial[8], minimumCost[8];
void main(){
    int eye=int(gl_WorkGroupID.z);
    vec4 model=imageLoad(field,ivec2(0,eye));
    vec4 peer=imageLoad(field,ivec2(0,eye^1));
    if(model.w!=2. || peer.w!=2.)return;
    // Estimate residuals against the same stereo transform used at resolve.
    model.xyz=.5*(model.xyz+peer.xyz);
    ivec2 cell=ivec2(gl_WorkGroupID.xy);
    int lane=int(gl_LocalInvocationID.y),k=int(gl_LocalInvocationID.x);
    cell.y=cell.y*8+lane;
    vec2 center=(vec2(cell)+.5)/16.;
    vec2 size=vec2(textureSize(a[eye],0)),invSize=1./size;
    float scale=.5*max(size.x,size.y),unit=max(1.,round(scale/128.));
    vec2 direction=vec2(k%3-1,k/3-1);
    if(k==4){
        offset[lane]=vec2(0);
        minimumCost[lane]=1e6;
    }
    barrier();
    // Nine lanes search a 3x3 neighborhood per tile with decreasing
    // steps. Total correction per axis is bounded by 1.875 units.
    for(int level=0;level<4;++level){
        float stepSize=unit*exp2(-float(level));
        vec2 candidate=offset[lane]+direction*stepSize;
        float score=0.;
        for(int j=0;j<9;++j){
            vec2 uv=center+vec2(j%3-1,j/3-1)/56.;
            vec3 ray=headRotation[eye]*vec3(uv,1.);
            vec2 q=ray.xy/max(.001,ray.z);
            vec2 shift=(model.xy+candidate)*invSize+(uv-.5)*(model.z/scale);
            vec3 delta=textureLod(a[eye],uv,0.).rgb-textureLod(b[eye],q+shift,0.).rgb;
            score+=min(.16,dot(abs(delta),vec3(.25,.5,.25)));
        }
        cost[lane][k]=score+.008*length(candidate)/unit;
        barrier();
        if(k==4){
            if(level==0)initial[lane]=cost[lane][4];
            int pick=4;
            for(int j=0;j<9;++j){
                if(cost[lane][j]<minimumCost[lane]){
                    minimumCost[lane]=cost[lane][j];
                    pick=j;
                }
            }
            offset[lane]+=vec2(pick%3-1,pick/3-1)*stepSize;
        }
        barrier();
    }
    if(k==4){
        float residual=minimumCost[lane];
        float trust=smoothstep(.02,.15,initial[lane]-residual)*(1.-smoothstep(.4,.85,residual));
        imageStore(field,cell+ivec2(0,2+16*eye),vec4(offset[lane]*trust,0.,0.));
    }
}
)";
inline constexpr char MotionResolve[] = R"(#version 430 core
layout(local_size_x=8,local_size_y=8)in;
layout(binding=0)uniform sampler2D a[2];
layout(binding=2)uniform sampler2D b[2];
layout(binding=4)uniform sampler2D vectors;
layout(rgba8,binding=0)writeonly uniform image2D result[2];
layout(location=0)uniform float fraction;
layout(location=1)uniform int srgb;
layout(location=2)uniform mat3 toOther[2];
layout(location=4)uniform vec4 lens[2];
// Head motion changes screen coordinates even for a stationary surface.
// Compare corresponding rays with a small filtering/quantization tolerance.
bool stationary(int eye,bool early,vec2 uv,vec4 color){
    vec3 ray=toOther[eye]*vec3(uv,1.);
    vec2 q=ray.xy/max(.001,ray.z);
    if(any(lessThan(q,vec2(0))) || any(greaterThanEqual(q,vec2(1))))return false;
    vec4 opposite=early?textureLod(b[eye],q,0.):textureLod(a[eye],q,0.);
    return all(lessThanEqual(abs(color-opposite),vec4(.016)));
}
void main(){
    int eye=int(gl_WorkGroupID.z);
    ivec2 p=ivec2(gl_GlobalInvocationID.xy),size=imageSize(result[eye]);
    if(any(greaterThanEqual(p,size))) return;
    vec4 model=texelFetch(vectors,ivec2(0,eye),0);
    // Toggle the row bit to get the other eye's global transform.
    vec4 peer=texelFetch(vectors,ivec2(0,eye^1),0);
    vec3 fit=model.xyz,other=peer.xyz;
    // Keep the same source instant in both eyes if either eye lacks
    // a reliable fit or the estimated motion magnitudes disagree.
    float lo=min(length(fit),length(other)),hi=max(length(fit),length(other));
    float zoomTolerance=max(2.,.22*abs(fit.z+other.z));
    bool consistent=(model.w==1.)==(peer.w==1.) && lo>=.5 && hi<=lo*1.55+1. && abs(fit.y-other.y)<=max(2.,.25*hi) &&
        abs(fit.z-other.z)<=zoomTolerance;
    vec4 box=texelFetch(vectors,ivec2(1,eye),0);
    vec4 otherBox=texelFetch(vectors,ivec2(1,eye^1),0);
    // Test both eyes symmetrically. Disjoint padded bounds suggest
    // unrelated objects, even when their speeds match. Full-field pans
    // also need compatible horizontal directions.
    if(any(greaterThanEqual(max(box.xy,otherBox.xy),min(box.zw,otherBox.zw))))
        consistent=false;
    bool pan=all(greaterThan(box.zw-box.xy,vec2(size)*vec2(.9,.8))) ||
             all(greaterThan(otherBox.zw-otherBox.xy,vec2(size)*vec2(.9,.8)));
    if(pan && abs(fit.x-other.x)>max(2.,.35*hi))consistent=false;
    if(consistent){
        // In a camera zoom both eyes observe the same world. For a
        // moving subject preserve depth disparity at the source switch.
        if((model.w==2. && peer.w==2.) ||
           ((pan || abs(fit.z+other.z)>2.) && abs(fit.x-other.x)<=max(2.,.22*hi)))
            fit.x=(fit.x+other.x)*.5;
        fit.yz=(fit.yz+other.yz)*.5;
    }else fit=vec3(0);
    // Sample exactly one original image. Never blend incompatible surfaces
    // or move the stationary border around a small pan.
    bool early=fraction<.5;
    vec2 src=vec2(p);
    float zoom=fit.z*2./float(max(size.x,size.y));
    // Invert the interpolated transform around the image centre. Both
    // source choices must land on the same point at the halfway switch.
    vec2 shift=(fit.xy+(src+.5-vec2(size)*.5)*zoom)/(1.+fraction*zoom);
    bool moving=any(notEqual(fit,vec3(0))) &&
        all(greaterThanEqual(src,box.xy)) && all(lessThanEqual(src,box.zw));
    vec4 color;
    if(moving){
        if(model.w==2. && peer.w==2.){
            vec2 region=clamp((src+.5-fraction*shift)/vec2(size),vec2(.5/16.),vec2(15.5/16.));
            vec2 v=vec2(region.x,(2.+16.*region.y)/34.);
            // A surface visible to only one eye must not pull both images.
            vec2 l=textureLod(vectors,v,0.).xy,r=textureLod(vectors,v+vec2(0,16./34.),0.).xy;
            float unit=max(1.,round(float(max(size.x,size.y))/256.));
            float agree=1.-smoothstep(.35,.95,length(l-r)/unit);
            shift+=agree*.5*(l+r)/(1.+fraction*zoom);
        }
        vec2 uv=(src+.5+shift*(early?-fraction:1.-fraction))/vec2(size);
        if(model.w==1.){
            // Invert the partial camera turn, then project the same
            // starting ray into the chosen real image. The two paths
            // meet at the midpoint even with an off-centre lens.
            vec4 fov=lens[eye];
            vec2 d=(src+.5)/vec2(size)-fov.xy;
            vec2 delta=fit.xy/vec2(size),tilt=delta*fov.zw*fov.zw;
            float z=1.+fraction*zoom;
            float factor=(z+fraction*fraction*dot(delta,tilt))/max(.1,z+fraction*dot(d,tilt));
            vec2 start=(d*factor-fraction*delta)/z;
            uv=fov.xy+(early?start:(start*(1.+zoom)+delta)/max(.1,1.-dot(start,tilt)));
        }
        color=early?textureLod(a[eye],uv,0.):textureLod(b[eye],uv,0.);
        // A moving object can enclose stationary scenery in its motion
        // bounds. Preserve only where BOTH the original and shifted
        // footprints are unchanged. A moving silhouette can still cross
        // a pixel even when its two unwarped endpoint colors agree.
        vec4 real=early?texelFetch(a[eye],p,0):texelFetch(b[eye],p,0);
        if(stationary(eye,early,(src+.5)/vec2(size),real) &&
           stationary(eye,early,uv,color))color=real;
    }else{
        color=early?texelFetch(a[eye],p,0):texelFetch(b[eye],p,0);
    }
    if(srgb!=0) color.rgb=mix(12.92*color.rgb,1.055*pow(max(color.rgb,vec3(0)),vec3(1./2.4))-.055,
                              greaterThan(color.rgb,vec3(.0031308)));
    imageStore(result[eye],p,color);
}
)";
}
