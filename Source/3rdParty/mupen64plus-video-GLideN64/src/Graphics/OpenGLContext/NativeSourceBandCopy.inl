inline bool SourceBandCopy(GLuint destination,unsigned size,const std::array<float,4>&r,bool flip=false){
 const auto*fb=frameBufferList().findBuffer(gDP.colorImage.address);if(!fb||fb->m_scale<=0)return false;const float scale=fb->m_scale;
 GLint source=0,read=0;glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&source);glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);if(!source)return false;
 glBindFramebuffer(GL_READ_FRAMEBUFFER,source);GLint mode=0;glGetIntegerv(GL_READ_BUFFER,&mode);glReadBuffer(GL_COLOR_ATTACHMENT0);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,destination);
 glBlitFramebuffer(int(std::lround(r[0]*scale)),int(std::lround((fb->m_height-(flip?r[1]:r[3]))*scale)),int(std::lround(r[2]*scale)),int(std::lround((fb->m_height-(flip?r[3]:r[1]))*scale)),0,0,size,size,GL_COLOR_BUFFER_BIT,GL_LINEAR);glReadBuffer(GLenum(mode));glBindFramebuffer(GL_READ_FRAMEBUFFER,read);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,source);return true;
}
