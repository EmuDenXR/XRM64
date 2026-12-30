#pragma once
#include "QuestControllerMapping.hpp"
#include "../../RMG-Core/VRFixes.hpp"
#include "QuestResize.hpp"
#include "../../3rdParty/mupen64plus-video-GLideN64/src/Graphics/OpenGLContext/RMGXRCameraModes.h"

namespace XR::quest {
struct PerformanceOptions {
    int overlay=0, game=-2, culling=-1, interpolation=-2;
    int scenes=-1; // Available only for the supported Banjo revisions.
};
struct QuickSettings {
    int mr=0;
    bool hideBackdrop=true;
    int camera=0;
    bool window=false;
    float depth=2;
    int hudPlacement=1, backgroundPlacement=1;
    std::uint64_t revision=0, savedRevision=0;
    float parallax=1;
    int copies=0;
    bool hideSky=false;
    PerformanceOptions performance{};
    bool Hidden()const{return mr==1?hideBackdrop:mr==0 && hideSky;}
};

QuickSettings LiveQuickSettings();

class QuickMenu {
public:
    enum Tab { MR, Display, World, HUD, BackdropTab, Performance, TabCount };
    enum Row { MixedReality, Backdrop, Window, Depth, Camera, WorldSize, WorldX, WorldY, WorldZ,
               Hud, HudSize, HudX, HudY, HudDistance, Parallax, Copies, Background, Placement,
               Width, Height, OffsetX, OffsetY, Distance, ResetBackdrop, Overlay, GameRate, Culling, Interpolation, Scenes, SaveGame, Count };
    static constexpr int start[]={MixedReality,Window,Camera,Hud,Parallax,Overlay,SaveGame};
    Tab Page()const{return page;}
    bool Visible(Row row)const{
        if(row==Interpolation)return RMGVRFixes::DeveloperInterpolation && preview.performance.interpolation!=-2;
        if(row==Scenes)return preview.performance.scenes>=0;
        return true;
    }
    // The list, selection and navigation must skip the same optional rows.
    int Rows()const{
        int count=0;
        for(int i=start[page];i<start[page+1];++i)count+=Visible(Row(i));
        return count;
    }
    int Index()const{
        if(selected==SaveGame)return Rows();
        int index=0;
        for(int i=start[page];i<selected;++i)index+=Visible(Row(i));
        return index;
    }
    Row Item(int index)const{
        for(int i=start[page];i<start[page+1];++i)
            if(Visible(Row(i)) && index--==0)return Row(i);
        return SaveGame;
    }
    bool Battle()const{return battle;}
    const ResizeSizes& Layout()const{return layout;}
    bool LayoutEdited()const{return layoutEdited;}
    void Open(const QuickSettings& live,const ResizeSizes& sizes,bool combat){
        active=true;
        battle=combat;
        entry=preview=live;
        entryLayout=layout=sizes;
        layoutEdited=false;
        page=MR;
        selected=MixedReality;
        status=SaveState::Idle;
        buttonsReady=stickReady=armed=false;
    }
    enum class Event { None, Open, Preview, Apply, Cancel, Save };
    enum class SaveState { Idle, Pending, Saved, Failed };
    SaveState Status()const{return status;}
    void FinishSave(bool ok){
        if(!active || status!=SaveState::Pending)return;
        status=ok?SaveState::Saved:SaveState::Failed;
        // B now undoes only changes made after the successful save.
        if(ok){entry=preview;entryLayout=layout;layoutEdited=false;}
    }
    bool Active()const{return active;}
    Row Selected()const{return selected;}
    bool Editable(Row row)const{
        const auto& p=preview.performance;
        switch(row){
        case Backdrop:return preview.mr!=2;
        case GameRate:return p.game!=-2;
        case Scenes:return p.scenes>=0 && (p.game==60 || p.game==-1);
        case Culling:return p.culling>=0;
        case Interpolation:return Visible(row);
        default:return true;
        }
    }
    const QuickSettings& Preview()const{return preview;}
    // The desktop may change a setting while this panel is open. Import
    // untouched rows into both snapshots so Cancel retains those changes.
    void SyncPerformance(const PerformanceOptions& live) {
        if(!active || status==SaveState::Pending)return;
        const auto sync=[&](int PerformanceOptions::*field) {
            auto& before=entry.performance.*field;
            auto& shown=preview.performance.*field;
            if(shown==before && shown!=live.*field) {
                before=shown=live.*field;
                status=SaveState::Idle;
            }
        };
        sync(&PerformanceOptions::overlay);
        sync(&PerformanceOptions::game);
        sync(&PerformanceOptions::culling);
        sync(&PerformanceOptions::interpolation);
        sync(&PerformanceOptions::scenes);
        if(!Visible(selected))selected=Overlay;
    }

    // The right trigger still belongs to the game outside scene editing.
    // A held trigger, button or stick must return to neutral before reuse.
    Event Step(const Controls& c,bool editing,const QuickSettings& live,
               const ResizeSizes& sizes={},bool combat=false){
        if(!editing || !c.active)return Cancel();
        if(!active){
            if(c.r<.2f)armed=true;
            if(!armed || !(c.r>=.65f))return Event::None;
            armed=false;
            if(c.rightClick||c.dpad||c.l>=.65f||c.rightGrip>=.65f)return Event::None;
            Open(live,sizes,combat);
            return Event::Open;
        }
        if(status==SaveState::Pending)return Event::None;
        if(!c.a&&!c.b&&!c.x&&!c.cUp)buttonsReady=true;
        if(buttonsReady && c.x!=c.cUp && !c.a && !c.b){
            page=Tab((int(page)+(c.x?-1:1)+TabCount)%TabCount);
            selected=Item(0);
            buttonsReady=stickReady=false;
            return Event::None;
        }
        if(buttonsReady && c.b)return Cancel();
        if(buttonsReady && c.a){
            if(selected==SaveGame && status!=SaveState::Saved){
                buttonsReady=stickReady=false;
                status=SaveState::Pending;
                return Event::Save;
            }
            active=false;
            return Event::Apply;
        }
        const float x=Axis(c.lx),y=Axis(c.ly);
        if(std::hypot(x,y)<.30f)stickReady=true;
        if(!stickReady || std::max(std::abs(x),std::abs(y))<.65f)return Event::None;
        stickReady=false;
        if(std::abs(y)>=std::abs(x)){
            selected=Item((Index()+(y<0?1:-1)+Rows()+1)%(Rows()+1));
            return Event::None;
        }
        const int dir=x>0?1:-1;
        const auto adjust=[&](float& value,float step,float lo,float hi){
            value=std::clamp(std::round((value+dir*step)*100.f)*.01f,lo,hi);
            layoutEdited=true;
        };
        auto& bg=layout.backgroundControls;
        if(!Editable(selected))return Event::None;
        auto& perf=preview.performance;
        switch(selected){
        case Overlay: perf.overlay=(perf.overlay+dir+4)%4;break;
        case Culling: perf.culling=(perf.culling+dir+3)%3;break;
        case Scenes: perf.scenes=!perf.scenes;break;
        case GameRate: {
            constexpr int rates[]={0,-1,60};
            const int index=perf.game==0?0:perf.game==-1?1:2;
            perf.game=rates[(index+dir+3)%3];break;
        }
        case Interpolation: {
            constexpr int rates[]={0,60,120,-1};
            const int index=perf.interpolation==0?0:perf.interpolation==60?1:perf.interpolation==120?2:3;
            perf.interpolation=rates[(index+dir+4)%4];break;
        }
        case MixedReality: preview.mr=(preview.mr+dir+3)%3; break;
        case Backdrop:
            // A floating 2D screen shows the full source raster.
            if(preview.mr==2)return Event::None;
            if(preview.mr==1)preview.hideBackdrop=!preview.hideBackdrop;
            else preview.hideSky=!preview.hideSky;
            break;
        case Camera:
            preview.camera=NextCamera(preview.camera,dir);
            // The OpenXR window overrides native camera selection.
            preview.window=false;
            break;
        case Window: preview.window=!preview.window; break;
        case Depth:
            preview.depth=std::clamp(std::round(preview.depth*100.f+dir*10.f)/100.f,0.f,3.f);
            break;
        case Hud: preview.hudPlacement=!preview.hudPlacement; break;
        case Background: preview.backgroundPlacement=!preview.backgroundPlacement; break;
        case Parallax: preview.parallax=std::clamp(std::round(preview.parallax*100+dir*10)*.01f,0.f,3.f); break;
        case Copies: preview.copies=std::clamp(preview.copies+dir,0,16);break;
        case WorldSize: adjust(layout.world,.01f,.01f,32.f);break;
        case WorldX: adjust(layout.worldX,.01f,-20,20);break;
        case WorldY: adjust(layout.worldY,.01f,-20,20);break;
        case WorldZ: adjust(layout.worldDepth,.01f,-80,80);break;
        case HudSize: adjust(layout.hud,.01f,PanelMinSize,12);break;
        case HudX: adjust(layout.hudX,.01f,-20,20);break;
        case HudY: adjust(layout.hudY,.01f,-20,20);break;
        case HudDistance: adjust(layout.hudDistance,.01f,-200,200);break;
        case Placement: bg.enabled=!bg.enabled;layoutEdited=true;break;
        case Width: adjust(layout.background,.01f,PanelMinSize,200);bg.enabled=true;break;
        case Height: adjust(layout.height,.01f,PanelMinSize,150);bg.enabled=true;break;
        case OffsetX: adjust(bg.x,.01f,-20,20);bg.enabled=true;break;
        case OffsetY: adjust(bg.y,.01f,-20,20);bg.enabled=true;break;
        case Distance: adjust(bg.distance,.01f,-200,200);bg.enabled=true;break;
        case ResetBackdrop:
            bg={};bg.enabled=true;layout.background=20;layout.height=15;
            preview.backgroundPlacement=1;layoutEdited=true;break;
        case SaveGame:
        case Count: return Event::None;
        }
        status=SaveState::Idle;
        return Event::Preview;
    }

    Event Cancel(bool retarget=false){
        armed=false;
        if(!active)return Event::None;
        active=retarget;
        preview=entry;layout=entryLayout;
        return Event::Cancel;
    }

private:
    static int NextCamera(int current,int dir){
        using namespace rmgxr;
        constexpr int order[]={0,1,2,tabletop::Hybrid,tabletop::Mode,camera_lock::FollowYaw};
        const int count=int(std::size(order));
        int index=0;
        while(index<count && order[index]!=current)++index;
        if(index==count)return 0;
        return order[(index+dir+count)%count];
    }
    SaveState status=SaveState::Idle;
    QuickSettings entry{},preview{};
    ResizeSizes entryLayout{},layout{};
    Tab page=MR;
    bool battle=false,layoutEdited=false;
    Row selected=MixedReality;
    bool active=false,armed=false,stickReady=false,buttonsReady=false;
};
}
