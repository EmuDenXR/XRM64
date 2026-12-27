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
    QComboBox* dk64Mode=nullptr;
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
            if(fix.setting==SettingsID::GUI_XR_FixDK64Visibility) {
                using Mode=RMGVRFixes::DK64Mode;
                auto* title=new QLabel(tr(fix.title),this);
                layout->addWidget(title);
                dk64Mode=new QComboBox(this);
                dk64Mode->setObjectName(QString::fromLatin1(fix.environment));
                dk64Mode->setAccessibleName(title->text());
                title->setBuddy(dk64Mode);
                auto option=[this](Mode value,const QString& text,const QString& help) {
                    dk64Mode->addItem(text,static_cast<int>(value));
                    dk64Mode->setItemData(dk64Mode->count()-1,help,Qt::ToolTipRole);
                };
                option(Mode::Enabled,tr("Enabled"),tr("Show more loaded objects without the adaptive limit. Busy scenes may run slower."));
                option(Mode::Adaptive,tr("Adaptive (recommended)"),tr("Show more loaded objects and limit extra draws in busy scenes."));
                option(Mode::Disabled,tr("Disabled"),tr("Use the game's original visibility rules."));
                layout->addWidget(dk64Mode);
                auto* help=new QLabel(this);
                help->setObjectName("dk64CullingDescription");
                help->setWordWrap(true);
                layout->addWidget(help);
                auto updateHelp=[this,help] {
                    const QString text=dk64Mode->currentData(Qt::ToolTipRole).toString();
                    help->setText(text);
                    dk64Mode->setToolTip(text);
                    dk64Mode->setAccessibleDescription(text);
                };
                connect(dk64Mode,&QComboBox::currentIndexChanged,this,updateHelp);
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
        if(dk64Mode) {
            const bool on=!defaults && CoreSettingsGetBoolValue(SettingsID::GUI_XR_FixDK64Visibility,profile);
            const auto mode=RMGVRFixes::DK64Selection(on,on && CoreSettingsGetBoolValue(SettingsID::GUI_XR_FixDK64NoBudget,profile));
            dk64Mode->setCurrentIndex(dk64Mode->findData(static_cast<int>(mode)));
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
        if(dk64Mode) {
            using Mode=RMGVRFixes::DK64Mode;
            const auto mode=static_cast<Mode>(dk64Mode->currentData().toInt());
            CoreSettingsSetValue(SettingsID::GUI_XR_FixDK64Visibility,profile,mode!=Mode::Disabled);
            CoreSettingsSetValue(SettingsID::GUI_XR_FixDK64NoBudget,profile,mode==Mode::Enabled);
        }
        for(unsigned i=0;i<boxes.size();++i)if(boxes[i])
            CoreSettingsSetValue(RMGVRFixes::Fixes[i].setting,profile,boxes[i]->isChecked());
    }
};
}
