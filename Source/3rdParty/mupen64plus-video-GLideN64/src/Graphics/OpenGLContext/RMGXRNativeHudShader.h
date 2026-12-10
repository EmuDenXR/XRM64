#pragma once
namespace rmgxr::hud_shader {
// Capture combiner RGBA before N64 alpha/coverage substitution. This is an
// opt-in independent HUD pass; the ordinary world/desktop blender is retained.
inline const char* Declaration(){return "uniform lowp int uRMGXRHudPass;\n";}
inline const char* Capture(){return "  lowp vec4 rmgxrHudColor = clampedColor;\n";}
inline const char* Resolve(){return "  if(uRMGXRHudPass == 1){fragColor=rmgxrHudColor;fragColor1=vec4(0.0);} else if(uRMGXRHudPass == 3){fragColor=vec4(rmgxrHudColor.rgb,clamp(clampedColor.a,0.0,1.0));fragColor1=vec4(0.0);} else if(uRMGXRHudPass == 2){fragColor=vec4(rmgxrHudColor.rgb,1.0);fragColor1=vec4(0.0);}\n";}
}
