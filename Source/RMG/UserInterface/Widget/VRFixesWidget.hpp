#pragma once
#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QVBoxLayout>
#include <functional>
#include <RMG-Core/Settings.hpp>
#include <RMG-Core/VRFixes.hpp>
#include <RMG-Core/VRSettings.hpp>

namespace UserInterface::Widget {
class VRFixesWidget : public QGroupBox {
    std::string profile;
    SettingsID onKey=SettingsID::GUI_XR_FixDK64Visibility;
    SettingsID fixedKey=SettingsID::GUI_XR_FixDK64NoBudget;
    std::string gameId;
    QComboBox* cullingMode=nullptr;
    QComboBox* overlayChoice=nullptr;
    QComboBox* gameFPS=nullptr;
    SettingsID sceneKey=SettingsID::Invalid;
    QComboBox* sceneChoice=nullptr;
    std::function<int()> readScenes;
    QComboBox* interpolationFPS=nullptr;
    struct Preview {
        std::function<int(int,int)> send;
        int undo=0;
        void Apply(QComboBox* field) {
            if(!send || !field)return;
            const int old=send(field->currentData().toInt(),0);
            if(!undo && old>0)undo=old;
        }
        void Revert() {
            if(undo && send)send(0,undo);
            undo=0;
        }
    } visibility,gameRate,interpolation,sceneRate,overlay;
public:
    struct LiveChoices {int overlay=-1, game=-2, culling=-1, interpolation=-2;};
private:
    std::function<LiveChoices()> readPerformance;
    std::array<QCheckBox*,RMGVRFixes::Fixes.size()> boxes{};
public:
    VRFixesWidget(const std::string& md5, const QString& game, QWidget* parent=nullptr)
        : QGroupBox(tr("Per-game VR fixes"),parent),profile(RMGVRSettings::ProfileSection(md5)),gameId(md5) {
        setObjectName("vrFixesGroup");
        auto* layout=new QVBoxLayout(this);
        auto* name=new QLabel(md5.empty()?tr("Choose Edit game VR profile from the library or open a game first."):game,this);
        name->setWordWrap(true);layout->addWidget(name);
        auto addNote=[this,layout](const QString& text) {
            auto* label=new QLabel(text,this);
            label->setWordWrap(true);
            layout->addWidget(label);
        };
        // This portable renderer path is automatic, independent of the
        // profile toggles below. Do not expose a non-functional checkbox.
        const bool automatic=md5=="A722F8161FF489943191330BF8416496";
        if(automatic) {
            addNote(tr("Automatic world culling reduction"));
            addNote(tr("In Native VR, the portable build can keep more of the world visible outside the original camera view. No manual switch is needed."));
        }
        unsigned count=0;
        for(unsigned i=0;i<boxes.size();++i) {
            const auto& fix=RMGVRFixes::Fixes[i];
            if(!RMGVRFixes::Supported(fix,md5))continue;
            // Kazooie's terrain and object switches now share one control.
            if(fix.banjo)continue;
            const bool banjo=fix.setting==SettingsID::GUI_XR_FixBanjoVisibility;
            if(banjo || fix.setting==SettingsID::GUI_XR_FixDK64Visibility) {
                onKey=fix.setting;
                if(banjo)fixedKey=SettingsID::GUI_XR_FixBanjoNoBudget;
                using Mode=RMGVRFixes::DK64Mode;
                auto* title=new QLabel(tr(fix.title),this);
                layout->addWidget(title);
                cullingMode=new QComboBox(this);
                cullingMode->setObjectName(QString::fromLatin1(fix.environment));
                cullingMode->setAccessibleName(title->text());
                title->setBuddy(cullingMode);
                auto option=[this](Mode value,const QString& text,const QString& help) {
                    cullingMode->addItem(text,static_cast<int>(value));
                    cullingMode->setItemData(cullingMode->count()-1,help,Qt::ToolTipRole);
                };
                option(Mode::Enabled,tr("Enabled"),banjo?tr("Use a fixed extended range. Busy scenes may run slower."):tr("Show more loaded objects without the adaptive limit. Busy scenes may run slower."));
                option(Mode::Adaptive,banjo?tr("Adaptive"):tr("Adaptive (recommended)"),banjo?tr("Recommended. Reduce extra drawing in busy scenes to keep the game smooth."):tr("Show more loaded objects and limit extra draws in busy scenes."));
                option(Mode::Disabled,tr("Disabled"),tr("Use the game's original visibility rules."));
                layout->addWidget(cullingMode);
                auto* help=new QLabel(this);
                help->setObjectName(banjo?"banjoCullingDescription":"dk64CullingDescription");
                help->setWordWrap(true);
                layout->addWidget(help);
                auto updateHelp=[this,help] {
                    const QString text=cullingMode->currentData(Qt::ToolTipRole).toString();
                    help->setText(text);
                    cullingMode->setToolTip(text);
                    cullingMode->setAccessibleDescription(text);
                };
                connect(cullingMode,&QComboBox::currentIndexChanged,this,updateHelp);
                connect(cullingMode,&QComboBox::activated,this,[this](int){ visibility.Apply(cullingMode); });
                updateHelp();
                addNote(tr(fix.description));
                ++count;
                continue;
            }
            auto* box=new QCheckBox(tr(fix.title),this);
            box->setObjectName(QString::fromLatin1(fix.environment));
            box->setToolTip(tr(fix.description));
            box->setAccessibleDescription(tr(fix.description));
            boxes[i]=box;
            layout->addWidget(box);
            addNote(tr(fix.description));
            ++count;
        }
        if(!md5.empty()&&!automatic&&!count)addNote(tr("No game-specific VR fixes are registered for this ROM revision."));
        if(cullingMode) {
            addNote(tr("In Native VR, culling changes apply during play or when you resume. OK saves this game's choice. Cancel undoes the preview. Disabled during netplay."));
        } else if(count) {
            addNote(tr("Restart the game in Native VR to apply changes. These settings are saved for this ROM revision and are disabled during netplay."));
        }
        if(boxes[2]&&boxes[3]) {
            connect(boxes[2],&QCheckBox::toggled,boxes[3],&QWidget::setEnabled);
        }
        if(RMGVRFixes::SupportsGameFPS(md5)) {
            auto* rates=new QGroupBox(tr("Frame rate"),this);
            auto* form=new QFormLayout(rates);
            form->setRowWrapPolicy(QFormLayout::WrapLongRows);
            auto combo=[form,rates](const QString& title,const char* name,const QString& help) {
                auto* field=new QComboBox(rates);
                field->setObjectName(QString::fromLatin1(name));
                field->setAccessibleName(title);
                field->setToolTip(help);
                field->setAccessibleDescription(help);
                form->addRow(QString(title).replace("&","&&"),field);
                auto* note=new QLabel(help,rates);
                note->setWordWrap(true);
                form->addRow(note);
                return field;
            };
            gameFPS=combo(tr("Game FPS"),RMGVRFixes::GameFPSEnv,
                tr("Applies in all display modes. Adaptive 60 returns to the original game timing under sustained load and tries 60 FPS again when performance recovers. The fixed target keeps aiming for 60 FPS in heavy scenes."));
            gameFPS->addItem(tr("Original"),0);
            gameFPS->addItem(tr("60 FPS target (default, experimental)"),60);
            gameFPS->addItem(tr("Adaptive 60 FPS (experimental)"),RMGVRFixes::AdaptiveGameFPS);
            connect(gameFPS,&QComboBox::activated,this,[this](int){gameRate.Apply(gameFPS);});
            sceneKey=RMGVRFixes::SceneSetting(md5);
            const bool tooie=md5==RMGVRFixes::TooieUS;
            sceneChoice=combo(tr("Cutscenes & conversations"),
                tooie ? RMGVRFixes::BTScenesEnv : RMGVRFixes::BKScenesEnv,
                tooie ? tr("Target 60 FPS on the title and file screens, in supported opening scenes and in selected conversations. Demos keep their original timing.")
                      : tr("Target 60 FPS in the musical intro, supported opening scenes and conversations. Dialogue uses a separate clock. Demos and transitions keep their original timing."));
            sceneChoice->addItem(tr("Original"),0);
            sceneChoice->addItem(tr("60 FPS"),1);
            connect(sceneChoice,&QComboBox::activated,this,[this](int){sceneRate.Apply(sceneChoice);});
            connect(gameFPS,&QComboBox::currentIndexChanged,this,[this](int){
                sceneChoice->setEnabled(gameFPS->currentData().toInt()!=0);
            });
            if(RMGVRFixes::SupportsInterpolation(md5)) {
                interpolationFPS=combo(tr("Frame interpolation (highly experimental)"),RMGVRFixes::InterpolationEnv,
                    tr("The scene may shake or jump even when your head is still. Leave this off for stable play. Game FPS works independently.\n"
                       "Async Native VR only. Adds one game frame of delay. Unlimited follows the headset refresh rate. Skipped in Mixed Reality and menus."));
                interpolationFPS->addItem(tr("Off (recommended)"),0);
                interpolationFPS->addItem(tr("60 FPS"),60);
                interpolationFPS->addItem(tr("120 FPS"),120);
                interpolationFPS->addItem(tr("Unlimited"),-1);
                connect(interpolationFPS,&QComboBox::activated,this,[this](int){interpolation.Apply(interpolationFPS);});
            }
            layout->addWidget(rates);
            addNote(tr("Frame rate changes apply during play or when you resume. OK saves, Cancel undoes the preview. Disable these options if you see glitches. Disabled during netplay."));
        }
        layout->addStretch();
        Reload();
    }
    void BindLive(std::function<int(int,int)> fn) { visibility.send=std::move(fn); }
    void BindLiveRates(std::function<int(int,int)> game,std::function<int(int,int)> frames) {
        gameRate.send=std::move(game);
        interpolation.send=std::move(frames);
    }
    void BindLiveScenes(std::function<int(int,int)> send,std::function<int()> read) {
        sceneRate.send=std::move(send);
        readScenes=std::move(read);
    }
    void BindOverlay(std::function<int(int,int)> send,std::function<LiveChoices()> read) {
        if(gameId.empty() || overlayChoice)return;
        overlay.send=std::move(send);
        readPerformance=std::move(read);
        auto* form=new QFormLayout();
        overlayChoice=new QComboBox(this);
        overlayChoice->setObjectName("PerformanceOverlay");
        overlayChoice->setAccessibleName(tr("Headset performance overlay"));
        overlayChoice->addItem(tr("Off"),0);
        overlayChoice->addItem(tr("FPS only"),1);
        overlayChoice->addItem(tr("Standard"),2);
        overlayChoice->addItem(tr("Detailed"),3);
        form->addRow(overlayChoice->accessibleName(),overlayChoice);
        static_cast<QVBoxLayout*>(layout())->insertLayout(layout()->count()-1,form);
        connect(overlayChoice,&QComboBox::activated,this,[this](int){overlay.Apply(overlayChoice);});
        Reload();
    }
    // Import live Quest edits independently of the field layout. Do not
    // overwrite a PC preview waiting for the next VI or send it back to XR.
    void SyncPerformance(bool saved=false) {
        if(!readPerformance)return;
        const auto p=readPerformance();
        auto sync=[saved](QComboBox* field, Preview& preview, int value) {
            if(!field)return;
            const int index=field->findData(value);
            if(index<0)return;
            if(saved)preview.undo=0;
            if(!preview.undo && index!=field->currentIndex())field->setCurrentIndex(index);
        };
        sync(overlayChoice,overlay,p.overlay);
        sync(cullingMode,visibility,p.culling);
        sync(gameFPS,gameRate,p.game);
        sync(interpolationFPS,interpolation,p.interpolation);
        if(sceneChoice && readScenes)sync(sceneChoice,sceneRate,readScenes());
    }
    void RevertPreview() {
        overlay.Revert();
        sceneRate.Revert();
        visibility.Revert();
        gameRate.Revert();
        interpolation.Revert();
    }
    void Reload(bool defaults=false) {
        auto loadRate=[this,defaults](QComboBox* field,SettingsID key) {
            if(!field)return;
            const int value=defaults?CoreSettingsGetDefaultIntValue(key):CoreSettingsGetIntValue(key,profile);
            const int index=field->findData(value);
            field->setCurrentIndex(index<0?0:index);
        };
        loadRate(overlayChoice,SettingsID::GUI_XR_PerformanceOverlay);
        if(defaults)overlay.Apply(overlayChoice);
        loadRate(gameFPS,SettingsID::GUI_XR_GameFPS);
        loadRate(sceneChoice,sceneKey);
        if(sceneChoice){
            const int live=!defaults && readScenes ? readScenes() : -1;
            if(live==0 || live==1)sceneChoice->setCurrentIndex(sceneChoice->findData(live));
            sceneChoice->setEnabled(gameFPS->currentData().toInt()!=0);
            if(defaults)sceneRate.Apply(sceneChoice);
        }
        loadRate(interpolationFPS,SettingsID::GUI_XR_InterpolationFPS);
        if(defaults) {
            gameRate.Apply(gameFPS);
            interpolation.Apply(interpolationFPS);
        }
        if(cullingMode) {
            const bool on=!defaults && CoreSettingsGetBoolValue(onKey,profile);
            const auto mode=RMGVRFixes::DK64Selection(on,on && CoreSettingsGetBoolValue(fixedKey,profile));
            cullingMode->setCurrentIndex(cullingMode->findData(static_cast<int>(mode)));
            if(defaults)visibility.Apply(cullingMode);
        }
        for(unsigned i=0;i<boxes.size();++i)if(boxes[i]) {
            const auto& fix=RMGVRFixes::Fixes[i];
            boxes[i]->setChecked(defaults?fix.enabledByDefault:CoreSettingsGetBoolValue(fix.setting,profile));
        }
        if(boxes[2]&&boxes[3])boxes[3]->setEnabled(boxes[2]->isChecked());
        if(!defaults)SyncPerformance();
    }
    void SaveForGame(const std::string& md5) {
        if(!md5.empty() && profile==RMGVRSettings::ProfileSection(md5)) Save();
    }
    void Save() {
        if(overlayChoice)CoreSettingsSetValue(SettingsID::GUI_XR_PerformanceOverlay,profile,overlayChoice->currentData().toInt());
        overlay.undo=0;
        if(gameFPS)CoreSettingsSetValue(SettingsID::GUI_XR_GameFPS,profile,gameFPS->currentData().toInt());
        if(interpolationFPS)CoreSettingsSetValue(SettingsID::GUI_XR_InterpolationFPS,profile,interpolationFPS->currentData().toInt());
        if(sceneChoice)CoreSettingsSetValue(sceneKey,profile,sceneChoice->currentData().toInt());
        sceneRate.undo=gameRate.undo=interpolation.undo=0;
        if(cullingMode) {
            RMGVRFixes::SaveCulling(gameId,profile,cullingMode->currentData().toInt());
            visibility.Apply(cullingMode);
            visibility.undo=0;
        }
        for(unsigned i=0;i<boxes.size();++i)if(boxes[i])
            CoreSettingsSetValue(RMGVRFixes::Fixes[i].setting,profile,boxes[i]->isChecked());
    }
};
}
