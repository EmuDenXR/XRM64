#pragma once
#include "UserInterface/InterfacePreview.hpp"
#include <QButtonGroup>
#include <QScrollBar>
#include <QTabBar>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListView>
#include <QStandardItemModel>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QTabWidget>
#include <QVBoxLayout>

namespace VRSettingsPresentation {
inline QString Text(const char*value){return QCoreApplication::translate("VRSettingsPresentation",value);}
// Presentation only: keep the original widgets, mode indexes and connections.
template<class Ui>void Arrange(QDialog*dialog,Ui&ui,QTabWidget*tabs,QGroupBox*window){
 dialog->setMinimumSize(640,480);
 const auto available=dialog->screen()->availableGeometry();
 dialog->resize(qMin(940,available.width()-40),qMin(780,available.height()-40));
 auto*mode=ui.xrModeComboBox;
 // The renderer can still load saved tuning values for older configurations.
 for (QWidget* control : std::initializer_list<QWidget*>{
     ui.xrSbsEyeShiftLabel, ui.xrStereoStrengthLabel, ui.xrStereoStrengthSlider,
     ui.xrStereoConvergenceLabel, ui.xrStereoConvergenceSlider}) {
  while(control&&control!=ui.xrGroupBox&&ui.xrFormLayout->indexOf(control)<0)
   control=control->parentWidget();
  if(!control||control==ui.xrGroupBox)continue;
  const auto hidden=ui.xrFormLayout->takeRow(control);
  for(auto* item : {hidden.labelItem,hidden.fieldItem}){
   if(item&&item->widget())item->widget()->hide();
   delete item;
  }
 }
 {const QSignalBlocker block(mode);
  const char*names[]={"Flat (no headset)","Theater screen (2D)","Native VR (OpenXR)","Saved legacy mode","Saved legacy mode","Saved legacy mode","Saved legacy mode","Standalone SBS (no OpenXR)"};
  for(int i=0;i<mode->count()&&i<8;++i)mode->setItemText(i,Text(names[i]));
 }
 mode->setMaxVisibleItems(8);mode->setMinimumContentsLength(30);
 mode->setToolTip(Text("Choose how to play. Existing per-game choices are preserved. Modes change live while a game is running."));
 auto*description=new QLabel(ui.xrGroupBox);description->setObjectName("xrModeDescription");description->setWordWrap(true);ui.xrFormLayout->insertRow(1,description);
 const auto describe=[mode,description]{const char*help[]={"Play on your desktop without a headset.","Play the original game on a large 2D screen in your headset.","Explore the game in stereoscopic VR with head tracking. Adjust the scene below.","Select a supported play mode to replace this saved choice.","Select a supported play mode to replace this saved choice.","Select a supported play mode to replace this saved choice.","Select a supported play mode to replace this saved choice.","Display a 3D side-by-side image on your desktop."};const int i=mode->currentIndex();description->setText(i>=0&&i<8?Text(help[i]):QString());};
 QObject::connect(mode,qOverload<int>(&QComboBox::currentIndexChanged),description,[describe]{describe();});describe();
 // Retain stored mode IDs; retired experimental modes have no menu entries.
 auto*view=new QListView(mode);
 mode->setView(view);
 auto* model=qobject_cast<QStandardItemModel*>(mode->model());
 for(int i=3;i<=6;++i){
     view->setRowHidden(i,true);
     if(model)model->item(i)->setEnabled(false);
 }
 ui.xrModeLabel->setText(Text("Play mode"));ui.xrGroupBox->setTitle(Text("Display and scene"));
 ui.xrStatusLabel->setText(Text("Changes preview live. OK saves; Cancel restores. Use Save to per-game settings to keep this game's layout."));
 auto*sceneTabs=new QTabWidget(ui.xrGroupBox);sceneTabs->setObjectName("xrSceneTabs");
 const auto page=[&](QGroupBox*group,const char*title,const char*description){
  const auto old=ui.xrFormLayout->takeRow(group);delete old.labelItem;delete old.fieldItem;
  auto*content=new QWidget;auto*layout=new QVBoxLayout(content);layout->setContentsMargins(12,12,12,12);layout->setSpacing(12);
  auto*help=new QLabel(Text(description),content);help->setWordWrap(true);layout->addWidget(help);layout->addWidget(group);layout->addStretch();
  sceneTabs->addTab(content,Text(title));
 };
 page(ui.xrWorldGroupBox,"World","Resize and place the game world. These controls also move the whole 3D window.");
 page(ui.xrHudGroupBox,"HUD","Adjust health bars, menus and other interface elements independently of the world.");
 page(ui.xrBackgroundGroupBox,"Background","Adjust supported flat backgrounds. Native skyboxes keep their original rendering.");
 ui.xrWorldGroupBox->setTitle(Text("World size and placement"));ui.xrHudGroupBox->setTitle(Text("HUD size and placement"));ui.xrBackgroundGroupBox->setTitle(Text("Customize background placement"));
 ui.xrFormLayout->addRow(sceneTabs);
 ui.vrContentsLayout->removeWidget(ui.xrGroupBox);ui.vrContentsLayout->insertWidget(0,ui.xrGroupBox);
 // Room-fixed window keeps its checkbox visible, expanding details on demand.
 window->setTitle(Text("Play inside a 3D window"));
 ui.vrContentsLayout->removeWidget(window);ui.xrFormLayout->insertRow(2,window);
 const auto expandWindow=[window](bool on){for(int i=0;i<window->layout()->count();++i)if(auto*w=window->layout()->itemAt(i)->widget())w->setVisible(on);};
 QObject::connect(window,&QGroupBox::toggled,window,expandWindow);expandWindow(window->isChecked());
 if(auto*desktop=ui.vrTab->template findChild<QWidget*>("xrDesktopPanel")){ui.vrContentsLayout->insertWidget(0,desktop);}
 if(auto*controllers=ui.vrTab->template findChild<QGroupBox*>("xrQuestControllerGroup")){
  auto*content=new QWidget;auto*layout=new QVBoxLayout(content);layout->setContentsMargins(12,12,12,12);layout->addWidget(controllers);layout->addStretch();
  auto*scroll=new QScrollArea(tabs);scroll->setObjectName("xrControllersPage");scroll->setFrameShape(QFrame::NoFrame);scroll->setWidgetResizable(true);scroll->setWidget(content);tabs->insertTab(1,scroll,Text("Controllers"));
 }
 tabs->setTabText(0,Text("VR settings"));tabs->setUsesScrollButtons(true);
 if(auto*profile=ui.vrTab->template findChild<QLabel*>("xrProfileLabel"))if(auto*save=ui.vrTab->template findChild<QPushButton*>("xrSaveToGame")){
  ui.vrPageLayout->removeWidget(profile);ui.vrPageLayout->removeWidget(save);auto*row=new QWidget(ui.vrTab);auto*layout=new QHBoxLayout(row);layout->setContentsMargins(0,0,0,0);profile->setWordWrap(true);auto font=profile->font();font.setBold(true);profile->setFont(font);layout->addWidget(profile,1);
  if(auto*reset=ui.vrTab->template findChild<QPushButton*>("xrResetAllLayers")){
   ui.vrPageLayout->removeWidget(reset);
   layout->addWidget(reset);
  }
  layout->addWidget(save);ui.vrPageLayout->insertWidget(0,row);
 }
 // Saved fixes are the specialist section; keep it after normal play controls.
 for(int i=0;i<tabs->count();++i)if(tabs->widget(i)->objectName()=="xrFixesPage"){auto*w=tabs->widget(i);const auto title=tabs->tabText(i);tabs->removeTab(i);tabs->addTab(w,title);break;}
 auto* resolution=ui.xrGroupBox->template findChild<QWidget*>("xrResolutionScaleRow");
 const auto applyDisplayMode=[mode,window,resolution,&ui]{
  const bool display=ui.xrFormLayout->isRowVisible(mode);
  const bool theater=display&&mode->currentIndex()==1;
  ui.xrFormLayout->setRowVisible(ui.xrScreenDistanceLabel,theater);
  ui.xrFormLayout->setRowVisible(ui.xrScreenWidthLabel,theater);
  const bool nativeVr=display&&mode->currentIndex()==2;
  ui.xrFormLayout->setRowVisible(window,nativeVr);
  if(resolution)ui.xrFormLayout->setRowVisible(resolution,nativeVr);
 };
 QObject::connect(mode,qOverload<int>(&QComboBox::currentIndexChanged),window,applyDisplayMode);
 applyDisplayMode();
 // The preview navigation addresses the existing pages and preserves their live connections.
 if (InterfacePreview::Enabled()) {
  ui.vrTab->setStyleSheet(InterfacePreview::Style);
  ui.vrScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  auto* holder=new QWidget(ui.vrTab);
  auto* columns=new QHBoxLayout(holder);
  columns->setContentsMargins(0,0,0,0);
  auto* nav=new QWidget(holder);
  nav->setMinimumWidth(135);
  auto* navigation=new QVBoxLayout(nav);
  navigation->setContentsMargins(0,0,0,0);
  auto* buttons=new QButtonGroup(nav);
  buttons->setExclusive(true);
  const auto add=[&](const QString& label,int page,int scene) {
   auto* button=new QPushButton(label,nav);
   button->setCheckable(true);
   buttons->addButton(button);
   navigation->addWidget(button);
   if(page!=0)QObject::connect(tabs,&QTabWidget::currentChanged,button,[button,page](int current){if(current==page)button->setChecked(true);});
   QObject::connect(button,&QPushButton::clicked,holder,[=,&ui] {
    tabs->setCurrentIndex(page);
    if(page!=0)return;
    const bool showScene=scene>=0;
    for(int i=0;i<ui.xrFormLayout->rowCount();++i){
     auto* field=ui.xrFormLayout->itemAt(i,QFormLayout::SpanningRole);
     if(!field)field=ui.xrFormLayout->itemAt(i,QFormLayout::FieldRole);
     ui.xrFormLayout->setRowVisible(i,field&&field->widget()==sceneTabs?showScene:!showScene);
    }
    applyDisplayMode();
    if(auto* desktop=ui.vrTab->template findChild<QWidget*>("xrDesktopPanel"))desktop->setVisible(!showScene);
    if(auto* sbs=ui.vrTab->template findChild<QWidget*>("sbsGroup"))sbs->setVisible(!showScene&&mode->currentIndex()==7);
    ui.xrGroupBox->setTitle(showScene?sceneTabs->tabText(scene):Text("Display"));
    if(showScene)sceneTabs->setCurrentIndex(scene);
    ui.vrScrollArea->verticalScrollBar()->setValue(0);
   });
   return button;
  };
  tabs->tabBar()->hide();
  sceneTabs->tabBar()->hide();
  auto* display=add(Text("Display"),0,-1);
  for(int i=0;i<sceneTabs->count();++i)add(sceneTabs->tabText(i),0,i);
  for(int i=1;i<tabs->count();++i)add(tabs->tabText(i),i,-1);
  navigation->addStretch();
  ui.vrPageLayout->removeWidget(tabs);
  columns->addWidget(nav);
  columns->addWidget(tabs,1);
  ui.vrPageLayout->addWidget(holder,1);
  display->click();
 }

}
}
