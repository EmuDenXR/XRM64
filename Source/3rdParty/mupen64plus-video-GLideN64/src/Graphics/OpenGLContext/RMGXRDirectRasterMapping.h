#pragma once
#include <array>
#include <cmath>
#include <algorithm>
namespace rmgxr::raster_mapping {
using Transform=std::array<float,4>;
inline Transform SourceToNdc(unsigned width,unsigned height,bool ndc) {
    if(ndc)return {1,1,0,0};
    const float sx=640.f/std::max(1u,width), sy=640.f/std::max(1u,height);
    // N64 raster Y increases downwards; the final GLideN64 VI copy flips it.
    // Direct geometry must perform the equivalent orientation conversion.
    return {sx,-sy,sx-1.f,1.f-sy};
}
// Source viewport translation is part of clip-to-raster placement. A full-size
// viewport can stage several 3D models at different screen centres. Preserve
// that translation before inverse projection; never scale the native HMD FOV.
inline std::array<float,2> FullViewportOffset(const float*scale,const float*centre,unsigned width,unsigned height){
 if(!width||!height)return {0,0};
 for(unsigned i=0;i<2;++i)if(!std::isfinite(scale[i])||!std::isfinite(centre[i]))return {0,0};
 if(std::abs(2*scale[0]-width)>1||std::abs(2*scale[1]-height)>1)return {0,0};
 return {2*centre[0]/width-1,1-2*centre[1]/height};
}
// A small main-raster scissor inset is still full visible-scene coverage.
// This proof is shared by solid-veil routing and its eye mapping.
inline bool BoundedVisibleScissor(float width,float height,const std::array<float,4>&clip){
 if(!std::isfinite(width)||!std::isfinite(height)||width<1||height<1)return false;
 for(float v:clip)if(!std::isfinite(v))return false;
 return clip[0]>=-1&&clip[1]>=-1&&clip[0]<=width*.02f&&clip[1]<=height*.02f&&clip[2]>=width*.98f&&clip[3]>=height*.98f&&clip[2]<=width+1&&clip[3]<=height+4&&clip[2]>clip[0]&&clip[3]>clip[1];
}
inline Transform VisibleSourceToNdc(unsigned width,unsigned height,const std::array<float,4>&clip){
 auto source=SourceToNdc(width,height,false);const float sx=width/(clip[2]-clip[0]),sy=height/(clip[3]-clip[1]);
 source[0]*=sx;source[2]=source[2]*sx+(width-clip[0]-clip[2])/(clip[2]-clip[0]);
 source[1]*=sy;source[3]=source[3]*sy+(clip[1]+clip[3]-height)/(clip[3]-clip[1]);return source;
}
inline std::array<int,4> ProjectScissor(const int viewport[4],const int scissor[4],
                                      const Transform& source,const float* matrix,
                                      unsigned eyeWidth,unsigned eyeHeight,double roundingTolerance=0) {
    if(!eyeWidth||!eyeHeight||viewport[2]<=0||viewport[3]<=0||scissor[2]<=0||scissor[3]<=0)return {0,0,0,0};
    // Clip the convex source rectangle in homogeneous eye coordinates BEFORE
    // dividing by W. A corner behind the eye does not hide the visible remainder.
    struct Point{double x,y,w;};std::array<Point,12>polygon{},next{};unsigned count=4;
    constexpr unsigned corners[4][2]={{0,0},{1,0},{1,1},{0,1}};
    for(unsigned i=0;i<count;++i){
        const double px=(2.*(double(scissor[0])+corners[i][0]*double(scissor[2])-viewport[0])/viewport[2]-1)*source[0]+source[2];
        const double py=(2.*(double(scissor[1])+corners[i][1]*double(scissor[3])-viewport[1])/viewport[3]-1)*source[1]+source[3];
        auto&p=polygon[i];p={matrix[0]*px+matrix[4]*py+matrix[12],matrix[1]*px+matrix[5]*py+matrix[13],matrix[3]*px+matrix[7]*py+matrix[15]};
        if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.w))return {0,0,0,0};
    }
    for(unsigned plane=0;plane<5&&count;++plane){
        const auto distance=[&](const Point&p){switch(plane){case 0:return p.w-1e-6;case 1:return p.w+p.x;case 2:return p.w-p.x;case 3:return p.w+p.y;default:return p.w-p.y;}};
        unsigned size=0;Point previous=polygon[count-1];double before=distance(previous);
        for(unsigned i=0;i<count;++i){const Point current=polygon[i];const double after=distance(current);
            if((before>=0)!=(after>=0)){const double t=before/(before-after);if(size==next.size())return {0,0,0,0};next[size++]={previous.x+t*(current.x-previous.x),previous.y+t*(current.y-previous.y),previous.w+t*(current.w-previous.w)};}
            if(after>=0){if(size==next.size())return {0,0,0,0};next[size++]=current;}
            previous=current;before=after;
        }polygon=next;count=size;
    }
    if(count<3)return {0,0,0,0};
    double minX=eyeWidth,minY=eyeHeight,maxX=0,maxY=0;
    for(unsigned i=0;i<count;++i){const auto&p=polygon[i];if(p.w<=0)return {0,0,0,0};
        const double x=(p.x/p.w*.5+.5)*eyeWidth,y=(p.y/p.w*.5+.5)*eyeHeight;
        minX=std::min(minX,x);maxX=std::max(maxX,x);minY=std::min(minY,y);maxY=std::max(maxY,y);
    }
    // Clamp in floating point before integer conversion to avoid overflow.
    const int x0=int(std::floor(std::clamp(minX+roundingTolerance,0.,double(eyeWidth))));
    const int y0=int(std::floor(std::clamp(minY+roundingTolerance,0.,double(eyeHeight))));
    const int x1=int(std::ceil(std::clamp(maxX-roundingTolerance,0.,double(eyeWidth))));
    const int y1=int(std::ceil(std::clamp(maxY-roundingTolerance,0.,double(eyeHeight))));
    return {x0,y0,std::max(0,x1-x0),std::max(0,y1-y0)};
}
}
