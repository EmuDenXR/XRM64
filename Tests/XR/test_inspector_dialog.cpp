// Production Qt dialog and profile editor, mocked engine API; no game/headset claim.
#include <QKeyEvent>
#include <QApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QPushButton>
#include <QTableWidget>
#include <QTimer>
#include <QTemporaryDir>
#include <QLineEdit>
#include <QComboBox>
#include <QCheckBox>
#include <QLabel>
#include <QSlider>
#include <QToolButton>
#include <QTabWidget>
#include <QSplitter>
#include <QScrollArea>
#include <QFont>
#include "RMG/UserInterface/Dialog/XR/HunterProfileEditor.hpp"
#include "RMG/UserInterface/Dialog/XR/HunterControlDialog.hpp"
#include "RMG-Core/Directories.hpp"
#include "RMG-Core/Settings.hpp"
#include <cstring>
#include <iostream>
#include <stdexcept>
std::string profileDirectory;
std::filesystem::path CoreGetPluginDirectory(){return {};}
std::filesystem::path CoreGetUserDataDirectory(){return std::filesystem::path(QString::fromStdString(profileDirectory).toStdWString());}
std::string CoreSettingsGetStringValue(SettingsID){return {};}
namespace {
using Profile=rmgxr::hunter_profile::Profile;
unsigned stateReads=0,candidateReads=0,captures=0,disables=0,count=2000,generation=1,previewCalls=0,commits=0;
std::string activeGame="TEST_GAME";Profile engineDraft;bool enginePreview=true,engineDirty=false;std::uint64_t selectedKey=1;unsigned selectedScope=0;
int RMGXR_HUNTER_CALL stateFn(RMGXRHunterState*s){
 ++stateReads;*s={};s->structSize=sizeof(*s);s->apiVersion=RMGXR_HUNTER_API_VERSION;s->sessionActive=1;s->hunterEnabled=enginePreview;s->candidateCount=count;s->selectedKey=selectedKey;s->scope=selectedScope;s->profileRevision=generation;s->profileEnabled=engineDraft.enabled;s->profileRuleCount=unsigned(engineDraft.rules.size());s->profileDirty=engineDirty;s->scale=1;s->distance=1.5f;
 for(const auto&r:engineDraft.rules)if(r.key==selectedKey&&r.scope==selectedScope){s->selectedOverridePresent=1;s->selectedRenderMode=r.mode;s->scale=r.scale;s->distance=r.distance;}
 std::snprintf(s->gameName,sizeof(s->gameName),"%s",activeGame.c_str());const auto path=QDir::toNativeSeparators(QString::fromStdString(profileDirectory+"/RMG-XR/HunterProfiles/"+activeGame+".rmgxr-hunter.csv")).toUtf8();std::snprintf(s->profilePath,sizeof(s->profilePath),"%s",path.constData());return 1;
}
int RMGXR_HUNTER_CALL candidateFn(std::uint32_t i,RMGXRHunterCandidate*c){++candidateReads;if(i>=count)return 0;*c={};c->structSize=sizeof(*c);c->index=i;c->key=i+1;c->framesSeen=generation;std::strcpy(c->className,"HUD");std::strcpy(c->primitiveName,"texrect");std::strcpy(c->targetName,"main-sized");return 1;}
std::uint64_t selectionEffect=0;
int RMGXR_HUNTER_CALL commandFn(std::uint32_t command,std::uint64_t value){
 if(command==RMGXR_HUNTER_COMMAND_SET_PREVIEW_EFFECT)selectionEffect=value;
 if(command==RMGXR_HUNTER_COMMAND_CAPTURE_TRACE)++captures;if(command==RMGXR_HUNTER_COMMAND_SET_ENABLED){enginePreview=value!=0;if(!value)++disables;}if(command==RMGXR_HUNTER_COMMAND_SELECT_KEY)selectedKey=value;if(command==RMGXR_HUNTER_COMMAND_SET_SCOPE)selectedScope=unsigned(value);return 1;}
int RMGXR_HUNTER_CALL previewFn(const char*game,const char*csv,std::uint32_t bytes,std::uint32_t dirty){
 if(activeGame!=game)return 0;Profile p;std::string reason;std::istringstream in(std::string(csv,bytes));if(!rmgxr::hunter_profile::Read(in,p,reason))return 0;engineDraft=std::move(p);engineDirty=dirty!=0;++previewCalls;if(!dirty)++commits;++generation;return 1;
}
void require(bool ok,const char*message){if(!ok)throw std::runtime_error(message);}
QByteArray readFile(const QString&p){QFile f(p);require(f.open(QIODevice::ReadOnly),"read profile");return f.readAll();}
void pump(int ms){QEventLoop loop;QTimer::singleShot(ms,&loop,&QEventLoop::quit);loop.exec();}
}
namespace UserInterface::Dialog {
struct HunterControlDialogTest {
 static void scopedProfiles(){
  const QDir dir(QString::fromStdString(profileDirectory+"/RMG-XR/HunterProfiles"));
  const auto other=dir.filePath("GAUNTLET_LEGENDS.rmgxr-hunter.csv");
  const auto paper=dir.filePath("PAPER_MARIO.rmgxr-hunter.csv");
  auto create=[](const QString& file,const QByteArray& label){
   QFile f(file);require(f.open(QIODevice::WriteOnly),"profile fixture");
   f.write("# rmgxr-hunter-profile enabled=1\nschema,scope,key,mode,distance,scale,offset_x,offset_y,opacity,enabled,label\n"
           "1.06B,0,00b11654ed68cf48,6,1.5,1,0,0,1,1,\""+label+"\"\n");
  };
  create(other,"Compass frame");create(paper,"hud group");
  const auto untouched=readFile(other);
  const auto oldGame=activeGame;
  activeGame="GAUNTLET_LEGENDS";
  const auto previousReads=stateReads,previousPreviews=previewCalls,previousDisables=disables;
  auto wire=[](HunterControlDialog& window){
   window.getStateFn=stateFn;window.getCandidateFn=candidateFn;window.commandFn=commandFn;window.previewProfileFn=previewFn;
  };
  {
   HunterControlDialog window(nullptr,true);wire(window);
   window.setGameScope("PAPER MARIO         ",false);
   window.resize(960,700);window.show();QApplication::processEvents();
   auto*editor=window.profileEditor;
   auto*files=editor->findChild<QComboBox*>("hunterProfileFiles");
   auto*rules=editor->findChild<QTableWidget*>("hunterProfileRules");
   require(window.tabs->currentWidget()==editor&&!window.tabs->isTabEnabled(0),"offline session shows live controls");
   require(files->count()==1&&files->currentData()==paper&&!files->isEnabled(),"library scope did not isolate Paper Mario");
   require(files->isHidden()&&editor->findChild<QLabel*>("hunterProfileGame")->text()=="PAPER MARIO","game label missing");
   require(rules->rowCount()==1&&rules->item(0,1)->text()=="hud group","wrong rules for Paper Mario");
   window.grab().save("Tests/XR/results/hunter-scoped-paper.png");
   editor->session("GAUNTLET_LEGENDS",other,true,99);
   require(!editor->followRunningGame(),"foreign session stole the selection");
   editor->findChild<QPushButton*>("hunterProfileRefresh")->click();
   require(files->count()==1&&files->currentData()==paper,"reload revealed other profiles");
   rules->item(0,1)->setText("Paper only");editor->saveEditor();
   require(readFile(paper).contains("Paper only")&&readFile(other)==untouched,"wrong profile saved");
   window.hide();
  }
  require(stateReads==previousReads&&previewCalls==previousPreviews&&disables==previousDisables,"offline panel touched the engine");
  {
   HunterControlDialog window(nullptr,true);wire(window);
   window.setGameScope("Killer Instinct Gold",false);
   window.resize(960,700);window.show();QApplication::processEvents();
   auto*files=window.findChild<QComboBox*>("hunterProfileFiles");
   require(files->count()==1&&files->currentText()=="Killer_Instinct_Gold"&&
       window.findChild<QTableWidget*>("hunterProfileRules")->rowCount()==0,"missing profile borrowed another game's rules");
   require(!QFileInfo::exists(files->currentData().toString()),"opening an empty profile created a file");
   window.grab().save("Tests/XR/results/hunter-scoped-empty.png");
  }
  {
   HunterControlDialog window(nullptr,true);wire(window);
   window.setGameScope("",false);
   require(!window.findChild<QComboBox*>("hunterProfileFiles")->count()&&
       !window.findChild<QPushButton*>("hunterProfileSave")->isEnabled(),"unknown title selected a file");
  }
  {
   HunterControlDialog window(nullptr,true);wire(window);
   activeGame="PAPER_MARIO";window.setGameScope("PAPER MARIO",true);
   window.show();QApplication::processEvents();
   require(window.profileEditor->editingActiveGame()&&window.tabs->isTabEnabled(0),"matching live session unavailable");
   activeGame="GAUNTLET_LEGENDS";window.refreshFromPlugin();
   require(window.tabs->currentWidget()==window.profileEditor&&!window.tabs->isTabEnabled(0)&&
       window.findChild<QComboBox*>("hunterProfileFiles")->currentData()==paper,"live switch replaced the selected game");
  }
  {
   HunterControlDialog window(nullptr,true);wire(window);
   window.show();QApplication::processEvents();
   auto*files=window.findChild<QComboBox*>("hunterProfileFiles");
   require(files->isEnabled()&&files->findData(paper)>=0&&files->findData(other)>=0,"global browser lost its game list");
  }
  {
   // In a portable build the plugin publishes a relative path, even before
   // a game has saved a first rule. The local picker uses an absolute path.
   const auto oldDir=profileDirectory; const auto cwd=QDir::currentPath();
   const auto oldCount=count; count=8; ++generation;
   require(QDir::setCurrent(QString::fromStdString(oldDir)),"portable cwd");
   profileDirectory="Data"; activeGame="DONKEY_KONG_64";
   const QString rel="Data/RMG-XR/HunterProfiles/DONKEY_KONG_64.rmgxr-hunter.csv";
   const auto dk=QDir::current().absoluteFilePath(rel);
   {
    HunterControlDialog window(nullptr,true);wire(window);
    window.setGameScope("DONKEY KONG 64      ",true);window.resize(1050,780);
    window.show();QApplication::processEvents();
    auto* editor=window.profileEditor;
    window.grab().save(QDir(cwd).absoluteFilePath("Tests/XR/results/hunter-dk64-portable.png"));
    require(window.tabs->isTabEnabled(0)&&window.tabs->currentIndex()==0&&editor->editingActiveGame(),"portable live DK64 unavailable");
    require(window.refreshTimer.isActive()&&window.tableWidget->rowCount()>0,"no live DK64 draws");
    auto*files=editor->findChild<QComboBox*>("hunterProfileFiles");
    require(files->count()==1&&files->currentData().toString()==dk&&!QFileInfo::exists(dk),"new game path");
    require(editor->acceptsProfile(dk)&&editor->acceptsProfile("./"+rel)&&!editor->acceptsProfile(QString()),"portable paths");
    profileDirectory="DifferentData";window.refreshFromPlugin();
    require(!window.tabs->isTabEnabled(0)&&!window.refreshTimer.isActive()&&!window.requestSourceCapture(1),"different profile root attached");
   }
   require(QDir::setCurrent(cwd),"restore cwd");profileDirectory=oldDir;count=oldCount;
  }
  activeGame=oldGame;
  std::cout<<"Scoped profiles PASS: saved, empty, unknown, reload, isolated save, live transition and global list.\n";
 }
 // Keyboard tracking is off. Until Return or focus loss the typed text
 // belongs to the editor, while the draft still holds the previous number.
 static void checkEditing(HunterControlDialog& d){
  auto* e=d.profileEditor;
  using Rule=rmgxr::hunter_profile::Rule;
  struct Field{QDoubleSpinBox* live; const char* name; float Rule::* member; int ticks;};
  Field fields[]={
    {d.distanceSpinBox,"hunterProfileDepthValue",&Rule::distance,291},
    {d.scaleSpinBox,"hunterProfileSizeValue",&Rule::scale,223},
    {d.offsetXSpinBox,"hunterProfileOffsetXSliderValue",&Rule::offsetX,-59},
    {d.offsetYSpinBox,"hunterProfileOffsetYSliderValue",&Rule::offsetY,42}
  };
  for(int tab:{0,1}){
   d.tabs->setCurrentIndex(tab);
   for(auto field:fields){
    auto* profile=e->findChild<QDoubleSpinBox*>(field.name);
    auto* spin=tab?profile:field.live;
    require(profile&&spin->isEnabled()&&!spin->keyboardTracking(),"numeric editor unavailable");
    spin->setFocus();
    auto* text=spin->findChild<QLineEdit*>();
    require(text,"no line editor");
    const int ticks=field.ticks+tab*7;
    const auto input=spin->locale().toString(ticks/100.,'f',2);
    const auto calls=previewCalls;
    spin->selectAll();
    text->insert(input.left(input.size()-1));
    const auto partial=text->text();
    const auto cursor=text->cursorPosition();
    const auto reads=stateReads;
    const auto draft=engineDraft;
    engineDraft.rules[0].distance=1.5f;
    engineDraft.rules[0].scale=1.f;
    engineDraft.rules[0].mode=0;
    ++generation;
    if(!tab&&field.live==d.distanceSpinBox)pump(950);
    else d.refreshFromPlugin();
    require(stateReads>reads,"polling stopped during input");
    require(text->text()==partial && text->cursorPosition()==cursor && spin->isEnabled(),
            tab?"poll replaced profile input":"poll replaced live input");
    text->insert(input.right(1));
    d.refreshFromPlugin();
    require(previewCalls==calls&&text->text()==input+spin->suffix(),"poll committed or reset input");
    engineDraft=draft;
    QKeyEvent enter(QEvent::KeyPress,Qt::Key_Return,Qt::NoModifier);
    QApplication::sendEvent(spin,&enter);
    d.refreshFromPlugin();
    require(previewCalls==calls+1 && engineDraft.rules[0].*field.member==ticks/100.f &&
            field.live->value()==ticks/100. && profile->value()==ticks/100.,
            "entered value not shared by both tabs and preview");
   }
  }
  d.tabs->setCurrentIndex(0);
  d.depthSlider->setSliderDown(true);
  for(int value:{310,325}){
    d.depthSlider->setSliderPosition(value);
    d.refreshFromPlugin();
    require(d.depthSlider->isSliderDown()&&d.depthSlider->value()==value&&
            engineDraft.rules[0].distance==value/100.f,"poll reset active slider");
  }
  d.depthSlider->setSliderDown(false);
  // A genuine selection change must still reload the new rule and
  // never publish the previous item's text under the new key.
  const auto previous=selectedKey;
  const auto changes=previewCalls;
  selectedKey=previous-1;
  d.refreshFromPlugin();
  require(!d.depthSlider->isEnabled()&&d.depthSlider->value()==150&&
          d.offsetXSpinBox->value()==0.&&d.offsetYSpinBox->value()==0.,
          "new selection inherited placement");
  selectedKey=previous;
  d.refreshFromPlugin();
  require(previewCalls==changes && d.depthSlider->isEnabled()&&d.depthSlider->value()==325&&
          d.sizeSlider->value()==230&&d.offsetXSlider->value()==-52&&d.offsetYSlider->value()==49,
          "selection failed to restore the original draft");
  d.sizeSlider->setValue(175);
  d.offsetXSlider->setValue(0);
  d.offsetYSlider->setValue(0);
  std::cout<<"Hunter input PASS: timer, delayed snapshots, both tabs, four fields, live slider\n";
 }
 static void run(){
  QTemporaryDir folder;require(folder.isValid(),"temp folder");profileDirectory=folder.path().toStdString();HunterControlDialog d;d.getStateFn=stateFn;d.getCandidateFn=candidateFn;d.commandFn=commandFn;d.previewProfileFn=previewFn;
  require(!d.refreshTimer.isActive(),"hidden polling");d.refreshFromPlugin();require(stateReads==0,"hidden reads");QElapsedTimer clock;clock.start();d.show();QApplication::processEvents();const auto first=clock.elapsed();require(d.tableWidget->rowCount()==2000,"row count");auto*cell=d.tableWidget->item(0,10);++generation;clock.restart();d.refreshFromPlugin();QApplication::processEvents();const auto update=clock.elapsed();require(update<500&&d.tableWidget->item(0,10)==cell,"refresh stability/performance");
  d.captureTraceButton->click();require(captures==1,"capture");require(d.freezeCheckBox->isChecked(),"default freeze");d.tableWidget->selectRow(999);require(selectedKey==1000,"stable key selection");
  d.searchEdit->setText("00000000000007d0");unsigned visible=0;for(int i=0;i<2000;++i)visible+=!d.tableWidget->isRowHidden(i);require(visible==1,"search");d.searchEdit->clear();
  auto*e=d.profileEditor;auto*rules=e->findChild<QTableWidget*>("hunterProfileRules");auto*save=e->findChild<QPushButton*>("hunterProfileSave");auto*automatic=e->findChild<QCheckBox*>("hunterProfileEnabled");auto*action=e->findChild<QComboBox*>("hunterProfileAction");auto*size=e->findChild<QSlider*>("hunterProfileSizeSlider");auto*depth=e->findChild<QSlider*>("hunterProfileDepthSlider");auto*preview=e->findChild<QCheckBox*>("hunterProfilePreview");
  // Find -> one shared draft -> profile controls and one complete engine snapshot.
  d.renderModeComboBox->setCurrentIndex(d.renderModeComboBox->findData(8));require(rules->rowCount()==1&&engineDraft.rules[0].mode==8,"Find class not shared");d.sizeSlider->setValue(175);d.depthSlider->setValue(325);require(size->value()==175&&depth->value()==325&&engineDraft.rules[0].scale==1.75f&&engineDraft.rules[0].distance==3.25f,"Find sliders not shared");
  checkEditing(d);
  // Selection effects are temporary. The separate render action edits the shared draft.
  auto* effects=d.selectionPreviewComboBox;
  require(effects->isEnabled(),"selection preview unavailable");
  const auto beforeEffects=previewCalls;
  for(unsigned mode:{RMGXR_HUNTER_PREVIEW_HIDE,RMGXR_HUNTER_PREVIEW_COLOR,
                     RMGXR_HUNTER_PREVIEW_FLASH,RMGXR_HUNTER_PREVIEW_OFF}){
   const int index=effects->findData(mode);
   require(index>=0,"missing selection preview mode");
   effects->setCurrentIndex(index);
   require((selectionEffect>>24)==mode&&effects->currentData().toUInt()==mode,"selection preview mode not replaced");
   require((selectionEffect&0xffffffU)==d.selectionColor,"selection preview color not sent");
   require(d.chooseSelectionColorButton->isEnabled()==(mode==RMGXR_HUNTER_PREVIEW_COLOR),"color picker state");
   require(previewCalls==beforeEffects&&engineDraft.rules.size()==1&&engineDraft.rules[0].mode==8,"temporary effect edited the draft");
  }
  const int hide=d.renderModeComboBox->findData(RMGXR_HUNTER_RENDER_SKIP);
  require(hide>=0&&d.renderModeComboBox->isEnabled(),"Hide action unavailable");
  d.renderModeComboBox->setCurrentIndex(hide);
  require(engineDraft.rules.size()==1&&engineDraft.rules[0].mode==RMGXR_HUNTER_RENDER_SKIP,"Hide action did not update the shared draft");

  // Profiles -> Find, immediately; no per-field engine mutation or disk write.
  action->setCurrentIndex(action->findData(10));size->setValue(225);depth->setValue(425);require(d.renderModeComboBox->currentData()==10&&d.sizeSlider->value()==225&&d.depthSlider->value()==425,"profile edits not mirrored");require(engineDraft.rules[0].mode==10&&engineDraft.rules[0].scale==2.25f&&engineDraft.rules[0].distance==4.25f&&engineDirty,"atomic preview missing parameters");
  const auto path=folder.path()+"/RMG-XR/HunterProfiles/TEST_GAME.rmgxr-hunter.csv";require(!QFileInfo::exists(path),"preview wrote disk");
  auto*reset=e->findChild<QToolButton*>("hunterProfileSizeSliderReset");reset->click();require(size->value()==100&&d.sizeSlider->value()==100,"profile cross not shared");
  rules->item(0,1)->setText("Shared background");automatic->setChecked(true);require(d.profileCheckBox->isChecked(),"master switch not shared");d.onSaveProfileClicked();require(!e->hasUnsavedEdits()&&!engineDirty&&commits==1&&QFileInfo::exists(path),"Find save not committing shared draft");const auto saved=readFile(path);
  size->setValue(150);d.depthSlider->setValue(525);require(engineDirty&&readFile(path)==saved,"unsaved changes leaked to file");d.onReloadProfileClicked();require(!engineDirty&&size->value()==100&&d.sizeSlider->value()==100&&depth->value()==425&&d.depthSlider->value()==425,"cancel not shared");
  preview->setChecked(false);require(!enginePreview&&!d.enableCheckBox->isChecked(),"profile preview switch diverged");d.enableCheckBox->setChecked(true);require(enginePreview&&preview->isChecked(),"Find preview switch diverged");
  // Model stays authoritative through delayed plugin snapshots.
  size->setValue(190);const auto draft=engineDraft;engineDraft.rules[0].scale=1;d.refreshFromPlugin();require(d.sizeSlider->value()==190&&size->value()==190,"stale snapshot overwrote UI draft");engineDraft=draft;save->click();require(!engineDirty&&commits>=3,"profile save failed");
  require(!QDir(QFileInfo(path).absolutePath()).entryList({"*.bak-*"},QDir::Files).isEmpty(),"backup missing");
  // External disk writer cannot be silently overwritten by either tab.
  {QFile external(path);require(external.open(QIODevice::Append),"external writer");external.write("\n");}
  const auto external=readFile(path);rules->item(0,1)->setText("Unsaved conflicting name");const auto beforeCommit=commits;save->click();require(readFile(path)==external&&commits==beforeCommit&&e->hasUnsavedEdits(),"external edit overwritten");e->discardEdits();require(!e->hasUnsavedEdits(),"reload after conflict failed");
  d.tabs->setCurrentIndex(0);d.resize(1160,780);QApplication::processEvents();
  require(d.findChild<QSplitter*>("hunterMainSplit")&&d.findChild<QScrollArea*>("hunterAdjustPane"),"missing browser/editor panes");
  require(d.tableWidget->height()>300&&d.tableWidget->isColumnHidden(1)&&d.tableWidget->isColumnHidden(4),"simple list layout");
  require(!d.detailsCheckBox->isChecked()&&d.isolateCheckBox->isHidden(),"advanced diagnostics visible by default");
  d.grab().save("Tests/XR/results/hunter-find-1.23O.png");d.detailsCheckBox->setChecked(true);require(!d.tableWidget->isColumnHidden(1)&&!d.isolateCheckBox->isHidden(),"advanced controls inaccessible");d.detailsCheckBox->setChecked(false);
  d.resize(840,600);QApplication::processEvents();d.grab().save("Tests/XR/results/hunter-compact-1.23O.png");
  d.resize(1160,780);d.tabs->setCurrentIndex(1);QApplication::processEvents();require(rules->isColumnHidden(3),"profile IDs visible by default");auto*details=e->findChild<QCheckBox*>("hunterProfileDetails");require(details,"missing profile Advanced");details->setChecked(true);require(!rules->isColumnHidden(3),"profile Advanced did not reveal ID");details->setChecked(false);QApplication::processEvents();d.grab().save("Tests/XR/results/hunter-profiles-1.23O.png");
  activeGame="SECOND_GAME";engineDraft={};engineDirty=false;++generation;d.refreshFromPlugin();require(rules->rowCount()==0&&!automatic->isChecked(),"game isolation");auto*files=e->findChild<QComboBox*>("hunterProfileFiles");files->setCurrentIndex(files->findText("TEST_GAME"));const auto previewsBefore=previewCalls;rules->item(0,1)->setText("Offline edit");save->click();require(previewCalls==previewsBefore&&engineDraft.rules.empty(),"offline edit affected running game");require(!QFileInfo::exists(folder.path()+"/RMG-XR/HunterProfiles/SECOND_GAME.rmgxr-hunter.csv"),"unrequested other-game write");
  // Opening Find follows the live game and parks an unrelated unsaved draft.
  rules->item(0,1)->setText("Parked offline edit");const auto beforeFollow=readFile(path);
  d.tabs->setCurrentIndex(0);require(e->editingActiveGame()&&d.renderModeComboBox->isEnabled()&&rules->rowCount()==0,"Find did not auto-follow running game");
  require(readFile(path)==beforeFollow&&e->hasAnyUnsavedEdits()&&!e->hasUnsavedEdits(),"auto-follow lost or saved offline draft");
  d.renderModeComboBox->setCurrentIndex(d.renderModeComboBox->findData(8));d.sizeSlider->setValue(234);require(engineDirty&&engineDraft.rules[0].scale==2.34f,"live action locked after follow");
  activeGame="THIRD_GAME";engineDraft={};engineDirty=false;++generation;d.refreshFromPlugin();require(e->editingActiveGame()&&rules->rowCount()==0&&d.renderModeComboBox->isEnabled(),"new live session not followed");
  activeGame="SECOND_GAME";engineDraft={};engineDirty=false;++generation;d.refreshFromPlugin();require(e->editingActiveGame()&&e->hasUnsavedEdits()&&engineDirty&&d.sizeSlider->value()==234,"running-game unsaved draft not restored");
  e->discardEdits();d.tabs->setCurrentIndex(1);files->setCurrentIndex(files->findText("TEST_GAME"));require(rules->item(0,1)->text()=="Parked offline edit"&&e->hasUnsavedEdits(),"parked offline draft not restored");
  require(engineDraft.rules.empty()&&readFile(path)==beforeFollow,"parked draft crossed games or auto-saved");
  // Keep original baseline hash across parking, including external conflicts.
  {QFile f(path);require(f.open(QIODevice::Append),"parked external writer");f.write("\n");}
  const auto parkedExternal=readFile(path);save->click();require(e->hasUnsavedEdits()&&readFile(path)==parkedExternal,"parked hash conflict overwritten");e->discardAllEdits();
  std::cout<<"Auto-follow Hunter PASS: live Action enabled; offline and live unsaved drafts parked/restored separately; no autosave/cross-game preview; external conflict retained\n";
  const auto beforeStopped=previewCalls;e->deactivate();rules->item(0,1)->setText("Stopped edit");save->click();require(previewCalls==beforeStopped,"stopped edit used API");d.hide();const auto reads=stateReads,candidates=candidateReads;pump(1100);require(!d.refreshTimer.isActive()&&stateReads==reads&&candidateReads==candidates,"hidden polling");count=3;d.show();QApplication::processEvents();require(d.tableWidget->rowCount()==3,"reopen shrink");require(e->editingActiveGame(),"reopening Hunter did not follow live profile");d.close();require(!d.refreshTimer.isActive(),"close polling");
  QTabWidget settingsTabs;
  auto* panel=new HunterControlDialog(&settingsTabs,true);
  panel->getStateFn=stateFn;panel->getCandidateFn=candidateFn;panel->commandFn=commandFn;panel->previewProfileFn=previewFn;
  settingsTabs.addTab(new QWidget(&settingsTabs),"Display");
  settingsTabs.addTab(panel,"Shader Hunter");
  settingsTabs.resize(960,700);settingsTabs.show();settingsTabs.setCurrentWidget(panel);QApplication::processEvents();
  require(!panel->isWindow()&&settingsTabs.isAncestorOf(panel)&&panel->refreshTimer.isActive(),"embedded Hunter ownership or polling");
  panel->enableCheckBox->setChecked(true);require(enginePreview,"embedded live preview unavailable");
  settingsTabs.setCurrentIndex(0);QApplication::processEvents();
  require(!panel->refreshTimer.isActive()&&!enginePreview,"leaving Hunter retained live effects");
  scopedProfiles();
  std::cout<<"Qt shared Hunter draft PASS: 2000 rows first="<<first<<"ms update="<<update<<"ms; stable selection, shared preview/save, offline isolation, embedded panel and suspended hidden preview\n";
 }
};
}
int main(int argc,char**argv){QApplication app(argc,argv);app.setFont(QFont("Segoe UI",10));try{UserInterface::Dialog::HunterControlDialogTest::run();return 0;}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
