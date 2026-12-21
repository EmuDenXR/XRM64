#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace rmgxr::paper_dialogue {

using Position = std::array<float, 3>;
using Tail = std::array<float,2>;

// US revision 0. The event and message state locations are documented by
// pmret/papermario (ver/us/symbol_addrs.txt, src/evt/msg_api.c and common_structs.h).
inline constexpr std::uint64_t UsRom = 0x65eee53aed7d733cULL;
inline constexpr std::uint32_t WorldScripts = 0x802da490;
inline constexpr std::uint32_t CurrentPrintContext = 0x802db260;
inline constexpr std::uint32_t SpeechClosed = 0x802db264;
inline constexpr unsigned CallOpcode = 67; // EVT_OP_CALL
inline constexpr std::uint32_t PlayerStatus = 0x8010efc8;

struct Memory {
    const std::uint8_t* data;
    std::uint32_t size;

    bool Contains(std::uint32_t address,unsigned bytes) const {
        if(!data||address<0x80000000U)return false;
        const auto offset=address-0x80000000U;
        return offset<size&&bytes<=size-offset;
    }
    std::uint32_t Word(std::uint32_t address) const {
        std::uint32_t value=0;
        if(!(address&3)&&Contains(address,4))std::memcpy(&value,data+(address-0x80000000U),4);
        return value;
    }
    unsigned Byte(std::uint32_t address) const {
        return Contains(address^3,1)?data[(address-0x80000000U)^3]:0;
    }
    int Half(std::uint32_t address) const {
        const unsigned value=(Byte(address)<<8)|Byte(address+1);
        return value<0x8000?int(value):int(value)-0x10000;
    }
    float Float(std::uint32_t address) const {
        const auto raw=Word(address);
        float value;
        std::memcpy(&value,&raw,4);
        return value;
    }
};

// US revision 0: game_modes.c stores CurGameMode as a guest halfword.
inline constexpr std::uint32_t CurrentGameMode=0x800a08f0U;
inline constexpr int LogoGameMode=1;
inline bool StartupLogos(std::uint64_t rom, const Memory& ram) {
    return rom==UsRom&&ram.Half(CurrentGameMode)==LogoGameMode;
}

// Battle messages use ActorSpeak's own printer and actor, separate from
// the overworld scripts. These symbols are for the same US revision.
inline constexpr std::uint32_t BattlePrintContext=0x8029fa60U;
inline constexpr std::uint32_t BattleSpeechClosed=0x8029fa68U;
inline constexpr std::uint32_t BattleSpeakingActor=0x8029fa74U;
inline constexpr int BattleGameMode=8;
// GameStatus.context (US). state_step_battle changes it only after the
// last field draws, and state_step_end_battle changes it back on return.
inline constexpr std::uint32_t GameContext=0x80074024U+0x70;
inline bool BattleScene(const Memory& ram) {
    const int mode=ram.Half(CurrentGameMode);
    return (mode==BattleGameMode||mode==9)&&ram.Byte(GameContext)==1;
}

inline unsigned PrintState(const Memory& ram,std::uint32_t context,std::uint32_t closed){
    if(!ram.Contains(context,0x510)||ram.Word(context+0x504)!=closed||ram.Word(closed)!=0)return 0;
    const auto state=ram.Byte(context+0x4f8);
    return state<=14?state:0;
}

// US pause book. The last complete page stays visible during unpause until
// field rendering resumes. Tab rotations are perspective draws in both eyes.
// Unlike the title and file select, the book belongs on the player's HUD.
inline constexpr int PauseGameMode=10, UnpauseGameMode=11;
inline bool PauseScreen(std::uint64_t rom,const Memory& ram){
    if(rom!=UsRom)return false;
    const int mode=ram.Half(CurrentGameMode);
    return mode==PauseGameMode || mode==UnpauseGameMode;
}

inline bool StartScreen(std::uint64_t rom,const Memory& ram){
    if(rom!=UsRom)return false;
    const int mode=ram.Half(CurrentGameMode);
    return mode==2||mode==14; // Title screen and file select.
}

struct Speaker {
    std::uint32_t printer=0,message=0,event=0,id=0,npc=0;

    bool Read(const Memory& ram, Position& anchor) {
        if(ram.Half(CurrentGameMode)==BattleGameMode){
            *this={};
            const auto context=ram.Word(BattlePrintContext);
            const auto actor=ram.Word(BattleSpeakingActor);
            if(!PrintState(ram,context,BattleSpeechClosed)||!ram.Contains(actor,0x192))return false;
            const auto height=ram.Byte(actor+0x191);
            if(!height)return false;
            const unsigned half=(ram.Word(actor)&0x8000U)?2:1;
            anchor={ram.Float(actor+0x144)+ram.Half(actor+0x150),
                    ram.Float(actor+0x148)+ram.Half(actor+0x152)+height/half,
                    ram.Float(actor+0x14c)+ram.Half(actor+0x154)};
            for(float v:anchor)if(!std::isfinite(v)||std::abs(v)>100000.f)return false;
            printer=context;
            return true;
        }
        const auto context=ram.Word(CurrentPrintContext);
        const auto state=PrintState(ram,context,SpeechClosed);
        if(!state){*this={};return false;}
        const auto msg=ram.Word(context+8);

        std::uint32_t owner=0,actor=0;
        bool heldOwner=false;
        for(unsigned slot=0;slot<128;++slot){
            const auto script=ram.Word(WorldScripts+slot*4);
            if(!ram.Contains(script,0x168)||!ram.Byte(script))continue;
            if(script==event&&ram.Word(script+0x144)==id)heldOwner=true;
            if(ram.Byte(script+2)!=CallOpcode||!ram.Byte(script+5))continue;
            const auto call=ram.Word(script+0x80);
            if(call!=0x802d02b0U&&call!=0x802d02ccU&&call!=0x802d02e8U&&call!=0x802d0304U)continue;
            const auto who=ram.Word(script+0xb4); // varTablePtr[12]
            if(who!=0xfffffffeU&&(!ram.Contains(who,0xaa)||!ram.Word(who)))continue;
            if(owner&&actor!=who){*this={};return false;}
            owner=script;
            actor=who;
        }
        if(owner){
            printer=context;message=msg;event=owner;id=ram.Word(owner+0x144);npc=actor;
        }else if(printer!=context||message!=msg||!event||state<=2||(!heldOwner&&state!=3)){
            *this={};
            return false;
        }

        const bool player=npc==0xfffffffeU;
        if(!player&&(!ram.Contains(npc,0xaa)||!ram.Word(npc)))return false;
        const auto pos=player?PlayerStatus+0x28:npc+0x38;
        const auto height=ram.Half(player?PlayerStatus+0xb0:npc+0xa8);
        if(height<1||height>512)return false;
        anchor={ram.Float(pos),ram.Float(pos+4)+height,ram.Float(pos+8)};
        for(float v:anchor)if(!std::isfinite(v)||std::abs(v)>100000.f)return false;
        return true;
    }
};

inline constexpr std::uint64_t BodyMode=0x88cff00551208ULL;
inline constexpr std::uint64_t TailMode=0x8acff0f0a4000ULL;
inline constexpr std::uint64_t FadeBodyMode=0x88cff00504b40ULL;
inline constexpr std::uint64_t FadeTextMode=0xbcff00504b40ULL;
inline constexpr std::uint64_t FadeBodyMux=0x38ff97ffff2cfe7fULL;
inline constexpr std::uint64_t FadeTextMux=0x39ff97ffff2cfe7fULL;
struct Frame {
    std::uint64_t serial=0;
    unsigned colour=0,hud=0;
    bool body=false,tip=false,foreignHud=false;
    std::array<float,4> bounds{2,2,-2,-2};
    Tail tail{};
    float tipLeft=0,tipRight=0;

    void Scope(std::uint64_t nextSerial,unsigned nextColour) {
        if(serial==nextSerial&&colour==nextColour)return;
        *this={};serial=nextSerial;colour=nextColour;
    }
    bool Hud(std::uint64_t mode,std::uint64_t mux=0){
        ++hud;
        switch(mode){
        case BodyMode: case TailMode: body=true;return true;
        case FadeBodyMode:
            if(mux==FadeBodyMux){body=true;return true;}
            break;
        case FadeTextMode:
            if(mux==FadeTextMux)return false;
            break;
        case 0xbcff00504240ULL: body=true;return false; // bubble fill
        case 0xbcff0f0a7008ULL: case 0x183cff0c184b40ULL:return false; // text and arrow
        }
        foreignHud=true;
        return false;
    }
    // The observer sees the original triangle vertices, before GLideN64's
    // viewport transform and quarter-pixel rounding. The raster-to-HUD
    // transform used by the shader only applies *after* that transform.
    void ClipVertex(std::uint64_t mode,float x,float y,float w,
                    const std::array<float,4>& viewport,float halfScreen,
                    const std::array<float,4>& source){
        if(!std::isfinite(w)||w<=0)return;
        const float px=std::floor((x*viewport[0]+viewport[2]*w)*4.f)*.25f/w;
        const float py=std::floor((-y*viewport[1]+viewport[3]*w)*4.f)*.25f/w;
        Geometry(mode,(px/halfScreen-1.f)*source[0]+source[2],
                      (py/halfScreen-1.f)*source[1]+source[3]);
    }
    void Geometry(std::uint64_t mode,float x,float y) {
        if(!std::isfinite(x)||!std::isfinite(y)||std::abs(x)>1.25f||std::abs(y)>1.25f)return;
        if(mode==TailMode){
            // Two triangles share a short bottom edge. Its midpoint stays
            // the same when the game mirrors the tail or repeats a vertex.
            if(!tip||y<tail[1]){
                tipLeft=tipRight=x;tail={x,y};tip=true;
            }else if(y==tail[1]){
                tipLeft=std::min(tipLeft,x);tipRight=std::max(tipRight,x);
                tail[0]=(tipLeft+tipRight)*.5f;
            }
        }else if(mode==BodyMode||mode==FadeBodyMode){
            bounds[0]=std::min(bounds[0],x);
            bounds[1]=std::min(bounds[1],y);
            bounds[2]=std::max(bounds[2],x);
            bounds[3]=std::max(bounds[3],y);
        }
    }
    bool Anchor(std::uint64_t expectedSerial,std::uint64_t allHud,Tail& out,float speakerX=0) const{
        if(serial!=expectedSerial||hud!=allHud||foreignHud||!body)return false;
        if(tip){out=tail;return true;}
        if(!std::isfinite(speakerX))return false;
        if(bounds[0]<bounds[2]&&bounds[1]<bounds[3]){
            // The opening/closing animation can omit the tail. Its authored
            // attachment point scales with the bubble outline.
            const float margin=.12f*(bounds[2]-bounds[0]);
            out={std::clamp(speakerX,bounds[0]+margin,bounds[2]-margin),
                 bounds[1]-.24f*(bounds[3]-bounds[1])};
        }else{
            // Some transitions emit only the fill. Follow the message
            // printer's horizontal origin instead of assuming a side.
            out={std::clamp(speakerX,-1.f,1.f),.2f};
        }
        return true;
    }
};

}
