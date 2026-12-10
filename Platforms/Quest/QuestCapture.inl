// Diagnostic only: read owned source/HUD/eye targets before runtime release.
static bool capturePending=false;
static unsigned captureIndex=0;
static std::string captureDirectory;
static void(*captureBegin)(const char*)=nullptr;
static void(*captureEnd)()=nullptr;
static int(*capturePolicy)(int*)=nullptr;
static void requestCapture(){
 capturePending=true;++captureIndex;
 const std::string root=std::string(app->activity->internalDataPath)+"/captures";mkdir(root.c_str(),0700);
 captureDirectory=root+"/capture-"+std::to_string(std::time(nullptr))+"-"+std::to_string(captureIndex);mkdir(captureDirectory.c_str(),0700);
 if(captureBegin)captureBegin(captureDirectory.c_str());
 LOG("CAPTURE_ARMED index=%u; source/HUD/owned eyes + draw state",captureIndex);
}
static bool captureTarget(const char* name,GLuint fbo,unsigned w,unsigned h){
 if(!fbo||w==0||h==0||w>4096||h>4096)return false;
 for(unsigned i=0;i<16;++i){auto error=glGetError();if(error==GL_NO_ERROR)break;LOG("CAPTURE_PREEXISTING_GL %s %x",name,error);}
 GLint saved=0,pack=4,readBuffer=0,pbo=0,rowLength=0,skipRows=0,skipPixels=0;glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&saved);glGetIntegerv(GL_PACK_ALIGNMENT,&pack);glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&pbo);glGetIntegerv(GL_PACK_ROW_LENGTH,&rowLength);glGetIntegerv(GL_PACK_SKIP_ROWS,&skipRows);glGetIntegerv(GL_PACK_SKIP_PIXELS,&skipPixels);
 glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo);glGetIntegerv(GL_READ_BUFFER,&readBuffer);glReadBuffer(GL_COLOR_ATTACHMENT0);glBindBuffer(GL_PIXEL_PACK_BUFFER,0);glPixelStorei(GL_PACK_ALIGNMENT,1);
 glPixelStorei(GL_PACK_ROW_LENGTH,0);glPixelStorei(GL_PACK_SKIP_ROWS,0);glPixelStorei(GL_PACK_SKIP_PIXELS,0);
 std::vector<unsigned char> pixels(w*h*4);glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
 glReadBuffer(readBuffer);glBindFramebuffer(GL_READ_FRAMEBUFFER,saved);glBindBuffer(GL_PIXEL_PACK_BUFFER,pbo);glPixelStorei(GL_PACK_ALIGNMENT,pack);glPixelStorei(GL_PACK_ROW_LENGTH,rowLength);glPixelStorei(GL_PACK_SKIP_ROWS,skipRows);glPixelStorei(GL_PACK_SKIP_PIXELS,skipPixels);
 const auto error=glGetError();if(error!=GL_NO_ERROR){LOG("CAPTURE_READ_FAIL %s GL=%x",name,error);return false;}
 unsigned minAlpha=255,maxAlpha=0;size_t zero=0,opaque=0;
 for(size_t i=0;i<pixels.size();i+=4){unsigned a=pixels[i+3];minAlpha=std::min(minAlpha,a);maxAlpha=std::max(maxAlpha,a);zero+=a==0;opaque+=a==255;std::swap(pixels[i],pixels[i+2]);}
 unsigned char header[18]{};header[2]=2;header[12]=w&255;header[13]=w>>8;header[14]=h&255;header[15]=h>>8;header[16]=32;header[17]=8;
 const std::string file=captureDirectory+"/capture-"+std::to_string(captureIndex)+"-"+name+".tga";
 std::ofstream out(file,std::ios::binary);out.write(reinterpret_cast<char*>(header),18);out.write(reinterpret_cast<char*>(pixels.data()),pixels.size());
 LOG("CAPTURE_IMAGE %s %ux%u alpha=%u..%u zero=%zu opaque=%zu",name,w,h,minAlpha,maxAlpha,zero,opaque);return bool(out);
}
