#pragma once
#include <QCheckBox>
#include <QGroupBox>
#include <QLabel>
#include <QVBoxLayout>
#include <RMG-Core/Settings.hpp>
#include <RMG-Core/VRFixes.hpp>
#include <RMG-Core/VRSettings.hpp>

namespace UserInterface::Widget {
class VRFixesWidget : public QGroupBox {
    std::string profile;
    std::array<QCheckBox*,RMGVRFixes::Fixes.size()> boxes{};
public:
    VRFixesWidget(const std::string& md5, const QString& game, QWidget* parent=nullptr)
        : QGroupBox(tr("VR Fixes - game profile"),parent),profile(RMGVRSettings::ProfileSection(md5)) {
        setObjectName("vrFixesGroup");
        auto* layout=new QVBoxLayout(this);
        auto* name=new QLabel(md5.empty()?tr("Select a game using Edit Game Settings, or open a game first."):game,this);
        name->setWordWrap(true);layout->addWidget(name);
        unsigned count=0;
        for(unsigned i=0;i<boxes.size();++i) {
            const auto& fix=RMGVRFixes::Fixes[i];
            if(!RMGVRFixes::Supported(fix,md5))continue;
            auto* box=new QCheckBox(tr(fix.title),this);
            box->setObjectName(QString::fromLatin1(fix.environment));
            box->setToolTip(tr(fix.description));boxes[i]=box;layout->addWidget(box);++count;
        }
        if(!md5.empty()&&!count)layout->addWidget(new QLabel(tr("No game-specific VR fixes are registered for this ROM revision."),this));
        if(count) {
            auto* note=new QLabel(tr("Saved for this ROM revision. Changes apply when you restart the game. Game adapters are disabled during netplay. General VR rendering stays active."),this);
            note->setWordWrap(true);layout->addWidget(note);
        }
        if(boxes[2]&&boxes[3]) {
            connect(boxes[2],&QCheckBox::toggled,boxes[3],&QWidget::setEnabled);
        }
        Reload();
    }
    void Reload(bool defaults=false) {
        for(unsigned i=0;i<boxes.size();++i)if(boxes[i]) {
            const auto& fix=RMGVRFixes::Fixes[i];
            boxes[i]->setChecked(defaults?fix.enabledByDefault:CoreSettingsGetBoolValue(fix.setting,profile));
        }
        if(boxes[2]&&boxes[3])boxes[3]->setEnabled(boxes[2]->isChecked());
    }
    void Save() {
        for(unsigned i=0;i<boxes.size();++i)if(boxes[i])
            CoreSettingsSetValue(RMGVRFixes::Fixes[i].setting,profile,boxes[i]->isChecked());
    }
};
}
