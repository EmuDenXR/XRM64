// Optional, bounded diagnostics. All image reads/writes happen BEFORE release.
GLuint directDiagnosticFbo = 0, directDiagnosticTexture = 0;
unsigned directCaptureCount = 0;
QString directCaptureFolder;
void CaptureDirectKeyEdge(bool after){
    const char* path=std::getenv("XRM64_MR_EDGE_CAPTURE_DIR");
    if(!path||!*path)return;
    const QDir directory(QString::fromLocal8Bit(path));
    if(!directory.mkpath("."))return;
    QImage image(swapchainWidth,swapchainHeight,QImage::Format_RGBA8888);
    if(image.isNull())return;

    GLint read=0,pack=0,alignment=0,rowLength=0,skipRows=0,skipPixels=0;
    gl->glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);
    gl->glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&pack);
    gl->glGetIntegerv(GL_PACK_ALIGNMENT,&alignment);
    gl->glGetIntegerv(GL_PACK_ROW_LENGTH,&rowLength);
    gl->glGetIntegerv(GL_PACK_SKIP_ROWS,&skipRows);
    gl->glGetIntegerv(GL_PACK_SKIP_PIXELS,&skipPixels);
    gl->glBindFramebuffer(GL_READ_FRAMEBUFFER,directFbo[0]);
    gl->glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
    gl->glPixelStorei(GL_PACK_ALIGNMENT,1);
    gl->glPixelStorei(GL_PACK_ROW_LENGTH,0);
    gl->glPixelStorei(GL_PACK_SKIP_ROWS,0);
    gl->glPixelStorei(GL_PACK_SKIP_PIXELS,0);
    gl->glReadPixels(0,0,image.width(),image.height(),GL_RGBA,GL_UNSIGNED_BYTE,image.bits());
    gl->glPixelStorei(GL_PACK_ALIGNMENT,alignment);
    gl->glPixelStorei(GL_PACK_ROW_LENGTH,rowLength);
    gl->glPixelStorei(GL_PACK_SKIP_ROWS,skipRows);
    gl->glPixelStorei(GL_PACK_SKIP_PIXELS,skipPixels);
    gl->glBindBuffer(GL_PIXEL_PACK_BUFFER,pack);
    gl->glBindFramebuffer(GL_READ_FRAMEBUFFER,read);

    const QString file=QString("frame-%1-%2.png").arg(directSerial).arg(after?"filtered":"original");
#if QT_VERSION >= QT_VERSION_CHECK(6,9,0)
    const auto upright=image.flipped(Qt::Vertical);
#else
    const auto upright=image.mirrored();
#endif
    if(!upright.save(directory.filePath(file)))
        LogWarning("Could not save the MR edge diagnostic image.");
}

bool DirectPatternEnabled() const {
    const char* flag = std::getenv("RMG_XR_STABILITY_PATTERN");
    return flag && flag[0] == '1';
}

void RunDirectDiagnostics(std::uint64_t pairs) {
    const char* capture = std::getenv("RMG_XR_CAPTURE_DIR");
    const bool captureWindow = (directFreshFrames >= 90 && directFreshFrames < 102) ||
                               (directFreshFrames >= 270 && directFreshFrames < 282) ||
                               (directFreshFrames >= 450 && directFreshFrames < 462);
    const bool save = capture && capture[0] && captureWindow && directCaptureCount < 36;
    if (!save && !DirectPatternEnabled()) return;
    if (directOwnership[0] != 2 || directOwnership[1] != 2) return;

    GLint readFbo=0,drawFbo=0,texture=0,packBuffer=0,alignment=0,rowLength=0,skipRows=0,skipPixels=0;
    GLint box[4]{}; GLfloat clear[4]{}; GLboolean mask[4]{};
    gl->glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&readFbo);
    gl->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&drawFbo);
    gl->glGetIntegerv(GL_TEXTURE_BINDING_2D,&texture);
    gl->glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&packBuffer);
    gl->glGetIntegerv(GL_PACK_ALIGNMENT,&alignment);
    gl->glGetIntegerv(GL_PACK_ROW_LENGTH,&rowLength);
    gl->glGetIntegerv(GL_PACK_SKIP_ROWS,&skipRows);
    gl->glGetIntegerv(GL_PACK_SKIP_PIXELS,&skipPixels);
    gl->glGetIntegerv(GL_SCISSOR_BOX,box);
    gl->glGetFloatv(GL_COLOR_CLEAR_VALUE,clear);
    gl->glGetBooleanv(GL_COLOR_WRITEMASK,mask);
    const GLboolean scissor=gl->glIsEnabled(GL_SCISSOR_TEST);
    const GLboolean srgb=gl->glIsEnabled(GL_FRAMEBUFFER_SRGB);
    gl->glDisable(GL_SCISSOR_TEST);
    gl->glDisable(GL_FRAMEBUFFER_SRGB);
    gl->glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);

    if (save) {
        constexpr int width=448,height=480;
        if (directCaptureFolder.isEmpty()) {
            directCaptureFolder=QDir(QString::fromLocal8Bit(capture)).filePath(
                QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss-zzz"));
            if (!QDir().mkpath(directCaptureFolder)) {
                LogError("0.12A.3 cannot create capture folder.");
                directCaptureFolder.clear();
            }
        }
        if (!directDiagnosticFbo) {
            gl->glGenFramebuffers(1,&directDiagnosticFbo);
            gl->glGenTextures(1,&directDiagnosticTexture);
            gl->glBindTexture(GL_TEXTURE_2D,directDiagnosticTexture);
            gl->glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
            gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,directDiagnosticFbo);
            gl->glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,directDiagnosticTexture,0);
            const GLenum attachment=GL_COLOR_ATTACHMENT0;
            gl->glDrawBuffers(1,&attachment);
        }
        gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,directDiagnosticFbo);
        if (!directCaptureFolder.isEmpty() &&
            gl->glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE) {
            gl->glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
            gl->glPixelStorei(GL_PACK_ALIGNMENT,1);
            gl->glPixelStorei(GL_PACK_ROW_LENGTH,0);
            gl->glPixelStorei(GL_PACK_SKIP_ROWS,0);
            gl->glPixelStorei(GL_PACK_SKIP_PIXELS,0);
            QImage image(width,height,QImage::Format_RGBA8888);
            for (unsigned eye=0;eye<2;++eye) {
                gl->glBindFramebuffer(GL_READ_FRAMEBUFFER,directFbo[eye]);
                gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,directDiagnosticFbo);
                gl->glBlitFramebuffer(0,0,swapchainWidth,swapchainHeight,0,0,width,height,GL_COLOR_BUFFER_BIT,GL_NEAREST);
                gl->glBindFramebuffer(GL_READ_FRAMEBUFFER,directDiagnosticFbo);
                gl->glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,image.bits());
                const QString name=QString("frame-%1-eye-%2-pairs-%3.png")
                    .arg(static_cast<qulonglong>(directSerial),6,10,QChar('0'))
                    .arg(eye).arg(static_cast<qulonglong>(pairs));
                if (!image.mirrored(false,true).convertToFormat(QImage::Format_RGB888).save(QDir(directCaptureFolder).filePath(name)))
                    LogError("0.12A.3 capture PNG write failed.");
            }
            ++directCaptureCount;
            LogInfo("0.12A.3 captured-native-pair="+std::to_string(directSerial)+
                    " draw-pairs="+std::to_string(pairs)+" count="+std::to_string(directCaptureCount));
        }
    }

    if (DirectPatternEnabled()) {
        for (unsigned eye=0;eye<2;++eye) {
            gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,directFbo[eye]);
            gl->glDisable(GL_SCISSOR_TEST);
            gl->glClearColor(0.035f,0.08f,0.095f,1.0f);
            gl->glClear(GL_COLOR_BUFFER_BIT);
            // Put a stationary cross at the shared plane's projected center.
            const auto& m=directPlaneProjection[eye];
            const float w=m[15];
            if (std::isfinite(w) && w>0.0001f) {
                const int cx=static_cast<int>(std::lround((m[12]/w*.5f+.5f)*swapchainWidth));
                const int cy=static_cast<int>(std::lround((m[13]/w*.5f+.5f)*swapchainHeight));
                const int span=std::max(12,static_cast<int>(swapchainWidth/16));
                const int line=std::max(2,static_cast<int>(swapchainWidth/400));
                gl->glEnable(GL_SCISSOR_TEST);
                gl->glClearColor(.6f,.6f,.6f,1.f);
                gl->glScissor(cx-span,cy-line,span*2,line*2);
                gl->glClear(GL_COLOR_BUFFER_BIT);
                gl->glScissor(cx-line,cy-span,line*2,span*2);
                gl->glClear(GL_COLOR_BUFFER_BIT);
            }
        }
        if (directFreshFrames<=3 || directFreshFrames%120==0)
            LogInfo("0.12A.3 STABILITY-PATTERN active; native images captured before overwrite; same swapchain lifecycle.");
    }
    gl->glBindBuffer(GL_PIXEL_PACK_BUFFER,packBuffer);
    gl->glPixelStorei(GL_PACK_ALIGNMENT,alignment);
    gl->glPixelStorei(GL_PACK_ROW_LENGTH,rowLength);
    gl->glPixelStorei(GL_PACK_SKIP_ROWS,skipRows);
    gl->glPixelStorei(GL_PACK_SKIP_PIXELS,skipPixels);
    gl->glBindTexture(GL_TEXTURE_2D,texture);
    gl->glColorMask(mask[0],mask[1],mask[2],mask[3]);
    gl->glClearColor(clear[0],clear[1],clear[2],clear[3]);
    gl->glScissor(box[0],box[1],box[2],box[3]);
    if(scissor)gl->glEnable(GL_SCISSOR_TEST);else gl->glDisable(GL_SCISSOR_TEST);
    if(srgb)gl->glEnable(GL_FRAMEBUFFER_SRGB);else gl->glDisable(GL_FRAMEBUFFER_SRGB);
    gl->glBindFramebuffer(GL_READ_FRAMEBUFFER,readFbo);
    gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,drawFbo);
}

void DestroyDirectDiagnostics() {
    if(gl) {
        if(directDiagnosticFbo)gl->glDeleteFramebuffers(1,&directDiagnosticFbo);
        if(directDiagnosticTexture)gl->glDeleteTextures(1,&directDiagnosticTexture);
    }
    directDiagnosticFbo=directDiagnosticTexture=0;
    directCaptureCount=0;directCaptureFolder.clear();
}
