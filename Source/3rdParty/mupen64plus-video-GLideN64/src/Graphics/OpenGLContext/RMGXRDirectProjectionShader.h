#pragma once
#include <string>
#include <algorithm>
#include <cstdlib>
#include "RMGXRSourceDepthMask.h"

namespace rmgxr {
// Wrap the existing generated entry point so ordinary desktop rendering keeps
// its exact shader, while direct eyes use the host's actual runtime projection.
inline std::string DirectProjectionVertex(std::string source, bool layered=false) {
    const char* enabled=std::getenv("RMG_XR_DIRECT_EYES");
    if(!enabled||enabled[0]!='1')return source;
    const auto main=source.find("void main(");
    if(main==std::string::npos)return source;
    source.replace(main,9,"void rmgxrOriginalMain");
    const bool triangleVertex=source.find("aPosition")!=std::string::npos;
    const bool nativeVertex=triangleVertex||source.find("aRectPosition")!=std::string::npos;
    // Private offset applies only while shading a current background strip.
    if(nativeVertex&&!triangleVertex&&source.find("vTexCoord")!=std::string::npos)
        source.insert(source.find("void rmgxrOriginalMain"),"uniform vec4 uRMGXRBackgroundTexOffset;\n");
    if(triangleVertex)source.insert(source.find("void rmgxrOriginalMain"),"uniform vec3 uRMGXRPrimitiveClipDepth;\nuniform vec4 uRMGXRScreenXYClip;\n");
    const bool clipDistance = source.find("gl_ClipDistance[0]") != std::string::npos;
    if(nativeVertex)source.insert(source.find("void rmgxrOriginalMain"),"out highp vec2 rmgxrSourceRaster;\n");
    if (nativeVertex) source += "\nuniform highp int uRMGXRNativeCameraEnabled;\nuniform vec4 uRMGXRNativeClipFromGameClip[4];\n";
    if (triangleVertex) source += "uniform vec4 uRMGXRNativeClipPair[8];\n";
    source+=R"GLSL(
uniform vec4 uRMGXRStereoWindow;
uniform vec4 uRMGXRStereoWindowScissor;
out highp vec4 rmgxrWindowSource;
out highp float rmgxrWindowSourceZ;
uniform int uRMGXRDirectProjectionEnabled;
uniform int uRMGXRBackdropEdges;
uniform int uRMGXRGradientEnabled;
uniform int uRMGXRCloudEnabled;
uniform vec4 uRMGXRCloudWrap;
uniform vec4 uRMGXRCloudLens;
uniform vec4 uRMGXRCloudEye[4];
uniform vec4 uRMGXRGradientBand;
uniform vec4 uRMGXRBackdropBounds;
uniform vec4 uRMGXRDirectClipFromPlane[4];
uniform vec4 uRMGXRDirectSourceToNdc;
uniform int uRMGXRSparseSkyEnabled;
uniform vec4 uRMGXRSparseSkyGrid;
uniform vec4 uRMGXRSparseSkyLens;
uniform vec4 uRMGXRSparseSkyMark;
uniform vec4 uRMGXRSparseSkyEye[4];
void main() {
    rmgxrOriginalMain();
    if (uRMGXRDirectProjectionEnabled != 0 && abs(gl_Position.w) > 0.000001) {
        mat4 rmgxrProjection = mat4(uRMGXRDirectClipFromPlane[0], uRMGXRDirectClipFromPlane[1],
                                    uRMGXRDirectClipFromPlane[2], uRMGXRDirectClipFromPlane[3]);
        vec2 rmgxrNdc = gl_Position.xy * uRMGXRDirectSourceToNdc.xy + gl_Position.ww * uRMGXRDirectSourceToNdc.zw;
        rmgxrWindowSource=vec4(rmgxrNdc,rmgxrNdc.x,gl_Position.w);
        if(uRMGXRStereoWindow.z != 0.0){
            rmgxrWindowSourceZ=gl_Position.z;
            float sourceDepth=gl_Position.z/gl_Position.w;
            // Bring disparity to zero at the aperture and at narrower game viewport edges.
            // Otherwise shifted surfaces can expose a strip of background at either rail.
            float sourceX=rmgxrNdc.x/gl_Position.w;
            float left=max(-1.0,uRMGXRStereoWindowScissor.x);
            float right=min(1.0,uRMGXRStereoWindowScissor.z);
            float edgeWeight=smoothstep(0.0,0.16,min(sourceX-left,right-sourceX));
            float disparity=clamp(uRMGXRStereoWindow.x*(sourceDepth-uRMGXRStereoWindow.y),-.04,.04);
            rmgxrNdc.x+=edgeWeight*disparity*gl_Position.w;
            rmgxrWindowSource.z=rmgxrNdc.x;
        }
        if(uRMGXRSparseSkyEnabled != 0){
            vec2 n=rmgxrNdc/gl_Position.w;
            int columns=int(uRMGXRSparseSkyGrid.x),row=gl_InstanceID/columns,column=gl_InstanceID%columns;
            vec2 centre=uRMGXRSparseSkyMark.xy;
            float yaw=(centre.x*.5+float(column))*6.28318530718/uRMGXRSparseSkyGrid.x;
            float pitch=(centre.y*.5+float(row-int(uRMGXRSparseSkyGrid.y)/2))*3.14159265359/uRMGXRSparseSkyGrid.y;
            vec2 offset=(n-centre)*uRMGXRSparseSkyLens.xy;
            vec3 d=vec3(sin(yaw)*cos(pitch),sin(pitch),-cos(yaw)*cos(pitch));
            d+=offset.x*vec3(cos(yaw),0.0,sin(yaw));
            d+=offset.y*vec3(-sin(yaw)*sin(pitch),cos(pitch),cos(yaw)*sin(pitch));
            mat4 eye=mat4(uRMGXRSparseSkyEye[0],uRMGXRSparseSkyEye[1],uRMGXRSparseSkyEye[2],uRMGXRSparseSkyEye[3]);
            vec4 clip=eye*vec4(d,0.0);gl_Position=vec4(clip.xy,.9999*clip.w,clip.w);
            return;
        }
        if(uRMGXRGradientEnabled != 0){
            vec2 n=rmgxrNdc/gl_Position.w;
            gl_Position=vec4(n.x<0.0?-1.0:1.0,n.y<(uRMGXRGradientBand.x+uRMGXRGradientBand.y)*.5?-1.0:1.0,1.0,1.0);
            return;
        }
        if(uRMGXRCloudEnabled != 0){
            vec2 n=rmgxrNdc/gl_Position.w;
            float angle=n.x*.5*uRMGXRCloudWrap.x+uRMGXRCloudWrap.y;
            vec4 ray=vec4(sin(angle),n.y*uRMGXRCloudLens.y+uRMGXRCloudLens.w,-cos(angle),0.0);
            mat4 eye=mat4(uRMGXRCloudEye[0],uRMGXRCloudEye[1],uRMGXRCloudEye[2],uRMGXRCloudEye[3]);
            vec4 clip=eye*ray;gl_Position=vec4(clip.xy,gl_Position.z/gl_Position.w*clip.w,clip.w);
            return;
        }
        if(uRMGXRBackdropEdges == 1){
            vec2 n=rmgxrNdc/gl_Position.w;
            if(n.x<=-0.98)n.x=min(n.x,uRMGXRBackdropBounds.x);
            if(n.x>= 0.98)n.x=max(n.x,uRMGXRBackdropBounds.y);
            if(n.y<=-0.98)n.y=min(n.y,uRMGXRBackdropBounds.z);
            if(n.y>= 0.98)n.y=max(n.y,uRMGXRBackdropBounds.w);
            rmgxrNdc=n*gl_Position.w;
        }
        vec4 rmgxrClip = rmgxrProjection * vec4(rmgxrNdc, 0.0, gl_Position.w);
        if(uRMGXRBackdropEdges == 2 && rmgxrClip.w > 0.0){
            vec2 n=rmgxrNdc/gl_Position.w;
            float rail=1.02*rmgxrClip.w;
            if(n.x<=-0.98)rmgxrClip.x=min(rmgxrClip.x,-rail);
            if(n.x>= 0.98)rmgxrClip.x=max(rmgxrClip.x, rail);
            if(n.y<=-0.98)rmgxrClip.y=min(rmgxrClip.y,-rail);
            if(n.y>= 0.98)rmgxrClip.y=max(rmgxrClip.y, rail);
        }
        float rmgxrDepthNdc = gl_Position.z / gl_Position.w;
        gl_Position = vec4(rmgxrClip.xy, rmgxrDepthNdc * rmgxrClip.w, rmgxrClip.w);
    }
}
)GLSL";
    if(nativeVertex){const auto call=source.find("    rmgxrOriginalMain();");source.insert(call+std::string("    rmgxrOriginalMain();").size(),triangleVertex?"\n    rmgxrSourceRaster=vec2(0);\n":"\n    rmgxrSourceRaster=aRectPosition.xy;\n");}
    if(nativeVertex&&!triangleVertex&&source.find("uRMGXRBackgroundTexOffset")!=std::string::npos){
        std::string offset;
        if(source.find("vTexCoord0")!=std::string::npos){offset="    vTexCoord0 += uRMGXRBackgroundTexOffset.xy;\n";if(source.find("vTexCoord1")!=std::string::npos)offset+="    vTexCoord1 += uRMGXRBackgroundTexOffset.zw;\n";}
        else offset="    vTexCoord += uRMGXRBackgroundTexOffset.xy;\n";
        const auto call=source.find("    rmgxrOriginalMain();");source.insert(call+std::string("    rmgxrOriginalMain();").size(),"\n"+offset);
    }
    if (nativeVertex) {
        const auto end=source.rfind("}");
        std::string native=R"GLSL(
    if (uRMGXRDirectProjectionEnabled != 0 && uRMGXRNativeCameraEnabled != 0) {
        mat4 nativeClip=mat4(uRMGXRNativeClipFromGameClip[0],uRMGXRNativeClipFromGameClip[1],
                             uRMGXRNativeClipFromGameClip[2],uRMGXRNativeClipFromGameClip[3]);
        vec4 rmgxrGeometricPosition=aPosition;
        if(uRMGXRPrimitiveClipDepth.z != 0.0)
            rmgxrGeometricPosition.z=uRMGXRPrimitiveClipDepth.x*aPosition.w+uRMGXRPrimitiveClipDepth.y;
        gl_Position=nativeClip*rmgxrGeometricPosition;
)GLSL";
        if(triangleVertex){
            const auto at=native.find("        mat4 nativeClip=");
            const auto after=native.find("        vec4 rmgxrGeometricPosition=",at);
            native.replace(at,after-at,R"GLSL(        mat4 nativeClip;
        if(uRMGXRNativeCameraEnabled>=4){
            int rmgxrNativeBase=uRMGXRNativeCameraEnabled==5?4:0;
            nativeClip=mat4(uRMGXRNativeClipPair[rmgxrNativeBase],uRMGXRNativeClipPair[rmgxrNativeBase+1],
                            uRMGXRNativeClipPair[rmgxrNativeBase+2],uRMGXRNativeClipPair[rmgxrNativeBase+3]);
        }else{
            nativeClip=mat4(uRMGXRNativeClipFromGameClip[0],uRMGXRNativeClipFromGameClip[1],
                            uRMGXRNativeClipFromGameClip[2],uRMGXRNativeClipFromGameClip[3]);
        }
)GLSL");
            const auto gate=native.find("uRMGXRDirectProjectionEnabled != 0 && uRMGXRNativeCameraEnabled != 0");
            native.replace(gate,std::string("uRMGXRDirectProjectionEnabled != 0 && uRMGXRNativeCameraEnabled != 0").size(),"(uRMGXRDirectProjectionEnabled != 0 || uRMGXRNativeCameraEnabled>=4) && uRMGXRNativeCameraEnabled != 0");
        }
        if(!triangleVertex){const auto begin=native.find("        vec4 rmgxrGeometricPosition=aPosition;");const auto end=native.find("        gl_Position=nativeClip*rmgxrGeometricPosition;")+std::string("        gl_Position=nativeClip*rmgxrGeometricPosition;").size();native.replace(begin,end-begin,"        gl_Position=nativeClip*aRectPosition;");}
        else if(source.find("aModify;")!=std::string::npos){const auto at=native.find("uRMGXRPrimitiveClipDepth.z != 0.0");native.replace(at,std::string("uRMGXRPrimitiveClipDepth.z != 0.0").size(),"uRMGXRPrimitiveClipDepth.z != 0.0 && aModify[1] == 0.0 && (aModify[0] == 0.0 || (uRMGXRPrimitiveClipDepth.z > 1.5 && uRMGXRScreenXYClip.x != 0.0))");const auto position=native.find("        gl_Position=nativeClip*rmgxrGeometricPosition;");native.insert(position,"        if(uRMGXRScreenXYClip.x != 0.0 && aModify[0] != 0.0 && aModify[1] == 0.0)\n            rmgxrGeometricPosition.xy=(aPosition.xy*uRMGXRScreenXYClip.xy+uRMGXRScreenXYClip.zw)*aPosition.w;\n");}
        if (clipDistance) native+="        gl_ClipDistance[0]=gl_Position.w-gl_Position.z;\n";
        native+="    }\n";
        source.insert(end,native);
    }
    // Actual RDP rectangle vertex programs retain the pre-sky wrapper exactly:
    // neither a color-band nor a cylindrical sprite originates in this path.
    if(nativeVertex&&!triangleVertex){
        for(const char*line:{"uniform int uRMGXRGradientEnabled;\n","uniform vec4 uRMGXRGradientBand;\n","uniform int uRMGXRCloudEnabled;\n","uniform vec4 uRMGXRCloudWrap;\n","uniform vec4 uRMGXRCloudLens;\n","uniform vec4 uRMGXRCloudEye[4];\n"}){
            const auto at=source.find(line);if(at!=std::string::npos)source.erase(at,std::string(line).size());
        }
        for(const char*name:{"        if(uRMGXRGradientEnabled != 0){","        if(uRMGXRCloudEnabled != 0){"}){
            const auto at=source.find(name);if(at!=std::string::npos){unsigned depth=1;auto end=source.find('{',at)+1;while(depth&&end<source.size()){depth+=source[end]=='{';depth-=source[end]=='}';++end;}if(end<source.size()&&source[end]=='\n')++end;source.erase(at,end-at);}
        }
    }
    if(triangleVertex){
        // Keep the shader's intermediate projection in an ordinary variable;
        // publish the final homogeneous position exactly once at the entry point.
        std::size_t at=0;while((at=source.find("gl_Position",at))!=std::string::npos){source.replace(at,11,"rmgxrWorkingPosition");at+=20;}
        const auto entry=source.find("void main()");source.replace(entry,11,"void rmgxrProjectedMain()");
        source.insert(source.find("void rmgxrOriginalMain"),"vec4 rmgxrWorkingPosition;\n");
        source+="\nvoid main(){rmgxrProjectedMain();gl_Position=rmgxrWorkingPosition;}\n";
        // Gate 6 uses the same pair of matrices as gates 4 and 5. Legacy
        // contexts retain the ordinary shader and expose no layer uniform.
        const auto version=source.find("#version");
        const auto line=source.find('\n',version);
        const auto base=source.find("uRMGXRNativeCameraEnabled==5?4:0");
        if (layered && line!=std::string::npos && base!=std::string::npos) {
            source.insert(base,"uRMGXRNativeCameraEnabled==6 ? 4*RMGXR_INSTANCE : ");
            source.insert(line+1,
                "#ifdef GL_ARB_shader_viewport_layer_array\n"
                "#extension GL_ARB_shader_viewport_layer_array : enable\n"
                "#define RMGXR_INSTANCE gl_InstanceID\n"
                "#else\n#define RMGXR_INSTANCE 0\n#endif\n");
            source.insert(source.find("void rmgxrOriginalMain"),
                "\n#ifdef GL_ARB_shader_viewport_layer_array\nuniform int uRMGXRLayerBase;\n#endif\n");
            source.insert(source.rfind('}'),
                "\n#ifdef GL_ARB_shader_viewport_layer_array\n"
                "gl_Layer=uRMGXRNativeCameraEnabled==6 ? gl_InstanceID+uRMGXRLayerBase : 0;\n"
                "#endif\n");
        }
    }
    return source;
}

// Native triangle and raster depth is already in the HMD clip domain.
// Keep source N64 viewport/primitive depth for the untouched original draw.
inline std::string HunterTintFragment(std::string source)
{
    const auto entry = source.find("void main(");
    if (entry == std::string::npos || source.find("fragColor") == std::string::npos)
        return source;
    source.replace(entry, sizeof("void main") - 1, "void rmgxrCombinerMain");
    source += R"GLSL(
uniform vec4 uRMGXRHunterTint;
void main(){
    rmgxrCombinerMain();
    if (uRMGXRHunterTint.a != 0.0)
        fragColor.rgb = mix(fragColor.rgb, uRMGXRHunterTint.rgb, uRMGXRHunterTint.a);
}
)GLSL";
    return source;
}

inline std::string DirectProjectionFragment(std::string source,bool gradientAllowed=false,bool nativeShade=true){
    const char*e=std::getenv("RMG_XR_DIRECT_EYES");if(!e||e[0]!='1')return source;
    // The generic band recognizer permits only an opaque SHADE equation.
    // Per-eye rays extend its horizontal color field without stretching UVs.
    const auto main=source.find("void main(");
    if(gradientAllowed&&main!=std::string::npos&&source.find("fragColor")!=std::string::npos){
        const auto brace=source.find('{',main);
        if(brace!=std::string::npos){
            source.insert(brace+1,R"GLSL(
 if(uRMGXRGradientEnabled != 0){
    vec2 ndc=gl_FragCoord.xy*uRMGXRGradientViewport.zw+uRMGXRGradientViewport.xy;
    vec3 ray=uRMGXRGradientRays[0].xyz*ndc.x+uRMGXRGradientRays[1].xyz*ndc.y+uRMGXRGradientRays[2].xyz;
    float y=(ray.y/max(length(ray.xz),0.000001)-uRMGXRGradientBand.w)/uRMGXRGradientBand.z;
    if((uRMGXRGradientBand.x>-.98&&y<uRMGXRGradientBand.x)||(uRMGXRGradientBand.y<.98&&y>=uRMGXRGradientBand.y))discard;
    fragColor=mix(uRMGXRGradientColors[0],uRMGXRGradientColors[1],clamp((y-uRMGXRGradientBand.x)/(uRMGXRGradientBand.y-uRMGXRGradientBand.x),0.0,1.0));
    return;
 }
)GLSL");
            source.insert(main,R"GLSL(
uniform int uRMGXRGradientEnabled;
uniform vec4 uRMGXRGradientBand;
uniform vec4 uRMGXRGradientViewport;
uniform vec4 uRMGXRGradientRays[3];
uniform vec4 uRMGXRGradientColors[2];
)GLSL");
        }
    }
    size_t at=0;
    bool windowDepth = false;
    while((at=source.find("writeDepth()",at))!=std::string::npos){
        const auto brace=source.find('{',at),semi=source.find(';',at);
        if(brace!=std::string::npos&&brace<semi){
            source.insert(brace+1,"\n if(uRMGXRScreenDepth != 0) return rmgxrSourceWindowDepth();\n if(uRMGXRNativeCameraEnabled>=4) return gl_FragCoord.z;\n");
            const auto line=source.rfind('\n',at);
            source.insert(line==std::string::npos?0:line+1,"uniform int uRMGXRScreenDepth;\nuniform highp int uRMGXRNativeCameraEnabled;\nhighp float rmgxrSourceWindowDepth();\n");
            windowDepth = true;
            break;
        }
        at+=12;
    }
    const auto shade=source.find("lowp vec4 shadeColor =");
    if(nativeShade&&shade!=std::string::npos&&source.find("vShadeColor;")!=std::string::npos){
        const auto end=source.find(';',shade);
        if(end!=std::string::npos){
            source.insert(end+1,"\n if(uRMGXRNativeCameraEnabled != 0) shadeColor=clamp(vShadeColor,0.0,1.0);\n");
            // Production defines writeDepth AFTER main. Move its native flag
            // declaration before all global interfaces/functions that use it.
            const std::string declaration="uniform highp int uRMGXRNativeCameraEnabled;\n";
            for(auto old=source.find(declaration);old!=std::string::npos;old=source.find(declaration))source.erase(old,declaration.size());
            std::size_t insert=source.size(),line=0;
            while(line<source.size()){
                const auto next=source.find('\n',line),first=source.find_first_not_of(" \t\r",line);
                if(first!=std::string::npos&&(next==std::string::npos||first<next)){
                    for(const char*prefix:{"uniform ","IN ","OUT ","in ","out ","layout(","layout (","float writeDepth(","highp float writeDepth(","void main("})if(source.compare(first,std::char_traits<char>::length(prefix),prefix)==0)insert=std::min(insert,line);
                }
                if(next==std::string::npos)break;line=next+1;
            }
            if(insert<source.size())source.insert(insert,declaration);
        }
    }
    // The exact untextured DK64 angular backdrop uses the source's SHADE
    // field, projected into each eye. Screen-space noperspective shade is
    // invalid after eye projection (especially when a vertex crosses W=0).
    // Mode 2 is the DK64 route's explicit zero-disparity aperture marker;
    // ordinary stereo-window mode 1 and flat mode 0 stay unchanged.
    // Keep this independent of the nativeShade fallback, as both fragment
    // variants already declare the smooth source color.
    if(gradientAllowed&&source.find("vShadeColor;")!=std::string::npos){
        const auto dkShade=source.find("lowp vec4 shadeColor =");
        if(dkShade!=std::string::npos){
            const auto end=source.find(';',dkShade);
            if(end!=std::string::npos)
                source.insert(end+1,"\n if(uRMGXRStereoWindow.z == 2.0) shadeColor=clamp(vShadeColor,0.0,1.0);\n");
        }
    }
    const auto maskMain=source.find("void main(");
    if(maskMain!=std::string::npos){const auto brace=source.find('{',maskMain);if(brace!=std::string::npos){source.insert(brace+1,source_depth_mask::Test);source.insert(maskMain,source_depth_mask::Declarations);}}
    const auto windowMain=source.find("void main(");
    if(windowMain!=std::string::npos){const auto brace=source.find('{',windowMain);if(brace!=std::string::npos){
        // Interpolate homogeneous coordinates before clipping. A triangle can
        // cross the scissor without any vertex on the zero-disparity edge.
        source.insert(brace+1,R"GLSL(
 if(uRMGXRStereoWindow.z != 0.0){
     vec2 windowXY = rmgxrWindowSource.zy / rmgxrWindowSource.w;
     if(any(lessThan(windowXY,uRMGXRStereoWindowScissor.xy)) ||
        any(greaterThanEqual(windowXY,uRMGXRStereoWindowScissor.zw)) ||
        any(greaterThan(abs(windowXY),vec2(1.0)))) discard;
 }
)GLSL");
        source.insert(windowMain,"uniform vec4 uRMGXRStereoWindow;\nuniform vec4 uRMGXRStereoWindowScissor;\nin highp vec4 rmgxrWindowSource;\n");
    }}
    if (windowDepth) {
        source += R"GLSL(
in highp float rmgxrWindowSourceZ;
highp float rmgxrSourceWindowDepth(){
    if(uRMGXRStereoWindow.z == 0.0 || abs(rmgxrWindowSource.w) <= 0.000001)
        return gl_FragCoord.z;
    // Undo interpolation in room-window coordinates before depth comparison.
    // Differently tessellated layers then keep their original source depth order.
    float ndc = rmgxrWindowSourceZ / rmgxrWindowSource.w - uRMGXRStereoWindow.w;
    return gl_DepthRange.near + clamp(ndc * 0.5 + 0.5, 0.0, 1.0) * gl_DepthRange.diff;
}
)GLSL";
    }
    return source;
}
} // namespace rmgxr
