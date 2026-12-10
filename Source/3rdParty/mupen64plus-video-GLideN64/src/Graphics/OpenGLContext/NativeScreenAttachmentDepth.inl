struct ScreenAttachmentDepth {
 bool active;GLboolean enabled=GL_FALSE;GLint mask=GL_TRUE,function=GL_LESS;
 explicit ScreenAttachmentDepth(bool value,bool optical=false):active(value){if(!active)return;enabled=glIsEnabled(GL_DEPTH_TEST);glGetIntegerv(GL_DEPTH_WRITEMASK,&mask);glGetIntegerv(GL_DEPTH_FUNC,&function);if(optical)glDisable(GL_DEPTH_TEST);else glEnable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);glDepthFunc(GL_LEQUAL);}
 ~ScreenAttachmentDepth(){if(!active)return;glDepthFunc(function);glDepthMask(mask);if(enabled)glEnable(GL_DEPTH_TEST);else glDisable(GL_DEPTH_TEST);}
};
