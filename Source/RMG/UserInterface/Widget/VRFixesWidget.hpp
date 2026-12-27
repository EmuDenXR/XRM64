#pragma once
#include <QCheckBox>
#include <QComboBox>
#include <QGroupBox>
#include <QLabel>
#include <QVBoxLayout>
#include <RMG-Core/Settings.hpp>
#include <RMG-Core/VRFixes.hpp>
#include <RMG-Core/VRSettings.hpp>

namespace UserInterface::Widget {
class VRFixesWidget : public QGroupBox {
    std::string profile;
    SettingsID onKey=SettingsID::GUI_XR_FixDK64Visibility;
    SettingsID fixedKey=SettingsID::GUI_XR_FixDK64NoBudget;
    bool kazooie=false;
    QComboBox* cullingMode=nullptr;
    std::array<QCheckBox*,RMGVRFixes::Fixes.size()> boxes{};
public:
    VRFixesWidget(const std::string& md5, const QString& game, QWidget* parent=nullptr)
        : QGroupBox(tr("Per-game VR fixes"),parent),profile(RMGVRSettings::ProfileSection(md5)) {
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
        if(md5=="A722F8161FF489943191330BF8416496") {
            addNote(tr("Automatic world culling reduction"));
            addNote(tr("In Native VR, the portable build can keep more of the world visible outside the original camera view. No manual switch is needed."));
            layout->addStretch();
            return;
        }
        unsigned count=0;
        for(unsigned i=0;i<boxes.size();++i) {
            const auto& fix=RMGVRFixes::Fixes[i];
            if(!RMGVRFixes::Supported(fix,md5))continue;
            // Kazooie's terrain and object switches now share one control.
            if(fix.banjo){kazooie=true;continue;}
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
        if(!md5.empty()&&!count)addNote(tr("No game-specific VR fixes are registered for this ROM revision."));
        if(count) {
            addNote(tr("Restart the game in Native VR to apply changes. These settings are saved for this ROM revision and are disabled during netplay."));
        }
        if(boxes[2]&&boxes[3]) {
            connect(boxes[2],&QCheckBox::toggled,boxes[3],&QWidget::setEnabled);
        }
        layout->addStretch();
        Reload();
    }
    void Reload(bool defaults=false) {
        if(cullingMode) {
            const bool on=!defaults && CoreSettingsGetBoolValue(onKey,profile);
            const auto mode=RMGVRFixes::DK64Selection(on,on && CoreSettingsGetBoolValue(fixedKey,profile));
            cullingMode->setCurrentIndex(cullingMode->findData(static_cast<int>(mode)));
        }
        for(unsigned i=0;i<boxes.size();++i)if(boxes[i]) {
            const auto& fix=RMGVRFixes::Fixes[i];
            boxes[i]->setChecked(defaults?fix.enabledByDefault:CoreSettingsGetBoolValue(fix.setting,profile));
        }
        if(boxes[2]&&boxes[3])boxes[3]->setEnabled(boxes[2]->isChecked());
    }
    void SaveForGame(const std::string& md5) {
        if(!md5.empty() && profile==RMGVRSettings::ProfileSection(md5)) Save();
    }
    void Save() {
        if(cullingMode) {
            using Mode=RMGVRFixes::DK64Mode;
            const auto mode=static_cast<Mode>(cullingMode->currentData().toInt());
            CoreSettingsSetValue(onKey,profile,mode!=Mode::Disabled);
            CoreSettingsSetValue(fixedKey,profile,mode==Mode::Enabled);
            if(kazooie)CoreSettingsSetValue(SettingsID::GUI_XR_FixWorldVisibility,profile,mode!=Mode::Disabled);
        }
        for(unsigned i=0;i<boxes.size();++i)if(boxes[i])
            CoreSettingsSetValue(RMGVRFixes::Fixes[i].setting,profile,boxes[i]->isChecked());
    }
};
}
