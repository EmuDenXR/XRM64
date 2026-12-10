// Explicit Inspector capture only. No acquire/release, replay, redraw or
// per-frame work. Read the current source boundary before PublishFrame.
inline bool DumpComparisonTarget(const std::string&prefix,GLuint target,unsigned width,unsigned height){
 if(!width||!height||width>8192||height>8192||uint64_t(width)*height>16U*1024U*1024U)return false;
 GLint read=0,buffer=0,pbo=0,align=0,row=0,rows=0,pixels=0;
 glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&pbo);glGetIntegerv(GL_PACK_ALIGNMENT,&align);glGetIntegerv(GL_PACK_ROW_LENGTH,&row);glGetIntegerv(GL_PACK_SKIP_ROWS,&rows);glGetIntegerv(GL_PACK_SKIP_PIXELS,&pixels);
 std::vector<unsigned char>rgba(size_t(width)*height*4),rgb(size_t(width)*3),alpha(width);
 glBindFramebuffer(GL_READ_FRAMEBUFFER,target);glGetIntegerv(GL_READ_BUFFER,&buffer);glReadBuffer(target?GL_COLOR_ATTACHMENT0:GL_BACK);
 glBindBuffer(GL_PIXEL_PACK_BUFFER,0);glPixelStorei(GL_PACK_ALIGNMENT,1);glPixelStorei(GL_PACK_ROW_LENGTH,0);glPixelStorei(GL_PACK_SKIP_ROWS,0);glPixelStorei(GL_PACK_SKIP_PIXELS,0);
 glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());
 glReadBuffer(buffer);glBindFramebuffer(GL_READ_FRAMEBUFFER,read);glBindBuffer(GL_PIXEL_PACK_BUFFER,pbo);glPixelStorei(GL_PACK_ALIGNMENT,align);glPixelStorei(GL_PACK_ROW_LENGTH,row);glPixelStorei(GL_PACK_SKIP_ROWS,rows);glPixelStorei(GL_PACK_SKIP_PIXELS,pixels);
 FILE*color=std::fopen((prefix+".ppm").c_str(),"wb");FILE*mask=std::fopen((prefix+"-alpha.pgm").c_str(),"wb");
 if(!color||!mask){if(color)std::fclose(color);if(mask)std::fclose(mask);return false;}
 bool okay=std::fprintf(color,"P6\n%u %u\n255\n",width,height)>0&&std::fprintf(mask,"P5\n%u %u\n255\n",width,height)>0;
 for(unsigned y=height;y-->0;){for(unsigned x=0;x<width;++x){const auto j=(size_t(y)*width+x)*4;for(unsigned c=0;c<3;++c)rgb[x*3+c]=rgba[j+c];alpha[x]=rgba[j+3];}okay&=std::fwrite(rgb.data(),1,rgb.size(),color)==rgb.size();okay&=std::fwrite(alpha.data(),1,alpha.size(),mask)==alpha.size();}
 okay&=std::fclose(color)==0;okay&=std::fclose(mask)==0;return okay;
}
