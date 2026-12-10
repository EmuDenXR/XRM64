struct SourceDepthMaskApi {
 void GetIntegerv(GLenum p,GLint*v){glGetIntegerv(p,v);}void ActiveTexture(GLenum p){glActiveTexture(p);}void BindTexture(GLenum p,GLuint v){glBindTexture(p,v);}
 void GetTexParameteriv(GLenum t,GLenum p,GLint*v){glGetTexParameteriv(t,p,v);}void GetTexLevelParameteriv(GLenum t,GLint l,GLenum p,GLint*v){
#if defined(OS_WINDOWS)
 glGetTexLevelParameteriv(t,l,p,v);
#else
 *v=0; // PC-only qualification; no new GLES texture-level query.
#endif
 }
 void Uniform1i(GLint l,GLint v){glUniform1i(l,v);}void Uniform2f(GLint l,float x,float y){glUniform2f(l,x,y);}void Uniform3f(GLint l,float x,float y,float z){const GLfloat value[]={x,y,z};glUniform3fv(l,1,value);}
};
inline GLuint RasterSourceDepth(float&scaleX,float&scaleY){
#if defined(OS_WINDOWS)
 const auto*image=frameBufferList().findBuffer(gDP.colorImage.address);
 if(!image||image->m_isDepthBuffer||image->m_width!=VI.width||!image->m_pDepthBuffer)return 0;
 GLint sourceFbo=0;glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&sourceFbo);if(GLuint(sourceFbo)!=u32(image->m_FBO))return 0;
 const auto*depth=image->m_pDepthBuffer;const auto*texture=depth->m_pDepthBufferTexture;
 if(depth->m_address!=gDP.depthImageAddress||depth->m_width!=VI.width||!texture||texture->frameBufferTexture!=CachedTexture::fbOneSample||!texture->width||!texture->height)return 0;
 const GLuint name=u32(texture->name);for(const auto&bank:gEyeDepthTextures)for(auto eye:bank)if(eye==name)return 0;
 const float height=two_d::LogicalHeight(VI.height);if(!name||VI.width<=0||height<=0)return 0;
 scaleX=float(texture->width)/VI.width;scaleY=float(texture->height)/height;return name;
#else
 return 0;
#endif
}
