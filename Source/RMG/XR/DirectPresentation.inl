// Included inside Impl. Menu compatibility is a final-frame copy, never a
// display-list replay. Gameplay keeps the original draw-time native eye path.
using DirectMenuQuery=int(*)();
DirectMenuQuery directMenuQuery=nullptr;
using DirectDesktopGameRectQuery=int(*)(int*);
DirectDesktopGameRectQuery directDesktopGameRectQuery=nullptr;
using DirectSurroundQuery=int(*)(float*);
DirectSurroundQuery directSurroundQuery=nullptr;
bool directSurroundActive=false,directSurroundFresh=false;
int directPresentationMode=-1;
bool directMenuActive=false,directMenuCopied=false,directHudLastMenu=false;
bool directTitleBackdrop=false,directHudLastStartup=false;
std::array<float,3> directHudRotation{};
using PaperDialogueQuery=int(*)(std::uint64_t,float*,float*);
PaperDialogueQuery directPaperDialogueQuery=nullptr;
XrPosef directDialogueWorld{};
std::array<float,3> directDialogueSpeaker{};
std::array<float,2> directDialogueTail{};
float directDialogueScale=1, directDialogueWidthToDistance=1;
bool directDialogueValid=false;
bool CopyDirectMenu(){
    RMGXRDirectEyeFrame target;target.requestHud=1;
    if(!BeginDirectFrame(&target)||!directHudReady)return false;
    GLint read=0,write=0,viewport[4]{};
    gl->glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);
    gl->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&write);
    // The final desktop viewport includes the bars used to fit the game.
    // Use the plugin's current game rectangle for the room quad.
    if(!directDesktopGameRectQuery||!directDesktopGameRectQuery(viewport))
        gl->glGetIntegerv(GL_VIEWPORT,viewport);
    if(viewport[2]<=0||viewport[3]<=0)return false;
    const bool scissor=gl->glIsEnabled(GL_SCISSOR_TEST);gl->glDisable(GL_SCISSOR_TEST);
    gl->glBindFramebuffer(GL_READ_FRAMEBUFFER,glContext->defaultFramebufferObject());gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,directHudFbo);
    gl->glBlitFramebuffer(viewport[0],viewport[1],viewport[0]+viewport[2],viewport[1]+viewport[3],0,0,hudSwapchainWidth,hudSwapchainHeight,GL_COLOR_BUFFER_BIT,GL_LINEAR);
    gl->glBindFramebuffer(GL_READ_FRAMEBUFFER,read);gl->glBindFramebuffer(GL_DRAW_FRAMEBUFFER,write);
    if(scissor)gl->glEnable(GL_SCISSOR_TEST);else gl->glDisable(GL_SCISSOR_TEST);
    if(directSerial<4||directSerial%120==0)LogInfo("0.18A SCREEN-COPY: complete final frame; explicit menu or unsupported-game frame");
    return true;
}
bool FillDirectTitleBackdrop(){
    if(!directMenuCopied||directHudOwnership!=2||!directState.shouldRender)return false;
    RMGXRDirectEyeFrame target;
    if(!BeginDirectFrame(&target)||!directReady||directOwnership[0]!=2||directOwnership[1]!=2)return false;
    rmgxr::startup_card::BlitCorner(*gl,directHudFbo,hudSwapchainWidth,hudSwapchainHeight,
        directFbo,swapchainWidth,swapchainHeight);
    directTitleBackdrop=true;
    return true;
}
#include "DirectSourceSurround.inl"
bool PlaceDirectHud(XrCompositionLayerQuad&hud){
    if(!directHudLastStartup&&directDialogueValid&&!directMenuActive&&NativeCameraRequested()){
        XrPosef head{};
        hud.space=localSpace;
        return rmgxr::projection::HeadPose(directViewsValid?directViews:directLastViews,head)&&
            rmgxr::dialogue_hud::Place(directDialogueWorld,directDialogueScale,
                directDialogueSpeaker,directDialogueTail,directDialogueWidthToDistance,
                head.position,hud.pose,hud.size);
    }
    const int placement=directOptions.hudPlacement;
    // Startup cards need a readable, centered frame even for tiny tabletop
    // presets. Center them in the selected space, not always on the headset.
    const float width=directHudLastStartup?2.f:directSizing.hud;
    const float distance=directHudLastStartup?2.5f:directSizing.hudDistance;
    const float offsetX=directHudLastStartup?0.f:directSizing.hudX;
    const float offsetY=directHudLastStartup?0.f:directSizing.hudY;
    const auto rotation=directHudLastStartup?XrQuaternionf{0,0,0,1}:
        rmgxr::projection::WorldRotation(directHudRotation[0],directHudRotation[1],directHudRotation[2]);
    hud.size={width,width*.75f};hud.space=viewSpace;hud.pose={rotation,{offsetX,offsetY,-distance}};
    if(placement==1&&NativeCameraRequested()){
        if(!nativeAnchorValid)return false;
        const auto m=rmgxr::projection::PoseMatrix(nativeAnchor);
        hud.space=localSpace;
        hud.pose=nativeAnchor;
        hud.pose.orientation=rmgxr::projection::QuaternionProduct(nativeAnchor.orientation,rotation);
        // Use the same room origin as the world and fixed backgrounds.
        hud.pose.position.x+=m[0]*offsetX+m[4]*offsetY-m[8]*distance;
        hud.pose.position.y+=m[1]*offsetX+m[5]*offsetY-m[9]*distance;
        hud.pose.position.z+=m[2]*offsetX+m[6]*offsetY-m[10]*distance;
    }
    return true;
}
void ResetDirectPresentation(){
    directSurroundQuery=nullptr;directSurroundActive=directSurroundFresh=false;
    directDesktopGameRectQuery=nullptr;
    directPresentationMode=-1;directMenuQuery=nullptr;directMenuActive=directMenuCopied=directHudLastMenu=false;
    directHudRotation={};
    directPaperDialogueQuery=nullptr;
    directPaperBattleQuery=nullptr;
    directPaperSkySetter=nullptr;
    paperSkyCalibrated=false;speechRatios={};entryCalibration={};
    paperBattle.active=false;
    directBattleScene=false;
    directDialogueValid=false;
    directTitleBackdrop=directHudLastStartup=false;
}
