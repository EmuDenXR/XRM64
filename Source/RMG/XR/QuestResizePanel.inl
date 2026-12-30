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
bool UploadPanelImage(QImage& image){
#if QT_VERSION >= QT_VERSION_CHECK(6,9,0)
 image=image.flipped(Qt::Vertical);
#else
 image=image.mirrored();
#endif
 GLuint panelImage=0;
#ifdef RMG_XR_ASYNC_PRESENTER
 if(xrPresenter.Enabled()){
  panelImage=xrPresenter.Target(gl,::rmgxr::async_xr::Presenter::Panel);
  if(!panelImage)return false;
 }else
#endif
 {
 uint32_t index=0;XrSwapchainImageAcquireInfo acquire{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
 if(xrAcquireSwapchainImage(resizeSwapchain,&acquire,&index)!=XR_SUCCESS)return false;
 XrSwapchainImageWaitInfo wait{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};wait.timeout=XR_INFINITE_DURATION;
 if(xrWaitSwapchainImage(resizeSwapchain,&wait)!=XR_SUCCESS||index>=resizeImages.size())return false;
 panelImage=resizeImages[index].image;
 }
 GLint active=0,texture=0,pbo=0,alignment=0,row=0,skipRows=0,skipPixels=0;
 gl->glGetIntegerv(GL_ACTIVE_TEXTURE,&active);gl->glActiveTexture(GL_TEXTURE0);gl->glGetIntegerv(GL_TEXTURE_BINDING_2D,&texture);
 gl->glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,&pbo);gl->glGetIntegerv(GL_UNPACK_ALIGNMENT,&alignment);gl->glGetIntegerv(GL_UNPACK_ROW_LENGTH,&row);gl->glGetIntegerv(GL_UNPACK_SKIP_ROWS,&skipRows);gl->glGetIntegerv(GL_UNPACK_SKIP_PIXELS,&skipPixels);
 gl->glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);gl->glPixelStorei(GL_UNPACK_ALIGNMENT,4);gl->glPixelStorei(GL_UNPACK_ROW_LENGTH,0);gl->glPixelStorei(GL_UNPACK_SKIP_ROWS,0);gl->glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);
 gl->glBindTexture(GL_TEXTURE_2D,panelImage);gl->glTexSubImage2D(GL_TEXTURE_2D,0,0,0,768,192,GL_RGBA,GL_UNSIGNED_BYTE,image.constBits());
 gl->glBindTexture(GL_TEXTURE_2D,texture);gl->glActiveTexture(active);gl->glBindBuffer(GL_PIXEL_UNPACK_BUFFER,pbo);gl->glPixelStorei(GL_UNPACK_ALIGNMENT,alignment);gl->glPixelStorei(GL_UNPACK_ROW_LENGTH,row);gl->glPixelStorei(GL_UNPACK_SKIP_ROWS,skipRows);gl->glPixelStorei(GL_UNPACK_SKIP_PIXELS,skipPixels);
#ifdef RMG_XR_ASYNC_PRESENTER
 if(!xrPresenter.Enabled())
#endif
 {
  // Async panel publication flushes after placing its ready fence.
  gl->glFlush();
  XrSwapchainImageReleaseInfo release{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};if(xrReleaseSwapchainImage(resizeSwapchain,&release)!=XR_SUCCESS)return false;
 }
 return true;
}
#include "PerformancePanel.inl"
#include "QuestQuickPanel.inl"
bool PrepareQuestResizePanel(XrCompositionLayerQuad&quad,unsigned reservedLayers=2){
 if(!questResize.Target()||resizePanelFailed||sessionState!=XR_SESSION_STATE_FOCUSED)return false;
 const auto fail=[&](){resizePanelFailed=true;CancelQuickSettings();questResize.Reset();questActions.SetEditing(false);LogWarning("1.10B Quest sizing panel unavailable; edit mode stopped, gameplay retained.");return false;};
 if(reservedLayers>=resizeMaxLayers||!CreateResizeChain())return fail();
 uploadedLevel=0;
 const char*targets[]={"","WORLD","HUD","BACKGROUND","ALL"};const int target=questResize.Target();
 QImage image(768,192,QImage::Format_RGBA8888_Premultiplied);image.fill(Qt::transparent);
 {QPainter painter(&image);painter.setRenderHint(QPainter::Antialiasing,!directMrMode);painter.setPen(Qt::NoPen);painter.setBrush(QColor(15,22,32,directMrMode?255:238));painter.drawRoundedRect(0,0,768,192,18,18);
  if(quickMenu.Active())PaintQuickSettings(painter);
  else {
  QFont font;font.setPixelSize(target==4?23:30);font.setBold(true);painter.setFont(font);painter.setPen(QColor(90,220,245));
  const auto& s=directSizing;
  const float value=target==1?s.world*100:target==2?s.hud:s.background;
  QString title=target==4
      ?QString("%1  |  World %2%   HUD %3m   BG %4").arg(questResize.Linked()?"ALL LINKED":"ALL SEPARATE")
         .arg(s.world*100,0,'f',0).arg(s.hud,0,'f',2)
         .arg(s.backgroundControls.enabled?QString::number(s.background,'f',2)+"m":"off")
      :QString("%1 SIZE  %2%3").arg(targets[target]).arg(value,0,'f',target==1?0:2).arg(target==1?"%":" m");
  if(directPaperMarioTabletop&&!directStereoWindow)title.prepend(paperBattle.active?"BATTLE  |  ":"FIELD  |  ");
  painter.drawText(QRect(20,8,728,40),Qt::AlignCenter,title);
  font.setBold(false);font.setPixelSize(23);painter.setFont(font);painter.setPen(Qt::white);
  painter.drawText(QRect(12,48,744,30),Qt::AlignCenter,questResize.Linked()?
      "One grip to move   |   Both grips to rotate and resize together":target==2?"ONE grip: move HUD | BOTH grips: rotate + resize":questResize.Dragging()?"Pull hands apart to enlarge / together to shrink":target==4?"ONE grip: move world + HUD | BOTH grips: resize":"ONE grip: move world | BOTH grips: rotate + resize");
  painter.drawText(QRect(12,82,744,30),Qt::AlignCenter,
      paperBattle.active?"Y: layer   X: reset   A: save battle   B: undo   RT: VR settings":
                         "Y: layer   X: reset   A: keep   B: undo   RT: VR settings");
  font.setPixelSize(18);painter.setFont(font);painter.drawText(QRect(12,113,744,24),Qt::AlignCenter,
      target==4?(questResize.Linked()?"LT to unlink   |   Left stick to move   |   Right stick for depth":
                                     "LT to link all   |   Left stick to move   |   Right stick for depth"):
      "Left stick: LEFT / RIGHT / UP / DOWN | Right stick: NEAR / FAR");
  font.setPixelSize(16);painter.setFont(font);
  const QString position=target==2
      ?QString("HUD: X %1 m   Y %2 m   Distance %3 m").arg(s.hudX,0,'f',2).arg(s.hudY,0,'f',2).arg(s.hudDistance,0,'f',2)
      :target==3?QString("Background: X %1 m   Y %2 m   Distance %3 m").arg(s.backgroundControls.x,0,'f',2).arg(s.backgroundControls.y,0,'f',2).arg(s.backgroundControls.distance,0,'f',2)
      :QString("World offsets: X %1 m   Y %2 m   Depth %3 m").arg(s.worldX,0,'f',2).arg(s.worldY,0,'f',2).arg(s.worldDepth,0,'f',2);
  painter.drawText(QRect(12,137,744,22),Qt::AlignCenter,position);
  font.setPixelSize(16);painter.setFont(font);painter.setPen(QColor(180,195,210));painter.drawText(QRect(12,163,744,26),Qt::AlignCenter,
      paperBattle.active?"RT: VR settings  >  Save Battle Settings      A: Save layout only":"RT: VR settings  >  Save Field Settings");
  }
 }
 if(!UploadPanelImage(image))return fail();
 quad.layerFlags=XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT;quad.space=viewSpace;quad.eyeVisibility=XR_EYE_VISIBILITY_BOTH;
 quad.subImage.swapchain=resizeSwapchain;quad.subImage.imageRect.extent={768,192};quad.pose.orientation.w=1;quad.pose.position={0,-.32f,-1.4f};quad.size={1.05f,.2625f};return true;
}
