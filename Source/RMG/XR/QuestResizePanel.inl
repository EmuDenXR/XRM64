bool CreateResizeChain(){
 if(!resizeSwapchain){
  XrSwapchainCreateInfo create{XR_TYPE_SWAPCHAIN_CREATE_INFO};create.usageFlags=XR_SWAPCHAIN_USAGE_SAMPLED_BIT|XR_SWAPCHAIN_USAGE_TRANSFER_DST_BIT;
  create.format=resizeFormat;create.sampleCount=1;create.width=768;create.height=192;create.faceCount=create.arraySize=create.mipCount=1;
  if(xrCreateSwapchain(session,&create,&resizeSwapchain)!=XR_SUCCESS)return false;
  uint32_t n=0;if(xrEnumerateSwapchainImages(resizeSwapchain,0,&n,nullptr)!=XR_SUCCESS||!n)return false;
  resizeImages.assign(n,{XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_KHR});
  if(xrEnumerateSwapchainImages(resizeSwapchain,n,&n,reinterpret_cast<XrSwapchainImageBaseHeader*>(resizeImages.data()))!=XR_SUCCESS)return false;
 }
 return true;
}
bool PrepareQuestResizePanel(XrCompositionLayerQuad&quad,unsigned reservedLayers=2){
 if(!questResize.Target()||resizePanelFailed||sessionState!=XR_SESSION_STATE_FOCUSED)return false;
 const auto fail=[&](){resizePanelFailed=true;questResize.Reset();questActions.SetEditing(false);LogWarning("1.10B Quest sizing panel unavailable; edit mode stopped, gameplay retained.");return false;};
 if(reservedLayers>=resizeMaxLayers||!CreateResizeChain())return fail();
 const char*targets[]={"","WORLD","HUD","BACKGROUND","ALL"};const int target=questResize.Target();
 QImage image(768,192,QImage::Format_RGBA8888_Premultiplied);image.fill(Qt::transparent);
 {QPainter painter(&image);painter.setRenderHint(QPainter::Antialiasing,!directMrMode);painter.setPen(Qt::NoPen);painter.setBrush(QColor(15,22,32,directMrMode?255:238));painter.drawRoundedRect(0,0,768,192,18,18);
  QFont font;font.setPixelSize(target==4?23:30);font.setBold(true);painter.setFont(font);painter.setPen(QColor(90,220,245));
  const float value=target==1?g_liveWorldScale.load()*100:target==2?g_liveHudWidth.load():g_liveBackgroundWidth.load();
  const QString title=target==4?QString("ALL  |  World %1%  HUD %2m  BG %3m").arg(g_liveWorldScale.load()*100,0,'f',0).arg(g_liveHudWidth.load(),0,'f',1).arg(g_liveBackgroundWidth.load(),0,'f',1):QString("%1 SIZE  %2%3").arg(targets[target]).arg(value,0,'f',target==1?0:2).arg(target==1?"%":" m");
  painter.drawText(QRect(20,8,728,40),Qt::AlignCenter,title);
  font.setBold(false);font.setPixelSize(23);painter.setFont(font);painter.setPen(Qt::white);
  painter.drawText(QRect(12,48,744,30),Qt::AlignCenter,target==2?"ONE grip: move HUD | BOTH grips: rotate + resize":questResize.Dragging()?"Pull hands apart to enlarge / together to shrink":target==4?"ONE grip: move world + HUD | BOTH grips: resize":"ONE grip: move world | BOTH grips: rotate + resize");
  painter.drawText(QRect(12,82,744,30),Qt::AlignCenter,"Y: next layer    X: reset layer    A: keep    B: undo");
  font.setPixelSize(18);painter.setFont(font);painter.drawText(QRect(12,113,744,24),Qt::AlignCenter,"Left stick: LEFT / RIGHT / UP / DOWN | Right stick: NEAR / FAR");
  font.setPixelSize(16);painter.setFont(font);
  const QString position=target==2
      ?QString("HUD: X %1 m   Y %2 m   Distance %3 m").arg(g_liveHudOffsetX.load(),0,'f',2).arg(g_liveHudOffsetY.load(),0,'f',2).arg(g_liveHudDistance.load(),0,'f',2)
      :QString("World offsets: X %1 m   Y %2 m   Depth %3 m").arg(g_liveWorldX.load(),0,'f',2).arg(g_liveWorldY.load(),0,'f',2).arg(g_liveWorldDepth.load(),0,'f',2);
  painter.drawText(QRect(12,137,744,22),Qt::AlignCenter,position);
  font.setPixelSize(16);painter.setFont(font);painter.setPen(QColor(180,195,210));painter.drawText(QRect(12,163,744,26),Qt::AlignCenter,"Use VR Settings > Save to per-game settings to keep changes");}
#if QT_VERSION >= QT_VERSION_CHECK(6,9,0)
 image=image.flipped(Qt::Vertical);
#else
 image=image.mirrored();
#endif
 GLuint panelImage=0;
#ifdef RMG_XR_ASYNC_PRESENTER
 if(xrPresenter.Enabled()){
  panelImage=xrPresenter.Target(gl,::rmgxr::async_xr::Presenter::Panel);
  if(!panelImage)return fail();
 }else
#endif
 {
 uint32_t index=0;XrSwapchainImageAcquireInfo acquire{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
 if(xrAcquireSwapchainImage(resizeSwapchain,&acquire,&index)!=XR_SUCCESS)return fail();
 XrSwapchainImageWaitInfo wait{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};wait.timeout=XR_INFINITE_DURATION;
 if(xrWaitSwapchainImage(resizeSwapchain,&wait)!=XR_SUCCESS||index>=resizeImages.size())return fail();
 panelImage=resizeImages[index].image;
 }
 GLint active=0,texture=0,pbo=0,alignment=0,row=0,skipRows=0,skipPixels=0;
 gl->glGetIntegerv(GL_ACTIVE_TEXTURE,&active);gl->glActiveTexture(GL_TEXTURE0);gl->glGetIntegerv(GL_TEXTURE_BINDING_2D,&texture);
 gl->glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,&pbo);gl->glGetIntegerv(GL_UNPACK_ALIGNMENT,&alignment);gl->glGetIntegerv(GL_UNPACK_ROW_LENGTH,&row);gl->glGetIntegerv(GL_UNPACK_SKIP_ROWS,&skipRows);gl->glGetIntegerv(GL_UNPACK_SKIP_PIXELS,&skipPixels);
 gl->glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);gl->glPixelStorei(GL_UNPACK_ALIGNMENT,4);gl->glPixelStorei(GL_UNPACK_ROW_LENGTH,0);gl->glPixelStorei(GL_UNPACK_SKIP_ROWS,0);gl->glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);
 gl->glBindTexture(GL_TEXTURE_2D,panelImage);gl->glTexSubImage2D(GL_TEXTURE_2D,0,0,0,768,192,GL_RGBA,GL_UNSIGNED_BYTE,image.constBits());
 gl->glBindTexture(GL_TEXTURE_2D,texture);gl->glActiveTexture(active);gl->glBindBuffer(GL_PIXEL_UNPACK_BUFFER,pbo);gl->glPixelStorei(GL_UNPACK_ALIGNMENT,alignment);gl->glPixelStorei(GL_UNPACK_ROW_LENGTH,row);gl->glPixelStorei(GL_UNPACK_SKIP_ROWS,skipRows);gl->glPixelStorei(GL_UNPACK_SKIP_PIXELS,skipPixels);gl->glFlush();
#ifdef RMG_XR_ASYNC_PRESENTER
 if(!xrPresenter.Enabled())
#endif
 {
  XrSwapchainImageReleaseInfo release{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};if(xrReleaseSwapchainImage(resizeSwapchain,&release)!=XR_SUCCESS)return fail();
 }
 quad.layerFlags=XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT;quad.space=viewSpace;quad.eyeVisibility=XR_EYE_VISIBILITY_BOTH;
 quad.subImage.swapchain=resizeSwapchain;quad.subImage.imageRect.extent={768,192};quad.pose.orientation.w=1;quad.pose.position={0,-.32f,-1.4f};quad.size={1.05f,.2625f};return true;
}
