template<class Params>inline bool PrimitiveRasterDepth(const Params&p,std::array<camera::Matrix,2>&out){
 if(!p.rmgxrRasterWorld||p.rmgxrHud||p.rmgxrBackdrop||p.rmgxrCopyPass||manual_draw::current.active||RSP.LLE||!p.texrect||!p.combiner||!p.vertices||p.verticesCount!=4||
    gDP.otherMode.depthSource!=G_ZS_PRIM||!gDP.otherMode.depthCompare||!gDP.otherMode.depthUpdate||gDP.colorImage.width!=VI.width)return false;
 bool textured=false;for(unsigned i=0;i<2;++i)if(p.combiner->usesTile(i)){textured=true;if(!gSP.textureTile[i]||gSP.textureTile[i]->textureMode!=TEXTUREMODE_NORMAL)return false;}if(!textured)return false;
 std::array<float,4>rect{1e30f,1e30f,-1e30f,-1e30f};
 for(unsigned i=0;i<4;++i){const auto&v=p.vertices[i];if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.w)||std::abs(v.w-1)>.00001f||!std::isfinite(v.z)||std::abs(v.z-gDP.primDepth.z)>.0001f)return false;rect[0]=std::min(rect[0],v.x);rect[1]=std::min(rect[1],v.y);rect[2]=std::max(rect[2],v.x);rect[3]=std::max(rect[3],v.y);}
 return gPrimitiveRasterAnchor.Resolve(gDirectSerial,gDP.colorImage.address,gDP.depthImageAddress,&gSP.matrix.projection[0][0],gSP.viewport.vscale,gSP.viewport.vtrans,rect,gDP.primDepth.z,out);
}
