#pragma once
#include "XR/QuestBindingStorage.hpp"
#include <QGroupBox>
#include <QCheckBox>
#include <QFormLayout>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QSignalBlocker>
#include <QMessageBox>

class QuestBindingsWidget:public QGroupBox {
    std::uint64_t initialLive=XR::quest::liveBindings.load();
    std::string game;XR::quest::Bindings custom;
    QCheckBox*useGame=nullptr;QPushButton*reset=nullptr;QLabel*note=nullptr;
    std::array<QComboBox*,12> boxes{};
public:
    explicit QuestBindingsWidget(QWidget*parent):QGroupBox(tr("Customize game controls (global)"),parent){
        setObjectName("xrQuestBindings");auto*form=new QFormLayout(this);
        useGame=new QCheckBox(tr("Use custom Quest controls for this game"),this);useGame->setObjectName("questUseGameBindings");useGame->hide();form->addRow(useGame);
        connect(useGame,&QCheckBox::toggled,this,[this](bool on){if(!on)custom=Current();Set(on?custom:XR::quest::LoadBindings());EnableEditors();Preview();});
        const char*names[]={"A button","B button","X button","Y button","Left menu","Right stick click","Left trigger","Right trigger","Left grip","Right grip","Left stick","Right stick"};
        const QStringList targets={tr("Unassigned"),tr("D-pad right"),tr("D-pad left"),tr("D-pad down"),tr("D-pad up"),tr("Start"),tr("Z"),tr("B"),tr("A"),tr("C-right"),tr("C-left"),tr("C-down"),tr("C-up"),tr("R"),tr("L")};
        for(unsigned i=0;i<boxes.size();++i){auto*box=new QComboBox(this);boxes[i]=box;box->setObjectName(QString("questBinding%1").arg(i));
            box->addItems(i<10?targets:QStringList{tr("Analog stick"),tr("C buttons"),tr("D-pad"),tr("Unassigned")});form->addRow(tr(names[i]),box);
            connect(box,qOverload<int>(&QComboBox::currentIndexChanged),this,[this]{Preview();});
        }
        Set(XR::quest::LoadBindings());
        reset=new QPushButton(tr("Reset controller bindings"),this);reset->setObjectName("questBindingsReset");form->addRow(reset);connect(reset,&QPushButton::clicked,this,[this]{Set({});Preview();});
        note=new QLabel(tr("Live preview. OK saves global controls; games with custom controls keep their own bindings. Cancel restores. Left-stick click gestures and scene-edit controls stay fixed. Release all controls after changing a binding. If both sticks use Analog, their movement is combined."),this);note->setWordWrap(true);form->addRow(note);
    }
    ~QuestBindingsWidget(){XR::quest::liveBindings.store(initialLive);}
    XR::quest::Bindings Current()const{XR::quest::Bindings b;for(unsigned i=0;i<10;++i)b.buttons[i]=boxes[i]->currentIndex();b.left=boxes[10]->currentIndex();b.right=boxes[11]->currentIndex();return b;}
    void Set(const XR::quest::Bindings&b){for(unsigned i=0;i<boxes.size();++i){QSignalBlocker block(boxes[i]);boxes[i]->setCurrentIndex(i<10?b.buttons[i]:i==10?b.left:b.right);}}
    void EnableEditors(){const bool on=game.empty()||useGame->isChecked();for(auto*box:boxes)box->setEnabled(on);reset->setEnabled(on);}
    void SetGameScope(const std::string&id){
        game=id;custom=XR::quest::LoadGameBindings(game);
        {QSignalBlocker block(useGame);useGame->setChecked(XR::quest::HasGameBindings(game));}
        useGame->setVisible(!game.empty());setTitle(game.empty()?tr("Customize game controls (global)"):tr("Quest controls - game profile"));
        Set(!game.empty()&&useGame->isChecked()?custom:XR::quest::LoadBindings());EnableEditors();
        note->setText(game.empty()?tr("Live preview. OK saves global controls. Games with custom controls keep their own bindings. Cancel restores."):tr("Enable custom controls to edit this game's profile. Otherwise this game follows global controls automatically. OK or Save to per-game settings saves; Cancel restores. Scene-edit and left-click shortcuts stay fixed."));
    }
    void Preview(){
        const auto active=XR::quest::ActiveBindingGame();
        if(!game.empty()){if(active==game)XR::quest::liveBindings.store((useGame->isChecked()?Current():XR::quest::LoadBindings()).Pack());}
        else XR::quest::liveBindings.store((XR::quest::HasGameBindings(active)?XR::quest::EffectiveBindings(active):Current()).Pack());
    }
    bool Saved(bool ok){
        if(!ok){QMessageBox::warning(this,tr("Controller settings"),tr("Could not save controller bindings. Check that the configuration folder is writable."));return false;}
        XR::quest::ApplySavedBindings();initialLive=XR::quest::liveBindings.load();return true;
    }
    bool Commit(){return Saved(game.empty()?XR::quest::SaveBindings(Current()):XR::quest::SaveGameBindings(game,useGame->isChecked()?Current():custom,useGame->isChecked()));}
    bool SaveForGame(const std::string&id){
        if(id.empty())return false;
        return Saved(XR::quest::SaveGameBindings(id,game==id&&!useGame->isChecked()?custom:Current(),game!=id||useGame->isChecked()));
    }
};
