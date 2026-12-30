#pragma once
#include "3rdParty/mupen64plus-video-GLideN64/src/RMGXRHunterProfile.h"
#include "../VRNumericControls.hpp"
#include <QCheckBox>
#include <QComboBox>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QGroupBox>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QMap>
#include <QPushButton>
#include <QSaveFile>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <functional>
#include <optional>
#include <sstream>
namespace UserInterface::Dialog {
class HunterProfileEditor final : public QWidget {
    using Profile=rmgxr::hunter_profile::Profile;
    using Rule=rmgxr::hunter_profile::Rule;
public:
    std::function<bool(const Profile&,bool)> previewActive;
    std::function<void()> changed;
    std::function<void(bool)> previewChanged;
    explicit HunterProfileEditor(QString directory,QWidget*parent=nullptr):QWidget(parent),directory(std::move(directory)){
        setObjectName("hunterProfileEditor");auto*layout=new QVBoxLayout(this);
        help=new QLabel(tr("Saved fixes for each game. Both tabs share your edits. Save keeps them; Undo restores the last save."),this);help->setWordWrap(true);layout->addWidget(help);
        auto*row=new QHBoxLayout;files=new QComboBox(this);files->setObjectName("hunterProfileFiles");row->addWidget(new QLabel(tr("Game profile:"),this));row->addWidget(files,1);
        gameLabel=new QLabel(this);gameLabel->setObjectName("hunterProfileGame");gameLabel->setTextFormat(Qt::PlainText);row->addWidget(gameLabel,1);gameLabel->hide();
        refresh=new QPushButton(tr("Reload game list"),this);refresh->setObjectName("hunterProfileRefresh");row->addWidget(refresh);auto*details=new QCheckBox(tr("Advanced"),this);details->setObjectName("hunterProfileDetails");row->addWidget(details);layout->addLayout(row);
        preview=new QCheckBox(tr("Preview changes"),this);preview->setObjectName("hunterProfilePreview");layout->addWidget(preview);
        enabled=new QCheckBox(tr("Apply these rules automatically when this game starts"),this);enabled->setObjectName("hunterProfileEnabled");layout->addWidget(enabled);
        table=new QTableWidget(this);table->setObjectName("hunterProfileRules");table->setColumnCount(7);table->setHorizontalHeaderLabels({tr("On"),tr("Name / notes"),tr("Match"),tr("Rule ID"),tr("Action"),tr("Size (x)"),tr("Depth (m)")});
        table->setColumnHidden(3,true);table->setColumnHidden(5,true);table->setColumnHidden(6,true);table->setAlternatingRowColors(true);table->setSelectionBehavior(QAbstractItemView::SelectRows);table->setSelectionMode(QAbstractItemView::SingleSelection);table->horizontalHeader()->setSectionResizeMode(1,QHeaderView::Stretch);table->horizontalHeader()->setSectionResizeMode(3,QHeaderView::ResizeToContents);layout->addWidget(table,1);
        auto*group=new QGroupBox(tr("Adjust selected rule"),this);auto*grid=new QGridLayout(group);
        action=new QComboBox(group);action->setObjectName("hunterProfileAction");actions(action);grid->addWidget(new QLabel(tr("Action"),group),0,0);grid->addWidget(action,0,1,1,2);
        sizeSlider=new QSlider(Qt::Horizontal,group);sizeSlider->setObjectName("hunterProfileSizeSlider");sizeSlider->setRange(1,1000);sizeSlider->setValue(100);sizeValue=new QDoubleSpinBox(group);sizeValue->setObjectName("hunterProfileSizeValue");grid->addWidget(new QLabel(tr("Size"),group),1,0);grid->addWidget(sizeSlider,1,1);grid->addWidget(sizeValue,1,2);
        depthSlider=new QSlider(Qt::Horizontal,group);depthSlider->setObjectName("hunterProfileDepthSlider");depthSlider->setRange(5,10000);depthSlider->setValue(150);depthValue=new QDoubleSpinBox(group);depthValue->setObjectName("hunterProfileDepthValue");grid->addWidget(new QLabel(tr("Depth"),group),2,0);grid->addWidget(depthSlider,2,1);grid->addWidget(depthValue,2,2);
        VRNumericControls::Bind(this,sizeSlider,sizeValue,100,2,tr(" x"));sizeSlider->setSingleStep(1);sizeSlider->setPageStep(1);sizeValue->setSingleStep(.01);VRNumericControls::Bind(this,depthSlider,depthValue,100,2,tr(" m"));
        VRNumericControls::ResetButton(this,sizeSlider,100);VRNumericControls::ResetButton(this,depthSlider,150);
        offsetXValue=new QDoubleSpinBox(group);
        offsetYValue=new QDoubleSpinBox(group);
        offsetXSlider=VRNumericControls::AddHunterOffset(this,grid,3,tr("Horizontal offset (right +)"),QStringLiteral("hunterProfileOffsetXSlider"),offsetXValue);
        offsetYSlider=VRNumericControls::AddHunterOffset(this,grid,4,tr("Vertical offset (up +)"),QStringLiteral("hunterProfileOffsetYSlider"),offsetYValue);
        hint=new QLabel(group);hint->setWordWrap(true);grid->addWidget(hint,5,0,1,3);layout->addWidget(group);
        auto*buttons=new QHBoxLayout;add=new QPushButton(tr("Add selected item"),this);add->setObjectName("hunterProfileAdd");remove=new QPushButton(tr("Remove selected rule"),this);remove->setObjectName("hunterProfileRemove");save=new QPushButton(tr("Save for this game"),this);save->setObjectName("hunterProfileSave");auto*reload=new QPushButton(tr("Undo unsaved changes"),this);reload->setObjectName("hunterProfileReload");auto*importButton=new QPushButton(tr("Import..."),this);auto*exportButton=new QPushButton(tr("Export..."),this);
        for(auto*b:{add,remove})buttons->addWidget(b);buttons->addStretch();buttons->addWidget(reload);buttons->addWidget(save);layout->addLayout(buttons);
        auto*advancedRow=new QWidget(this);auto*advancedLayout=new QHBoxLayout(advancedRow);advancedLayout->setContentsMargins(0,0,0,0);advancedLayout->addWidget(importButton);advancedLayout->addWidget(exportButton);advancedLayout->addStretch();layout->addWidget(advancedRow);advancedRow->hide();
        status=new QLabel(this);status->setObjectName("hunterProfileStatus");status->setWordWrap(true);layout->addWidget(status);location=new QLabel(this);location->setWordWrap(true);location->setTextInteractionFlags(Qt::TextSelectableByMouse);layout->addWidget(location);location->hide();
        connect(details,&QCheckBox::toggled,this,[this,advancedRow](bool on){table->setColumnHidden(3,!on);advancedRow->setVisible(on);location->setVisible(on);});
        connect(table,&QTableWidget::itemChanged,this,[this]{markDirty();});connect(table,&QTableWidget::itemSelectionChanged,this,[this]{syncSelected();});connect(enabled,&QCheckBox::toggled,this,[this]{markDirty();});
        connect(preview,&QCheckBox::toggled,this,[this](bool on){if(!changing&&previewChanged)previewChanged(on);});
        connect(files,&QComboBox::currentIndexChanged,this,[this](int){if(changing)return;if(!discardAllowed()){const QSignalBlocker blocker(files);files->setCurrentIndex(files->findData(editingPath));return;}load(files->currentData().toString(),true);});
        connect(refresh,&QPushButton::clicked,this,[this]{if(discardAllowed()){const bool restore=dirty;refreshFiles();if(restore)publish(false);}});connect(add,&QPushButton::clicked,this,[this]{addSelected();});
        connect(remove,&QPushButton::clicked,this,[this]{const int r=table->currentRow();if(r<0)return;Profile p;if(!collect(p))return;profile=std::move(p);profile.rules.erase(profile.rules.begin()+r);render();markDirty();});
        connect(reload,&QPushButton::clicked,this,[this]{discardEdits();});connect(save,&QPushButton::clicked,this,[this]{saveEditor();});
        connect(action,&QComboBox::currentIndexChanged,this,[this](int){if(syncing||changing)return;const int r=table->currentRow();if(r>=0)qobject_cast<QComboBox*>(table->cellWidget(r,4))->setCurrentIndex(qobject_cast<QComboBox*>(table->cellWidget(r,4))->findData(action->currentData()));});
        connect(sizeSlider,&QSlider::valueChanged,this,[this](int v){setSelectedNumber(5,v/100.);});connect(depthSlider,&QSlider::valueChanged,this,[this](int v){setSelectedNumber(6,v/100.);});
        connect(sizeValue,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[this](double v){setSelectedNumber(5,v);});connect(depthValue,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[this](double v){setSelectedNumber(6,v);});
        connect(offsetXSlider,&QSlider::valueChanged,this,[this](int v){setSelectedOffset(&Rule::offsetX,v/100.f);});
        connect(offsetYSlider,&QSlider::valueChanged,this,[this](int v){setSelectedOffset(&Rule::offsetY,v/100.f);});
        connect(importButton,&QPushButton::clicked,this,[this]{const auto path=QFileDialog::getOpenFileName(this,tr("Import Hunter profile"),{},tr("Hunter profiles (*.csv)"));if(path.isEmpty()||!discardAllowed())return;Profile p;if(read(path,p)){profile=std::move(p);render();markDirty();}});
        connect(exportButton,&QPushButton::clicked,this,[this]{Profile p;if(!collect(p))return;const auto path=QFileDialog::getSaveFileName(this,tr("Export Hunter profile"),QFileInfo(editingPath).fileName(),tr("Hunter profiles (*.csv)"));if(!path.isEmpty())write(path,p);});
        // The settings dialog determines the scope after constructing its
        // pages. Do not load the first file in the directory in the meantime.
    }
    void setGameScope(const std::string& romTitle){
        const auto key=rmgxr::hunter_profile::ProfileStem(romTitle.data(),romTitle.size());
        scopedKey=QString::fromStdString(key);
        files->setEnabled(false);
        files->hide();
        gameLabel->setText(key.empty()?tr("Unavailable"):QString::fromStdString(romTitle).trimmed());
        gameLabel->show();
        help->hide();
        refresh->setText(tr("Reload profile"));
        refreshFiles();
    }
    void ensureLoaded(){
        if(!initialized)refreshFiles();
    }
    bool scoped()const{return scopedKey.has_value();}
    bool acceptsProfile(const QString& path)const{
        return !scoped() || (!scopedKey->isEmpty()&&normalPath(path)==gamePath());
    }
    void session(const QString&name,const QString&path,bool active,unsigned revision,bool=false){
        if(!acceptsProfile(path)){deactivate();return;}
        const auto normalized=normalPath(path);const bool gameChanged=normalized!=activePath;
        activePath=normalized;activeGame=name;sessionActive=active;lastRevision=revision;
        if(gameChanged)selectedKey=0;
        if(gameChanged&&sessionActive)followRunningGame();
        updateButtons();
    }
    // Find & adjust always follows the running game. Keep other unsaved drafts
    // in memory, keyed by their own file and original conflict-detection hash.
    bool followRunningGame(){
        if(!sessionActive||activePath.isEmpty())return false;
        if(editingActiveGame())return true;
        if(dirty){Profile p;if(!collect(p))return false;parked.insert(editingPath,Draft{std::move(p),baselineHash});}
        dirty=false;
        load(activePath,false);
        if(editingActiveGame()&&dirty)publish(true);
        refreshFileChoices();
        return editingActiveGame();
    }
    void selection(unsigned scope,std::uint64_t key,QString label){selectedScope=scope;selectedKey=key;selectedLabel=std::move(label);updateButtons();}
    bool editingActiveGame()const{return !editingPath.isEmpty()&&editingPath==activePath;}
    QString gameName()const{return activeGame;}
    bool automaticEnabled()const{return profile.enabled;}
    void setAutomatic(bool on){if(editingActiveGame())enabled->setChecked(on);}
    void setPreview(bool on){const QSignalBlocker blocked(preview);preview->setChecked(on);}
    bool currentRule(Rule&rule)const{
        if(!editingActiveGame())return false;rule={};rule.scope=selectedScope;rule.key=selectedKey;
        for(const auto&r:profile.rules)if(r.scope==selectedScope&&r.key==selectedKey){rule=r;break;}return true;
    }
    void editCurrent(const Rule& edits){
        if(!editingActiveGame()||!selectedKey)return;Profile p;if(!collect(p))return;
        auto found=std::find_if(p.rules.begin(),p.rules.end(),[this](const Rule&r){return r.scope==selectedScope&&r.key==selectedKey;});
        const bool existed=found!=p.rules.end();
        if(found==p.rules.end()){Rule r;r.scope=selectedScope;r.key=selectedKey;r.label=selectedLabel.toUtf8().toStdString();p.rules.push_back(std::move(r));found=std::prev(p.rules.end());}
        if(existed&&found->mode==edits.mode&&found->scale==edits.scale&&found->distance==edits.distance&&
           found->offsetX==edits.offsetX&&found->offsetY==edits.offsetY&&found->enabled)return;
        found->mode=edits.mode;found->scale=edits.scale;found->distance=edits.distance;
        found->offsetX=edits.offsetX;found->offsetY=edits.offsetY;found->enabled=true;const int row=int(found-p.rules.begin());profile=std::move(p);render(row);markDirty();
    }
    bool hasCurrentOverride()const{if(!editingActiveGame())return false;for(const auto&r:profile.rules)if(r.scope==selectedScope&&r.key==selectedKey)return true;return false;}
    void removeCurrent(){if(!editingActiveGame())return;Profile p;if(!collect(p))return;p.rules.erase(std::remove_if(p.rules.begin(),p.rules.end(),[this](const Rule&r){return r.scope==selectedScope&&r.key==selectedKey;}),p.rules.end());profile=std::move(p);render();markDirty();}
    void restoreNormal(){if(!editingActiveGame())return;profile={};render();markDirty();}
    QString ruleLabel(unsigned scope,std::uint64_t key)const{if(!editingActiveGame())return {};for(const auto&r:profile.rules)if(r.scope==scope&&r.key==key)return QString::fromUtf8(r.label.c_str());return {};}
    void deactivate(){sessionActive=false;selectedKey=0;activePath.clear();activeGame.clear();setPreview(false);updateButtons();}
    bool hasUnsavedEdits()const{return dirty;}
    bool hasAnyUnsavedEdits()const{return dirty||!parked.isEmpty();}
    void discardAllEdits(){parked.clear();discardEdits();}
    void discardEdits(){parked.remove(editingPath);load(editingPath,true);}
    void saveEditor(){
        Profile p;if(editingPath.isEmpty()||!collect(p))return;
        if(fileHash(editingPath)!=baselineHash){status->setText(tr("This file changed outside this editor. Save stopped to protect it. Reload before saving."));return;}
        if(!write(editingPath,p))return;profile=std::move(p);dirty=false;baselineHash=fileHash(editingPath);status->setText(tr("Saved. Both tabs use this profile; previous file backed up."));publish(false);updateButtons();if(changed)changed();
    }
private:
    bool initialized=false;
    std::optional<QString> scopedKey;
    QPushButton* refresh=nullptr;
    QLabel *help=nullptr,*gameLabel=nullptr;
    QString gamePath()const{
        if(!scoped()||scopedKey->isEmpty())return {};
        return normalPath(QDir(directory).absoluteFilePath(*scopedKey+QStringLiteral(".rmgxr-hunter.csv")));
    }
    static QString normalPath(const QString& p){
        // The portable renderer can report Data/... while the picker uses
        // an absolute path. A first-time profile need not exist yet.
        if(p.isEmpty())return {};
        return QDir::cleanPath(QFileInfo(QDir::fromNativeSeparators(p)).absoluteFilePath());
    }
    static QByteArray fileHash(const QString&path){QFile f(path);if(!f.exists())return {};if(!f.open(QIODevice::ReadOnly))return "unreadable";return QCryptographicHash::hash(f.readAll(),QCryptographicHash::Sha256);}
    static void actions(QComboBox*c){c->addItem(QObject::tr("Automatic (default)"),0);c->addItem(QObject::tr("Hide"),6);c->addItem(QObject::tr("HUD / interface"),8);c->addItem(QObject::tr("World / 3D object"),9);c->addItem(QObject::tr("Background"),10);}
    QString directory,activePath,activeGame,editingPath,selectedLabel;QByteArray baselineHash;bool sessionActive=false,changing=false,syncing=false,dirty=false;unsigned lastRevision=~0U,selectedScope=0;std::uint64_t selectedKey=0;
    struct Draft{Profile profile;QByteArray baseline;};QMap<QString,Draft> parked;
    Profile profile;QComboBox*files=nullptr,*action=nullptr;QCheckBox*enabled=nullptr,*preview=nullptr;QTableWidget*table=nullptr;QPushButton*add=nullptr,*remove=nullptr,*save=nullptr;QLabel*status=nullptr,*location=nullptr,*hint=nullptr;QSlider*sizeSlider=nullptr,*depthSlider=nullptr;QDoubleSpinBox*sizeValue=nullptr,*depthValue=nullptr;
    QSlider*offsetXSlider=nullptr,*offsetYSlider=nullptr;
    QDoubleSpinBox*offsetXValue=nullptr,*offsetYValue=nullptr;
    void setSelectedOffset(float Rule::*field,float value){
        const int row=table->currentRow();
        if(changing||syncing||row<0||row>=int(profile.rules.size()))return;
        profile.rules[size_t(row)].*field=value;
        markDirty();
    }
    bool discardAllowed(){return !dirty||QMessageBox::question(this,tr("Unsaved profile edits"),tr("Discard the shared unsaved draft?"),QMessageBox::Discard|QMessageBox::Cancel,QMessageBox::Cancel)==QMessageBox::Discard;}
    void publish(bool unsaved){if(sessionActive&&editingActiveGame()&&previewActive&&!previewActive(profile,unsaved))status->setText(tr("Draft kept, but live preview is unavailable. Save still works; restart the game to apply."));}
    void markDirty(){if(changing||syncing)return;dirty=true;Profile p;if(!collect(p))return;profile=std::move(p);syncSelected();status->setText(tr("Unsaved changes. Save to keep them or undo to restore the saved rules."));publish(true);updateButtons();if(changed)changed();}
    // Called from both session and selection polling. Sync the numeric
    // editors only on row, draft or document changes, never on a timer.
    void updateButtons(){add->setEnabled(sessionActive&&selectedKey&&editingActiveGame());remove->setEnabled(table->rowCount()>0);save->setEnabled(dirty&&!editingPath.isEmpty());enabled->setEnabled(!editingPath.isEmpty());preview->setEnabled(sessionActive&&editingActiveGame());table->setEnabled(!editingPath.isEmpty());}
    void setSelectedNumber(int column,double v){if(changing||syncing)return;const int row=table->currentRow();if(row>=0)qobject_cast<QDoubleSpinBox*>(table->cellWidget(row,column))->setValue(v);}
    void syncSelected(){
        if(changing||syncing)return;syncing=true;const int row=table->currentRow();const bool valid=row>=0&&row<table->rowCount();action->setEnabled(valid);
        unsigned mode=0;if(valid){mode=qobject_cast<QComboBox*>(table->cellWidget(row,4))->currentData().toUInt();const QSignalBlocker a(action),b(sizeSlider),c(depthSlider),d(sizeValue),e(depthValue);action->setCurrentIndex(action->findData(mode));const double scale=qobject_cast<QDoubleSpinBox*>(table->cellWidget(row,5))->value(),depth=qobject_cast<QDoubleSpinBox*>(table->cellWidget(row,6))->value();sizeSlider->setValue(std::lround(scale*100));depthSlider->setValue(std::lround(depth*100));sizeValue->setValue(scale);depthValue->setValue(depth);}
        const Rule rule=valid?profile.rules[size_t(row)]:Rule{};
        offsetXSlider->setValue(std::lround(rule.offsetX*100));
        offsetYSlider->setValue(std::lround(rule.offsetY*100));
        const bool manual=valid&&mode>=8&&mode<=10;
        offsetXSlider->setEnabled(manual);offsetYSlider->setEnabled(manual);
        offsetXValue->setEnabled(manual);offsetYValue->setEnabled(manual);
        VRNumericControls::SyncReset(offsetXSlider);VRNumericControls::SyncReset(offsetYSlider);for(auto*w:{static_cast<QWidget*>(sizeSlider),static_cast<QWidget*>(depthSlider),static_cast<QWidget*>(sizeValue),static_cast<QWidget*>(depthValue)})w->setEnabled(manual);
        hint->setText(valid?tr("HUD is a fixed screen; Background stays behind geometry. World depth 1.50 m means zero extra offset. A Shader group rule may also match room/background images: prefer Material or Draw element for a narrow edit."):tr("Select a rule to change its class and placement."));VRNumericControls::SyncReset(sizeSlider);VRNumericControls::SyncReset(depthSlider);syncing=false;
    }
    void refreshFileChoices(){
        initialized=true;
        const QSignalBlocker blocked(files);
        files->clear();
        if(scoped()){
            if(!scopedKey->isEmpty())files->addItem(*scopedKey,gamePath());
            return;
        }
        const QDir dir(directory);for(const auto&name:dir.entryList({"*.rmgxr-hunter.csv"},QDir::Files,QDir::Name))files->addItem(name.left(name.size()-QStringLiteral(".rmgxr-hunter.csv").size()),normalPath(dir.absoluteFilePath(name)));
        for(auto it=parked.cbegin();it!=parked.cend();++it)if(files->findData(it.key())<0)files->addItem(QFileInfo(it.key()).completeBaseName()+tr(" (unsaved)"),it.key());
        if(!activePath.isEmpty()&&files->findData(activePath)<0)files->addItem(activeGame,activePath);
        files->setCurrentIndex(files->findData(editingPath));
    }
    void refreshFiles(){
        refreshFileChoices();int index=files->findData(editingPath);if(index<0)index=files->findData(activePath);if(index<0&&files->count())index=0;
        {const QSignalBlocker blocked(files);files->setCurrentIndex(index);}
        load(index>=0?files->itemData(index).toString():QString(),false);
    }
    bool read(const QString&path,Profile&result){QFile f(path);if(!f.open(QIODevice::ReadOnly)){status->setText(tr("Could not read profile: %1").arg(f.errorString()));return false;}if(f.size()>4*1024*1024){status->setText(tr("Profile is too large."));return false;}std::istringstream input(f.readAll().toStdString());std::string reason;if(!rmgxr::hunter_profile::Read(input,result,reason)){status->setText(tr("Draft preserved: %1").arg(QString::fromStdString(reason)));return false;}return true;}
    void load(QString path,bool apply){
        if(scoped()&&normalPath(path)!=gamePath())return;
        path=normalPath(path);Profile p;const auto savedDraft=parked.constFind(path);const bool restore=savedDraft!=parked.cend();if(restore)p=savedDraft->profile;
        if(!restore&&!path.isEmpty()&&QFileInfo::exists(path)&&!read(path,p)){const QSignalBlocker blocked(files);files->setCurrentIndex(files->findData(editingPath));return;}
        // Discarding the active draft while selecting an offline file also restores its saved live state.
        if(dirty&&editingActiveGame()&&path!=editingPath){Profile old;if(!QFileInfo::exists(editingPath)||read(editingPath,old)){const auto keep=profile;profile=std::move(old);publish(false);profile=keep;}}
        editingPath=path;profile=std::move(p);dirty=restore;baselineHash=restore?savedDraft->baseline:fileHash(path);parked.remove(path);location->setText(path);render();
        if(restore)status->setText(tr("Unsaved draft restored for this game. Save is explicit."));
        else if(scoped()&&path.isEmpty())status->setText(tr("No game profile is available for this ROM."));
        else if(scoped()&&!QFileInfo::exists(path))status->setText(tr("No saved rules for this game. Use Find & adjust while playing to add rules."));
        else if(scoped())status->setText(tr("Only this game's rules are shown. Save to keep your edits."));
        else status->setText(path.isEmpty()?tr("Start a game or select a saved profile."):tr("Shared draft loaded. Changes preview live; Save is explicit."));
        updateButtons();if(apply)publish(dirty);if(changed)changed();
    }
    void render(int selected=-1){
        changing=true;for(int row=0;row<table->rowCount();++row)for(int col:{2,4,5,6})if(auto*w=table->cellWidget(row,col))w->hide();const QSignalBlocker blocked(table),check(enabled);enabled->setChecked(profile.enabled);table->setRowCount(int(profile.rules.size()));
        for(int row=0;row<int(profile.rules.size());++row){const auto&r=profile.rules[size_t(row)];auto*on=new QTableWidgetItem;on->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable|Qt::ItemIsUserCheckable);on->setCheckState(r.enabled?Qt::Checked:Qt::Unchecked);table->setItem(row,0,on);table->setItem(row,1,new QTableWidgetItem(QString::fromUtf8(r.label.c_str())));
            auto*scope=new QComboBox(table);scope->addItems({tr("Shader group"),tr("Material"),tr("Draw element")});scope->setCurrentIndex(int(r.scope));table->setCellWidget(row,2,scope);connect(scope,&QComboBox::currentIndexChanged,this,[this]{markDirty();});table->setItem(row,3,new QTableWidgetItem(QStringLiteral("%1").arg(qulonglong(r.key),16,16,QLatin1Char('0'))));
            auto*mode=new QComboBox(table);actions(mode);if(mode->findData(r.mode)<0){mode->addItem(tr("Legacy setting (inactive)"),r.mode);mode->setEnabled(false);}mode->setCurrentIndex(mode->findData(r.mode));table->setCellWidget(row,4,mode);connect(mode,&QComboBox::currentIndexChanged,this,[this]{markDirty();});
            for(int col=5;col<=6;++col){auto*value=new QDoubleSpinBox(table);value->setDecimals(2);value->setRange(col==5?.01:.05,col==5?10:100);value->setValue(col==5?r.scale:r.distance);value->setKeyboardTracking(false);value->setSingleStep(col==5?.01:1);table->setCellWidget(row,col,value);value->hide();connect(value,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[this]{markDirty();});}}
        table->setColumnWidth(0,45);table->setColumnWidth(2,150);table->setColumnWidth(3,175);table->setColumnWidth(4,175);if(!profile.rules.empty())table->selectRow(std::clamp(selected,0,int(profile.rules.size())-1));changing=false;syncSelected();updateButtons();
    }
    bool collect(Profile&result){
        result=profile;result.enabled=enabled->isChecked();for(int row=0;row<table->rowCount();++row){auto&r=result.rules[size_t(row)];r.enabled=table->item(row,0)->checkState()==Qt::Checked;r.label=table->item(row,1)->text().toUtf8().toStdString();r.scope=unsigned(qobject_cast<QComboBox*>(table->cellWidget(row,2))->currentIndex());bool ok=false;r.key=table->item(row,3)->text().toULongLong(&ok,16);r.mode=qobject_cast<QComboBox*>(table->cellWidget(row,4))->currentData().toUInt();r.scale=qobject_cast<QDoubleSpinBox*>(table->cellWidget(row,5))->value();r.distance=qobject_cast<QDoubleSpinBox*>(table->cellWidget(row,6))->value();if(!ok||!rmgxr::hunter_profile::Valid(r)){status->setText(tr("Invalid rule %1. Use a nonzero hexadecimal ID and a name of at most 256 UTF-8 bytes.").arg(row+1));return false;}}
        std::ostringstream out;if(!rmgxr::hunter_profile::Write(out,result)){status->setText(tr("Duplicate or invalid rule IDs. Draft kept; preview/save stopped."));return false;}return true;
    }
    bool write(const QString&path,const Profile&p){
        std::ostringstream out;if(!rmgxr::hunter_profile::Write(out,p))return false;if(!QDir().mkpath(QFileInfo(path).absolutePath())){status->setText(tr("Cannot create profile folder."));return false;}
        if(QFileInfo::exists(path)&&!QFile::copy(path,path+".bak-"+QDateTime::currentDateTimeUtc().toString("yyyyMMdd-HHmmss-zzz"))){status->setText(tr("Cannot create backup; existing file preserved."));return false;}
        QSaveFile f(path);const auto bytes=QByteArray::fromStdString(out.str());if(!f.open(QIODevice::WriteOnly)||f.write(bytes)!=bytes.size()||!f.commit()){status->setText(tr("Could not save: %1").arg(f.errorString()));return false;}return true;
    }
    void addSelected(){
        if(!editingActiveGame()||!selectedKey)return;Profile p;if(!collect(p))return;for(const auto&r:p.rules)if(r.scope==selectedScope&&r.key==selectedKey){status->setText(tr("This draw already has a rule. Select its row to edit it."));return;}
        Rule rule;rule.scope=selectedScope;rule.key=selectedKey;rule.mode=6;rule.label=selectedLabel.toUtf8().toStdString();p.rules.push_back(rule);profile=std::move(p);render(int(profile.rules.size())-1);markDirty();
    }
};
}
