#pragma once
// Accepted0.73A four-fetch shader: independent pixel/performance reference.
inline const char* ReferencePanoramaFragment(){return R"GLSL(#version 330 core
in vec2 skyNdc;out vec4 skyColor;
uniform sampler2DArray skyTiles;
uniform vec4 skyRays[3];uniform vec2 skyOrigin;uniform vec3 skyTint;
vec3 sourcePixel(ivec2 p){p=ivec2((p.x%256+256)%256,clamp(p.y,0,255));ivec2 tile=p/32;return texelFetch(skyTiles,ivec3(p%32,tile.y*8+tile.x),0).rgb;}
void main(){
 vec3 d=normalize(mat3(skyRays[0].xyz,skyRays[1].xyz,skyRays[2].xyz)*vec3(skyNdc,1));
 float cp=cos(skyOrigin.y),sp=sin(skyOrigin.y);vec3 world=vec3(d.x,cp*d.y-sp*d.z,-sp*d.y-cp*d.z);
 vec2 uv=vec2(skyOrigin.x+atan(world.x,world.z)/6.28318530718,0.5-asin(clamp(world.y,-1.0,1.0))*0.75/3.14159265359);
 vec2 texel=vec2(fract(uv.x),clamp(uv.y,0.0,1.0))*256.0-0.5;ivec2 p=ivec2(floor(texel));vec2 f=fract(texel);
 vec3 color=mix(mix(sourcePixel(p),sourcePixel(p+ivec2(1,0)),f.x),mix(sourcePixel(p+ivec2(0,1)),sourcePixel(p+ivec2(1,1)),f.x),f.y);
 skyColor=vec4(color*skyTint,1);
}
)GLSL";}
