struct BillboardPass {bool active=false;camera::Matrix transform{};};
template<typename Params> inline BillboardPass DetectBillboard(const Params& p){
    // Accepted sky geometry must keep its environment projection/compositor.
    if(gEnvironmentDraw)return {};
    BillboardPass result{};const char*flag=rmgxr::frame_environment::Get(rmgxr::frame_environment::Key::NATIVE_BILLBOARDS);
    if(!flag||flag[0]!='1'||p.rmgxrRoute==2||!p.combiner||!p.combiner->usesTexture()||
       (gSP.geometryMode&G_LIGHTING)||!p.vertices||!p.verticesCount)return result;
    const unsigned count=p.elements?p.elementsCount:p.verticesCount;if(count<3||count>6)return result;
    const auto&m=gSP.matrix.modelView[gSP.matrix.modelViewi];
    const float sx=std::hypot(m[0][0],m[0][1]),sy=std::hypot(m[1][0],m[1][1]);
    if(sx<.0001f||sy<.0001f||m[2][2]<.0001f||std::abs(m[0][2])>sx*.003f||std::abs(m[1][2])>sy*.003f||
       std::hypot(m[2][0],m[2][1])>m[2][2]*.003f||m[0][0]*m[1][1]-m[0][1]*m[1][0]<=0)return result;
    camera::Matrix inverse{};if(!camera::InversePerspective(&gSP.matrix.projection[0][0],inverse))return result;
    const float c=m[0][0]/sx,s=m[0][1]/sx;
    float loY=1e9f,hiY=-1e9f;
    for(unsigned i=0;i<count;++i){
        if(p.elements&&GLenum(p.elementsType)!=GL_UNSIGNED_BYTE&&GLenum(p.elementsType)!=GL_UNSIGNED_SHORT)return result;
        const unsigned index=!p.elements?i:GLenum(p.elementsType)==GL_UNSIGNED_BYTE?static_cast<const u8*>(p.elements)[i]:static_cast<const u16*>(p.elements)[i];
        if(index>=p.verticesCount)return result;const auto&v=p.vertices[index];if(v.modify&(MODIFY_XY|MODIFY_Z))return result;
        const float clip[4]={v.x,v.y,v.z,v.w};float view[4]{};
        for(int r=0;r<4;++r)for(int k=0;k<4;++k)view[r]+=inverse[k*4+r]*clip[k];
        if(!std::isfinite(view[3])||std::abs(view[3])<.00001f)return result;
        for(int r=0;r<3;++r){view[r]/=view[3];if(!std::isfinite(view[r]))return result;}
        if(std::abs(view[2]-m[3][2])>std::max(.1f,std::abs(m[3][2])*.0005f))return result;
        const float y=-(view[0]-m[3][0])*s+(view[1]-m[3][1])*c;loY=std::min(loY,y);hiY=std::max(hiY,y);
    }
    if(hiY-loY<.001f)return result;
    const bool upright=std::abs(loY)<(hiY-loY)*.08f&&hiY>0; // base-anchored trees versus centered sprite bodies
    if(!EnsureTargets())return result; // Current predicted head position, not the previous frame's.
    result.active=billboard::Face({m[3][0],m[3][1],m[3][2]},gHeadPositionGame,c,s,upright,result.transform);
    return result;
}
