/*
 * Rosalie's Mupen GUI - https://github.com/Rosalie241/RMG
 *  Copyright (C) 2020-2026 Rosalie Wanders <rosalie@mailbox.org>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License version 3.
 *  You should have received a copy of the GNU General Public License
 *  along with this program. If not, see <https://www.gnu.org/licenses/>.
 */
#include "UserInterface/Dialog/Netplay/NetplayCommon.hpp"
#include "UserInterface/Widget/KeybindButton.hpp"
#include "Utilities/QtMessageBox.hpp"
#include "OnScreenDisplay.hpp"
#include "SettingsDialog.hpp"
#ifdef RMG_XR
#include "UserInterface/XRCaptureSettings.hpp"
#include "XR/HunterControlDialog.hpp"
#endif
#include <QTimer>

#ifdef RMG_XR
#include "XR/OpenXRContext.hpp"
#include "XR/QuestQuickSettings.hpp"
#endif // RMG_XR

#include <QSignalBlocker>
#include "VRNumericControls.hpp"
#include "VRSettingsPresentation.hpp"
#include "QuestBindingsWidget.hpp"
#include <QRegularExpressionValidator>
#include <QCryptographicHash>
#include <QRegularExpression>
#include <QFileDialog>
#include <QColorDialog>
#include <QDirIterator>
#include <QLabel>
#include <QDir>

#include <cmath>

#include <RMG-Core/CachedRomHeaderAndSettings.hpp>
#include <RMG-Core/Directories.hpp>
#include <RMG-Core/Emulation.hpp>
#include <RMG-Core/Netplay.hpp>
#include <RMG-Core/Settings.hpp>
#include <RMG-Core/XRInput.hpp>
#include <RMG-Core/VRSettings.hpp>
#include <RMG-Core/PaperMarioTabletop.hpp>
#include "3rdParty/mupen64plus-video-GLideN64/src/Graphics/OpenGLContext/RMGXRCameraModes.h"
#include <RMG-Core/Error.hpp>
#include <RMG-Core/Rom.hpp>

using namespace UserInterface::Dialog;
using namespace Utilities;

//
// Local Enums
//

enum class SettingsDialogTab
{
    InterfaceGeneral    = 0,
    InterfaceEmulation  = 1,
    InterfaceRomBrowser = 2,
    InterfaceLog = 3,
    InterfaceOSD = 4,
    InterfaceNetplay = 5,
    Hotkey     = 6,
    Core       = 7,
    Game       = 8,
    GameCore   = 9,
    GamePlugin = 10,
    Plugin     = 11,
    Directory  = 12,
    N64DD      = 13,
    VR         = 14,
    Invalid    = 15
};


//
// Exported Functions
//

SettingsDialog::SettingsDialog(QWidget *parent, QString file) : QDialog(parent)
{
    this->setupUi(this);
    connect(this->tabWidget,&QTabWidget::currentChanged,this,[this]{
        emit VRTabActive(this->tabWidget->currentWidget()==this->vrTab);
    });

    this->setIconsForEmulationInfoText();

    // if ROM is open, we should retrieve the current settings,
    // if it's not opened but we got a filename, try to 
    // retrieve cached entries
    if (file.isEmpty() && CoreHasRomOpen())
    {
        std::filesystem::path romPath;
        // only show game tab once retrieving info succeeds
        this->showGameSettings = CoreGetRomPath(romPath) && 
                                    CoreGetRomType(this->currentGameType) &&
                                    CoreGetCurrentRomHeader(this->currentGameHeader) &&
                                    CoreGetCurrentRomSettings(this->currentGameSettings) && 
                                    CoreGetCurrentDefaultRomSettings(this->defaultGameSettings);
        this->currentGameFile = QString::fromStdU32String(romPath.u32string());
    }
    else if (!file.isEmpty())
    {
        // only show game tab once retrieving cached entry succeeds
        this->showGameSettings = CoreGetCachedRomHeaderAndSettings(file.toStdU32String(), &this->currentGameType, 
                                    &this->currentGameHeader, &this->defaultGameSettings, &this->currentGameSettings);
        if (this->showGameSettings)
        {
            this->currentGameFile = file;
        }
    }

    if (this->showGameSettings)
    {
        this->gameSection = this->currentGameSettings.MD5;

        // no need to show emulation info text,
        // when we're not running/paused
        if (!CoreIsEmulationRunning() && !CoreIsEmulationPaused())
        {
            this->hideEmulationInfoText();
        }
    }
    else
    {
        this->hideEmulationInfoText();
        this->tabWidget->setTabEnabled(3, false);
    }

    xrProfileLabel=new QLabel(tr("Global VR settings"),vrTab);
    xrProfileLabel->setObjectName("xrProfileLabel");
    xrUseGameProfile=new QCheckBox(tr("Use independent VR settings for this game"),vrTab);
    xrUseGameProfile->setObjectName("xrUseGameProfile");
    xrUseGameProfile->hide();
    vrPageLayout->removeWidget(vrScrollArea);
    vrPageLayout->addWidget(xrProfileLabel);
    vrPageLayout->addWidget(xrUseGameProfile);
    xrSaveToGame=new QPushButton(tr("Save to per-game settings"),vrTab);
    xrSaveToGame->setObjectName("xrSaveToGame");
    xrSaveToGame->setEnabled(showGameSettings);
    xrSaveToGame->setToolTip(tr("Save the displayed VR values to this game's profile and enable it. Global defaults stay unchanged."));
    vrPageLayout->addWidget(xrSaveToGame);
    auto* resetAll = new QPushButton(tr("Reset All"), vrTab);
    resetAll->setObjectName("xrResetAllLayers");
    resetAll->setToolTip(tr("Restore the World, HUD and Background defaults. Changes preview live. Cancel restores the previous values."));
    vrPageLayout->addWidget(resetAll, 0, Qt::AlignLeft);
    connect(resetAll, &QPushButton::clicked, this, &SettingsDialog::resetVrSceneLayers);
    setupDesktopDisplay();
    setupVRResolution();
    setupStandaloneSbs();
    setupStereoWindow();
    setupVRNumericControls();
    connect(xrSaveToGame,&QPushButton::clicked,this,[this]{saveCurrentVRToGame();});

    xrSettingsTabs=new QTabWidget(vrTab);
    xrSettingsTabs->setObjectName("xrSettingsTabs");
    xrSettingsTabs->addTab(vrScrollArea,tr("VR Settings"));
    vrFixesWidget=new Widget::VRFixesWidget(gameSection,showGameSettings?QString::fromStdString(currentGameSettings.GoodName):QString(),xrSettingsTabs);
    vrFixesWidget->setObjectName("xrFixesPage");
    vrFixesWidget->BindLive([md5=gameSection](int mode,int token){
        return CoreSetLiveVisibility(md5,mode,token);
    });
    vrFixesWidget->BindLiveRates(
        [md5=gameSection](int rate,int token){return CoreSetLiveGameFPS(md5,rate,token);},
        [md5=gameSection](int rate,int token){return CoreSetLiveInterpolationFPS(md5,rate,token);});
    vrFixesWidget->BindLiveScenes(
        [md5=gameSection](int enabled,int token){return CoreSetLiveBKScenes(md5,enabled,token);},
        [md5=gameSection]{
            CoreRomSettings current;
            return CoreHasRomOpen() && CoreGetCurrentRomSettings(current) && current.MD5==md5
                ? CoreLiveBKScenes() : -1;
        });
#ifdef RMG_XR
    const auto previewGame=[md5=gameSection] {
        CoreRomSettings current;
        return CoreHasRomOpen() && CoreGetCurrentRomSettings(current) && current.MD5==md5;
    };
    vrFixesWidget->BindOverlay(
        [previewGame](int level,int undo){ return previewGame() ? XR::SetLivePerformanceOverlay(level,undo) : 0; },
        [previewGame,md5=gameSection]{
            Widget::VRFixesWidget::LiveChoices p;
            if(!previewGame())return p;
            p.overlay=XR::GetLivePerformanceOverlay();
            if(CoreHasInitNetplay())return p;
            if(auto read=CoreFrameStatsReader()){
                rmgxr_frame_stats stats{};
                read(&stats);
                p.game=stats.game_mode;
                p.culling=stats.visibility;
            }
            if(RMGVRFixes::SupportsInterpolation(md5))p.interpolation=CoreLiveInterpolationFPS();
            return p;
        });
#endif
    auto* fixesScroll=new QScrollArea(xrSettingsTabs);
    fixesScroll->setWidgetResizable(true);
    fixesScroll->setFrameShape(QFrame::NoFrame);
    fixesScroll->setWidget(vrFixesWidget);
    xrSettingsTabs->addTab(fixesScroll,tr("Culling && Fixes"));
    xrSettingsTabs->addTab(xrMixedRealityPage,tr("Mixed Reality"));
#ifdef RMG_XR
    auto* hunterPage = new QScrollArea(xrSettingsTabs);
    hunterPage->setObjectName("xrHunterPage");
    hunterPage->setWidgetResizable(true);
    hunterPage->setFrameShape(QFrame::NoFrame);
    xrHunterPanel=new HunterControlDialog(hunterPage,true);
    hunterPage->setWidget(xrHunterPanel);
    xrSettingsTabs->addTab(hunterPage, tr("Shader Hunter"));
    auto* troubleshooting = new QWidget(xrSettingsTabs);
    auto* troubleshootingLayout = new QVBoxLayout(troubleshooting);
    auto* hint = new QLabel(tr("Record a short sequence of frames to troubleshoot rendering. "
                               "Start a game and keep it running during capture."), troubleshooting);
    hint->setWordWrap(true);
    troubleshootingLayout->addWidget(hint);
    xrCaptureHotkey = new QCheckBox(tr("Enable F8 capture shortcut during play"), troubleshooting);
    xrCaptureHotkey->setChecked(XRCaptureSettings::ShortcutEnabled());
    troubleshootingLayout->addWidget(xrCaptureHotkey);
    auto* capture = new QPushButton(tr("Capture rendering issue"), troubleshooting);
    capture->setEnabled(CoreIsEmulationRunning() || CoreIsEmulationPaused());
    connect(capture, &QPushButton::clicked, this, &SettingsDialog::RequestXrCapture);
    troubleshootingLayout->addWidget(capture, 0, Qt::AlignLeft);
    troubleshootingLayout->addStretch();
    xrSettingsTabs->addTab(troubleshooting, tr("Troubleshooting"));
#endif
    vrPageLayout->addWidget(xrSettingsTabs);
    VRSettingsPresentation::Arrange(this,static_cast<Ui::SettingsDialog&>(*this),xrSettingsTabs,stereoWindowGroup);
    connect(xrUseGameProfile,&QCheckBox::toggled,this,[this]{
        updateVRProfileControls();
        previewXrWorld();previewXrHud();previewXrBackground();previewStandaloneSbs();previewStereoWindow();
    });

    pluginList = CoreGetAllPlugins();

    for (int i = 0; i < static_cast<int>(SettingsDialogTab::Invalid); i++)
    {
        this->loadSettings(i);
    }

    this->initialXrStereoStrength =
        RMGVRSettings::Float(SettingsID::GUI_XR_StereoStrength);
    this->initialXrStereoConvergence =
        RMGVRSettings::Float(SettingsID::GUI_XR_StereoConvergence);
    this->initialWorldScale=RMGVRSettings::Float(SettingsID::GUI_XR_WorldScale);
    this->initialWorldX=RMGVRSettings::Float(SettingsID::GUI_XR_WorldOffsetX);
    this->initialWorldY=RMGVRSettings::Float(SettingsID::GUI_XR_WorldOffsetY);
    initialGameCameraLock=RMGVRSettings::Int(SettingsID::GUI_XR_GameCameraLock);
    this->initialWorldYaw=RMGVRSettings::Float(SettingsID::GUI_XR_WorldYaw);
    this->initialWorldPitch=RMGVRSettings::Float(SettingsID::GUI_XR_WorldPitch);
    this->initialWorldRoll=RMGVRSettings::Float(SettingsID::GUI_XR_WorldRoll);
    this->initialWorldDepth=RMGVRSettings::Float(SettingsID::GUI_XR_WorldDepth);
    this->initialBackgroundHeight=RMGVRSettings::Float(SettingsID::GUI_XR_BackgroundImageHeight);
    this->initialBackgroundCopies=RMGVRSettings::Int(SettingsID::GUI_XR_BackgroundCopies);
    this->initialBackgroundParallax=RMGVRSettings::Float(SettingsID::GUI_XR_BackgroundParallax);
    this->initialBackgroundEnabled=RMGVRSettings::Int(SettingsID::GUI_XR_BackgroundScreen);
    this->initialBackgroundWidth=RMGVRSettings::Float(SettingsID::GUI_XR_BackgroundWidth);
    this->initialBackgroundDistance=RMGVRSettings::Float(SettingsID::GUI_XR_BackgroundDistance);
    this->initialBackgroundPlacement=RMGVRSettings::Int(SettingsID::GUI_XR_BackgroundPlacement);
    this->initialBackgroundX=RMGVRSettings::Float(SettingsID::GUI_XR_BackgroundOffsetX);
    this->initialBackgroundY=RMGVRSettings::Float(SettingsID::GUI_XR_BackgroundOffsetY);
    this->initialXrHudPlacement=RMGVRSettings::Int(SettingsID::GUI_XR_HudPlacement);
    this->initialXrHudWidth=RMGVRSettings::Float(SettingsID::GUI_XR_HudWidth);
    this->initialXrHudDistance=RMGVRSettings::Float(SettingsID::GUI_XR_HudDistance);
    this->initialXrHudOffsetX=RMGVRSettings::Float(SettingsID::GUI_XR_HudOffsetX);
    this->initialXrHudOffsetY=RMGVRSettings::Float(SettingsID::GUI_XR_HudOffsetY);
    initialStereoWindow = RMGVRSettings::Int(SettingsID::GUI_XR_StereoWindow) != 0;
    initialStereoWindowDepth = RMGVRSettings::Float(SettingsID::GUI_XR_StereoWindowDepth);
    if (CoreHasRomOpen())
        XR::GetLiveStereoWindow(initialStereoWindow, initialStereoWindowDepth);
    initialSbsSize=RMGVRSettings::Float(SettingsID::GUI_XR_SbsImageSize);initialSbsDepth=RMGVRSettings::Float(SettingsID::GUI_XR_SbsDepth);initialSbsConvergence=RMGVRSettings::Float(SettingsID::GUI_XR_SbsConvergence);
    initialXrMode=CoreHasRomOpen()?XR::GetLiveMode():RMGVRSettings::Mode();if(initialXrMode<0)initialXrMode=RMGVRSettings::Mode();
    this->xrLiveTuningReady = true;

#ifdef RMG_XR
    syncQuestSizing(true);
    auto*questSizingTimer=new QTimer(this);questSizingTimer->setInterval(100);
    connect(questSizingTimer,&QTimer::timeout,this,[this]{syncQuestSizing();});questSizingTimer->start();
#endif

    // connect hotkey settings to slot
    this->commonHotkeySettings(SettingsDialogAction::ConnectSignals);

#ifndef NETPLAY
    this->innerInterfaceTabWidget->setTabVisible(static_cast<int>(SettingsDialogTab::InterfaceNetplay), false);
#endif // !NETPLAY

#ifndef UPDATER
    this->checkForUpdatesCheckBox->setHidden(true);
#endif // !UPDATER
}

SettingsDialog::~SettingsDialog(void)
{
#ifdef RMG_XR
    if(vrFixesWidget)vrFixesWidget->RevertPreview();
    if (this->xrLiveTuningReady && !this->xrLiveTuningCommitted)
    {
        // A headset save may have completed since the last 100 ms UI poll.
        if (XR::quest::LiveQuickSettings().savedRevision != questQuickSavedSeen)
            syncQuestSizing();
        CoreXRInputSetEnabled(initialQuestControllers);
        if(CoreHasRomOpen())XR::SetLiveMode(initialXrMode);
        XR::SetLiveDesktopDisplay(initialDesktopDisplay);
        XR::SetLiveMixedReality(initialMrMode,initialMrHide,initialMrKeyRgb);
        XR::SetLiveStandaloneSbs(initialSbsSize,initialSbsDepth,initialSbsConvergence);
        XR::SetLiveStereoWindow(initialStereoWindow,initialStereoWindowDepth);
        XR::SetLiveBackground(initialBackgroundEnabled,initialBackgroundPlacement,initialBackgroundWidth,initialBackgroundHeight,initialBackgroundDistance,initialBackgroundX,initialBackgroundY,initialBackgroundCopies,initialBackgroundParallax);
        XR::SetLiveGameCameraLock(initialGameCameraLock);
        XR::SetLiveWorldRotation(initialWorldYaw,initialWorldPitch,initialWorldRoll);
        XR::SetLiveWorld(this->initialWorldScale,this->initialWorldX,this->initialWorldY,this->initialWorldDepth);
        XR::SetLiveHud(this->initialXrHudPlacement,this->initialXrHudWidth,this->initialXrHudDistance,this->initialXrHudOffsetX,this->initialXrHudOffsetY);
        if (xrLayerRotationPreview)
            XR::SetLiveLayerRotations(initialHudRotation, initialBackgroundRotation);
        XR::SetLiveStereoStrength(this->initialXrStereoStrength);
        XR::SetLiveStereoConvergence(this->initialXrStereoConvergence);
    }
#endif // RMG_XR
}

void SettingsDialog::ShowGameTab(void)
{
    this->tabWidget->setCurrentIndex(3);
}

void SettingsDialog::ShowVRTab(void){this->tabWidget->setCurrentWidget(this->vrTab);}

void SettingsDialog::ShowShaderHunter(){
    ShowVRTab();
    if(auto* tabs=findChild<QTabWidget*>("xrSettingsTabs")){
        if(auto* page=tabs->findChild<QWidget*>("xrHunterPage"))tabs->setCurrentWidget(page);
    }
}

void SettingsDialog::done(int result){
#ifdef RMG_XR
    if(xrHunterPanel&&!xrHunterPanel->confirmDiscardEdits())return;
    if(result==QDialog::Rejected && vrFixesWidget)vrFixesWidget->RevertPreview();
#endif
    QDialog::done(result);
}

int SettingsDialog::currentIndex(void)
{
    int currentIndex = this->tabWidget->currentIndex();
    int index = currentIndex;

    if (currentIndex == 0)
    { // interface tab
        index += this->innerInterfaceTabWidget->currentIndex();
    }
    else if (currentIndex > 0)
    { // above interface tab
        index += this->innerInterfaceTabWidget->count() - 1;
    }

    if (currentIndex == 3)
    { // game tab
        index += this->innerGameTabWidget->currentIndex();
    }
    else if (currentIndex > 3)
    { // above game tab
        index += this->innerGameTabWidget->count() - 1;
    }

    return index;
}

void SettingsDialog::restoreDefaults(int stackedWidgetIndex)
{
    if (stackedWidgetIndex < 0 || 
        stackedWidgetIndex > static_cast<int>(SettingsDialogTab::Invalid))
    {
        return;
    }

    switch (static_cast<SettingsDialogTab>(stackedWidgetIndex))
    {
    default:
        break;
    case SettingsDialogTab::InterfaceGeneral:
        this->loadDefaultInterfaceGeneralSettings();
        break;
    case SettingsDialogTab::InterfaceEmulation:
        this->loadDefaultInterfaceEmulationSettings();
        break;
    case SettingsDialogTab::InterfaceRomBrowser:
        this->loadDefaultInterfaceRomBrowserSettings();
        break;
    case SettingsDialogTab::InterfaceLog:
        this->loadDefaultInterfaceLogSettings();
        break;
    case SettingsDialogTab::InterfaceOSD:
        this->loadDefaultInterfaceOSDSettings();
        break;
    case SettingsDialogTab::InterfaceNetplay:
        this->loadDefaultInterfaceNetplaySettings();
        break;
    case SettingsDialogTab::Hotkey:
        this->loadDefaultHotkeySettings();
        break;
    case SettingsDialogTab::Core:
        this->loadDefaultCoreSettings();
        break;
    case SettingsDialogTab::Game:
        this->loadDefaultGameSettings();
        break;
    case SettingsDialogTab::GameCore:
        this->loadDefaultGameCoreSettings();
        break;
    case SettingsDialogTab::GamePlugin:
        this->loadDefaultGamePluginSettings();
        break;
    case SettingsDialogTab::Plugin:
        this->loadDefaultPluginSettings();
        break;
    case SettingsDialogTab::Directory:
        this->loadDefaultDirectorySettings();
        break;
    case SettingsDialogTab::VR:
        if (xrCaptureHotkey) xrCaptureHotkey->setChecked(false);
        this->loadDefaultVRSettings();
        break;
    case SettingsDialogTab::N64DD:
        this->loadDefault64DDSettings();
        break;
    }
}

void SettingsDialog::loadSettings(int stackedWidgetIndex)
{
    if (stackedWidgetIndex < 0 || 
        stackedWidgetIndex > static_cast<int>(SettingsDialogTab::Invalid))
    {
        return;
    }

    switch (static_cast<SettingsDialogTab>(stackedWidgetIndex))
    {
    default:
        break;
    case SettingsDialogTab::InterfaceGeneral:
        this->loadInterfaceGeneralSettings();
        break;
    case SettingsDialogTab::InterfaceEmulation:
        this->loadInterfaceEmulationSettings();
        break;
    case SettingsDialogTab::InterfaceRomBrowser:
        this->loadInterfaceRomBrowserSettings();
        break;
    case SettingsDialogTab::InterfaceLog:
        this->loadInterfaceLogSettings();
        break;
    case SettingsDialogTab::InterfaceOSD:
        this->loadInterfaceOSDSettings();
        break;
    case SettingsDialogTab::InterfaceNetplay:
        this->loadInterfaceNetplaySettings();
        break;
    case SettingsDialogTab::Hotkey:
        this->loadHotkeySettings();
        break;
    case SettingsDialogTab::Core:
        this->loadCoreSettings();
        break;
    case SettingsDialogTab::Game:
        this->loadGameSettings();
        break;
    case SettingsDialogTab::GameCore:
        this->loadGameCoreSettings();
        break;
    case SettingsDialogTab::GamePlugin:
        this->loadGamePluginSettings();
        break;
    case SettingsDialogTab::Plugin:
        this->loadPluginSettings();
        break;
    case SettingsDialogTab::Directory:
        this->loadDirectorySettings();
        break;
    case SettingsDialogTab::VR:
        this->loadVRSettings();
        break;
    case SettingsDialogTab::N64DD:
        this->load64DDSettings();
        break;
    }
}

void SettingsDialog::loadCoreSettings(void)
{
    bool disableExtraMem = CoreSettingsGetBoolValue(SettingsID::CoreOverlay_DisableExtraMem);
    int counterFactor = CoreSettingsGetIntValue(SettingsID::CoreOverlay_CountPerOp);
    const int cpuEmulator = CoreSettingsGetIntValue(SettingsID::CoreOverlay_CPU_Emulator);
    const QString videoCaptureBackend = QString::fromStdString(CoreSettingsGetStringValue(SettingsID::CoreOverlay_GbCameraVideoCaptureBackend1));
    const int saveFilenameFormat = CoreSettingsGetIntValue(SettingsID::CoreOverLay_SaveFileNameFormat);
    int siDmaDuration = CoreSettingsGetIntValue(SettingsID::CoreOverlay_SiDmaDuration);
    const bool randomizeInterrupt = CoreSettingsGetBoolValue(SettingsID::CoreOverlay_RandomizeInterrupt);
    const bool usePIFROM = CoreSettingsGetBoolValue(SettingsID::Core_PIF_Use);
    const QString ntscPifROM = QString::fromStdString(CoreSettingsGetStringValue(SettingsID::Core_PIF_NTSC));
    const QString palPifRom = QString::fromStdString(CoreSettingsGetStringValue(SettingsID::Core_PIF_PAL));
    const bool overrideGameSettings = CoreSettingsGetBoolValue(SettingsID::Core_OverrideGameSpecificSettings);

    this->coreCpuEmulatorComboBox->setCurrentIndex(cpuEmulator);
    this->coreVideoCaptureBackendComboBox->setCurrentIndex(videoCaptureBackend == "sdl3" ? 1 : 0);
    this->coreSaveFilenameFormatComboBox->setCurrentIndex(saveFilenameFormat);
    this->coreRandomizeTimingCheckBox->setChecked(randomizeInterrupt);

    this->usePifRomGroupBox->setChecked(usePIFROM);
    this->ntscPifRomLineEdit->setText(ntscPifROM);
    this->palPifRomLineEdit->setText(palPifRom);

    this->coreOverrideGameSettingsGroup->setChecked(overrideGameSettings);

    if (!overrideGameSettings)
    {
        disableExtraMem = false;
        counterFactor = 2;
        siDmaDuration = 2304;
    }

    this->coreMemorySizeComboBox->setCurrentIndex(!disableExtraMem);
    this->coreCounterFactorComboBox->setCurrentIndex(counterFactor - 1);
    this->coreSiDmaDurationSpinBox->setValue(siDmaDuration);
}

void SettingsDialog::loadGameSettings(void)
{
    this->gameGoodNameLineEdit->setText(QString::fromStdString(this->currentGameSettings.GoodName));
    this->gameMemorySizeComboBox->setCurrentIndex(!this->currentGameSettings.DisableExtraMem);
    this->gameSaveTypeComboBox->setCurrentIndex(this->currentGameSettings.SaveType);
    this->gameCounterFactorComboBox->setCurrentIndex(this->currentGameSettings.CountPerOp - 1);
    this->gameTransferPakComboBox->setCurrentIndex(this->currentGameSettings.TransferPak);
    this->gameSiDmaDurationSpinBox->setValue(this->currentGameSettings.SiDMADuration);
}

void SettingsDialog::loadGameCoreSettings(void)
{
    const bool overrideEnabled = CoreSettingsGetBoolValue(SettingsID::Game_OverrideCoreSettings, this->gameSection);
    const int cpuEmulator = CoreSettingsGetIntValue(SettingsID::Game_CPU_Emulator, this->gameSection);
    const int overclockingFactor = CoreSettingsGetIntValue(SettingsID::Game_CountPerOpDenomPot, this->gameSection);
    const bool randomizeInterrupt = CoreSettingsGetBoolValue(SettingsID::Game_RandomizeInterrupt, this->gameSection);

    gameOverrideCoreSettingsGroupBox->setChecked(overrideEnabled);
    gameCoreCpuEmulatorComboBox->setCurrentIndex(cpuEmulator);
    gameOverclockingFactorSpinBox->setValue(overclockingFactor);
    gameRandomizeTimingCheckBox->setChecked(randomizeInterrupt);
}

void SettingsDialog::loadGamePluginSettings(void)
{
    QComboBox *comboBoxArray[] = {this->gameRspPluginsComboBox, this->gameVideoPluginsComboBox,
                                   this->gameAudioPluginsComboBox, this->gameInputPluginsComboBox};
    SettingsID settingsId[] = {SettingsID::Game_RSP_Plugin, SettingsID::Game_GFX_Plugin, 
                                    SettingsID::Game_AUDIO_Plugin, SettingsID::Game_INPUT_Plugin};
    bool pluginFound[] = {false, false, false, false};
    QString pluginFileNames[4];
    QString pluginFileName;
    QString pluginName;

    QComboBox *comboBox;
    int index = 0;

    for (int i = 0; i < 4; i++)
    {
        pluginFileName = QString::fromStdString(CoreSettingsGetStringValue(settingsId[i], this->gameSection));

        if (!pluginFileName.isEmpty())
        {
            // account for full path (<v0.3.5 we used the full path)
            pluginFileName = QFileInfo(pluginFileName).fileName();
            pluginFileNames[i] = pluginFileName;
        }
    }

    for (QComboBox *comboBox : comboBoxArray)
    {
        comboBox->clear();
        comboBox->addItem("**Use Core Plugin Settings**");
    }

    for (const auto &p : this->pluginList)
    {
        index = (static_cast<int>(p.Type) - 1);

        comboBox = comboBoxArray[index];
        comboBox->addItem(QString::fromStdString(p.Name), QString::fromStdString(p.File));

        if (pluginFileNames[index] == QString::fromStdString(p.File))
        {
            comboBox->setCurrentText(QString::fromStdString(p.Name));
            pluginFound[index] = true;
        }
    }

    for (int i = 0; i < 4; i++)
    {
        comboBox = comboBoxArray[i];

        if (CoreSettingsGetStringValue(settingsId[i], this->gameSection).empty())
        { // skip empty values
            continue;
        }

        if (!pluginFound[i])
        {
            pluginName = pluginFileNames[i] + " (not found)";

            comboBox->addItem(pluginName, pluginFileNames[i]);
            comboBox->setCurrentText(pluginName);
        }
    }
}

void SettingsDialog::loadPluginSettings(void)
{
    this->commonPluginSettings(SettingsDialogAction::LoadSettings);
}

void SettingsDialog::loadDirectorySettings(void)
{
    const std::string screenshotDir = CoreSettingsGetStringValue(SettingsID::Core_ScreenshotPath);
    const std::string saveStateDir = CoreSettingsGetStringValue(SettingsID::Core_SaveStatePath);
    const std::string saveSramDir = CoreSettingsGetStringValue(SettingsID::Core_SaveSRAMPath);

    this->screenshotDirLineEdit->setText(QString::fromStdString(screenshotDir));
    this->saveStateDirLineEdit->setText(QString::fromStdString(saveStateDir));
    this->saveSramDirLineEdit->setText(QString::fromStdString(saveSramDir));
}

void SettingsDialog::load64DDSettings(void)
{
    const std::string japaneseIPLRom = CoreSettingsGetStringValue(SettingsID::Core_64DD_JapaneseIPL);
    const std::string americanIPlRom = CoreSettingsGetStringValue(SettingsID::Core_64DD_AmericanIPL);
    const std::string developmentIPLRom = CoreSettingsGetStringValue(SettingsID::Core_64DD_DevelopmentIPL);
    const int saveDiskFormat = CoreSettingsGetIntValue(SettingsID::Core_64DD_SaveDiskFormat);

    this->japaneseIPLRomLineEdit->setText(QString::fromStdString(japaneseIPLRom));
    this->americanIPLRomLineEdit->setText(QString::fromStdString(americanIPlRom));
    this->developmentIPLRomLineEdit->setText(QString::fromStdString(developmentIPLRom));
    this->diskSaveTypeComboBox->setCurrentIndex(saveDiskFormat);
}

void SettingsDialog::loadHotkeySettings(void)
{
    this->commonHotkeySettings(SettingsDialogAction::LoadSettings);
}

void SettingsDialog::loadInterfaceGeneralSettings(void)
{
    // find stylesheets and add them to the UI
    QString directory;
    directory = QString::fromStdString(CoreGetSharedDataDirectory().string());
    directory += CORE_DIR_SEPERATOR_STR;
    directory += "Styles";
    directory += CORE_DIR_SEPERATOR_STR;

    QStringList filter;
    filter << "*.qss";

    QDirIterator stylesDirectoryIter(directory, filter, QDir::Files, QDirIterator::NoIteratorFlags);
    while (stylesDirectoryIter.hasNext())
    {
        QFileInfo fileInfo(stylesDirectoryIter.next());
        this->themeComboBox->addItem(fileInfo.fileName());
    }

#ifdef _WIN32
    this->themeComboBox->insertItem(1,"Windows Vista");
#endif

    // select currently chosen theme in UI
    this->themeComboBox->setCurrentText(QString::fromStdString(CoreSettingsGetStringValue(SettingsID::GUI_Theme)));
    this->iconThemeComboBox->setCurrentText(QString::fromStdString(CoreSettingsGetStringValue(SettingsID::GUI_IconTheme)));
#ifdef UPDATER
    this->checkForUpdatesCheckBox->setChecked(CoreSettingsGetBoolValue(SettingsID::GUI_CheckForUpdates));
#endif // UPDATER
}

void SettingsDialog::loadInterfaceEmulationSettings(void)
{
    this->pauseEmulationOnFocusCheckbox->setChecked(CoreSettingsGetBoolValue(SettingsID::GUI_PauseEmulationOnFocusLoss));
    this->resumeEmulationOnFocusCheckBox->setChecked(CoreSettingsGetBoolValue(SettingsID::GUI_ResumeEmulationOnFocus));
    this->hideCursorCheckBox->setChecked(CoreSettingsGetBoolValue(SettingsID::GUI_HideCursorInEmulation));
    this->hideCursorFullscreenCheckBox->setChecked(CoreSettingsGetBoolValue(SettingsID::GUI_HideCursorInFullscreenEmulation));
    this->automaticFullscreenCheckbox->setChecked(CoreSettingsGetBoolValue(SettingsID::GUI_AutomaticFullscreen));
    this->confirmDragDropCheckBox->setChecked(CoreSettingsGetBoolValue(SettingsID::GUI_ConfirmDragDrop));
    this->confirmExitWhileInGameCheckBox->setChecked(CoreSettingsGetBoolValue(SettingsID::GUI_ConfirmExitWhileInGame));
    this->statusBarMessageDurationSpinBox->setValue(CoreSettingsGetIntValue(SettingsID::GUI_StatusbarMessageDuration));
    this->openglTypeComboBox->setCurrentIndex(CoreSettingsGetBoolValue(SettingsID::GUI_OpenGLES));

}

void SettingsDialog::loadInterfaceRomBrowserSettings(void)
{
    this->searchSubDirectoriesCheckbox->setChecked(CoreSettingsGetBoolValue(SettingsID::RomBrowser_Recursive));
    this->romSearchLimitSpinBox->setValue(CoreSettingsGetIntValue(SettingsID::RomBrowser_MaxItems));
}

void SettingsDialog::loadInterfaceLogSettings(void)
{
    this->showVerboseLogMessagesCheckBox->setChecked(CoreSettingsGetBoolValue(SettingsID::GUI_ShowVerboseLogMessages));
}

void SettingsDialog::loadInterfaceOSDSettings(void)
{
    this->osdEnabledCheckBox->setChecked(CoreSettingsGetBoolValue(SettingsID::GUI_OnScreenDisplayEnabled));
    this->osdLocationComboBox->setCurrentIndex(CoreSettingsGetIntValue(SettingsID::GUI_OnScreenDisplayLocation));
    this->osdVerticalPaddingSpinBox->setValue(CoreSettingsGetIntValue(SettingsID::GUI_OnScreenDisplayPaddingY));
    this->osdHorizontalPaddingSpinBox->setValue(CoreSettingsGetIntValue(SettingsID::GUI_OnScreenDisplayPaddingX));
    this->osdDurationSpinBox->setValue(CoreSettingsGetIntValue(SettingsID::GUI_OnScreenDisplayDuration));

    std::vector<int> backgroundColor = CoreSettingsGetIntListValue(SettingsID::GUI_OnScreenDisplayBackgroundColor);
    std::vector<int> textColor = CoreSettingsGetIntListValue(SettingsID::GUI_OnScreenDisplayTextColor);
    if (backgroundColor.size() == 4)
    {
        this->currentBackgroundColor = QColor(backgroundColor.at(0), backgroundColor.at(1), 
                                              backgroundColor.at(2), backgroundColor.at(3));
        this->chooseColor(this->changeBackgroundColorButton, &this->currentBackgroundColor, true);
    }
    if (textColor.size() == 4)
    {
        this->currentTextColor = QColor(textColor.at(0), textColor.at(1), textColor.at(2), textColor.at(3));
        this->chooseColor(this->changeTextColorButton, &this->currentTextColor, true);
    }
}

void SettingsDialog::loadInterfaceNetplaySettings(void)
{
    // TODO: maybe add initialize functions for each tab?
    static bool initialized = false;
    if (!initialized)
    { // set regexp for nickname
        QRegularExpression re(NETPLAYCOMMON_NICKNAME_REGEX);
        this->netplayNicknameLineEdit->setValidator(new QRegularExpressionValidator(re, this));
        initialized = true;
    }

    this->netplayNicknameLineEdit->setText(QString::fromStdString(CoreSettingsGetStringValue(SettingsID::Netplay_Nickname)));
    this->netplayServerUrlLineEdit->setText(QString::fromStdString(CoreSettingsGetStringValue(SettingsID::Netplay_ServerJsonUrl)));
}

void SettingsDialog::loadDefaultCoreSettings(void)
{
    bool disableExtraMem = CoreSettingsGetDefaultBoolValue(SettingsID::CoreOverlay_DisableExtraMem);
    int counterFactor = CoreSettingsGetDefaultIntValue(SettingsID::CoreOverlay_CountPerOp);
    const int cpuEmulator = CoreSettingsGetDefaultIntValue(SettingsID::CoreOverlay_CPU_Emulator);
    const QString videoCaptureBackend = QString::fromStdString(CoreSettingsGetDefaultStringValue(SettingsID::CoreOverlay_GbCameraVideoCaptureBackend1));
    int siDmaDuration = CoreSettingsGetDefaultIntValue(SettingsID::CoreOverlay_SiDmaDuration);
    const int saveFilenameFormat = CoreSettingsGetDefaultIntValue(SettingsID::CoreOverLay_SaveFileNameFormat);
    const bool randomizeInterrupt = CoreSettingsGetDefaultBoolValue(SettingsID::CoreOverlay_RandomizeInterrupt);
    const bool usePIFROM = CoreSettingsGetDefaultBoolValue(SettingsID::Core_PIF_Use);
    const QString ntscPifROM = QString::fromStdString(CoreSettingsGetDefaultStringValue(SettingsID::Core_PIF_NTSC));
    const QString palPifRom = QString::fromStdString(CoreSettingsGetDefaultStringValue(SettingsID::Core_PIF_PAL));
    const bool overrideGameSettings = CoreSettingsGetDefaultBoolValue(SettingsID::Core_OverrideGameSpecificSettings);

    this->coreCpuEmulatorComboBox->setCurrentIndex(cpuEmulator);
    this->coreVideoCaptureBackendComboBox->setCurrentIndex(videoCaptureBackend == "sdl3" ? 1 : 0);
    this->coreSaveFilenameFormatComboBox->setCurrentIndex(saveFilenameFormat);
    this->coreRandomizeTimingCheckBox->setChecked(randomizeInterrupt);

    this->usePifRomGroupBox->setChecked(usePIFROM);
    this->ntscPifRomLineEdit->setText(ntscPifROM);
    this->palPifRomLineEdit->setText(palPifRom);

    this->coreOverrideGameSettingsGroup->setChecked(overrideGameSettings);

    if (!this->coreOverrideGameSettingsGroup->isChecked())
    {
        disableExtraMem = false;
        counterFactor = 2;
        siDmaDuration = 2304;
    }

    this->coreMemorySizeComboBox->setCurrentIndex(!disableExtraMem);
    this->coreCounterFactorComboBox->setCurrentIndex(counterFactor - 1);
    this->coreSiDmaDurationSpinBox->setValue(siDmaDuration);
}

void SettingsDialog::loadDefaultGameSettings(void)
{
    this->gameGoodNameLineEdit->setText(QString::fromStdString(this->defaultGameSettings.GoodName));
    this->gameMemorySizeComboBox->setCurrentIndex(!this->defaultGameSettings.DisableExtraMem);
    this->gameSaveTypeComboBox->setCurrentIndex(this->defaultGameSettings.SaveType);
    this->gameCounterFactorComboBox->setCurrentIndex(this->defaultGameSettings.CountPerOp - 1);
    this->gameTransferPakComboBox->setCurrentIndex(this->defaultGameSettings.TransferPak);
    this->gameSiDmaDurationSpinBox->setValue(this->defaultGameSettings.SiDMADuration);
}

void SettingsDialog::loadDefaultGameCoreSettings(void)
{
    this->gameOverrideCoreSettingsGroupBox->setChecked(CoreSettingsGetDefaultBoolValue(SettingsID::Game_OverrideCoreSettings));
    this->gameCoreCpuEmulatorComboBox->setCurrentIndex(CoreSettingsGetDefaultIntValue(SettingsID::Game_CPU_Emulator));
    this->gameOverclockingFactorSpinBox->setValue(CoreSettingsGetDefaultIntValue(SettingsID::Game_CountPerOpDenomPot));
    this->gameRandomizeTimingCheckBox->setChecked(CoreSettingsGetDefaultBoolValue(SettingsID::Game_RandomizeInterrupt));
}

void SettingsDialog::loadDefaultGamePluginSettings(void)
{
    QComboBox *comboBoxArray[] = {this->gameVideoPluginsComboBox, this->gameAudioPluginsComboBox,
                                   this->gameInputPluginsComboBox, this->gameRspPluginsComboBox};

    for (QComboBox *comboBox : comboBoxArray)
    {
        comboBox->setCurrentIndex(0);
    }
}

void SettingsDialog::loadDefaultPluginSettings(void)
{
    this->commonPluginSettings(SettingsDialogAction::LoadDefaultSettings);
}

void SettingsDialog::loadDefaultDirectorySettings(void)
{
    this->screenshotDirLineEdit->setText(QString::fromStdString(CoreSettingsGetDefaultStringValue(SettingsID::Core_ScreenshotPath)));
    this->saveStateDirLineEdit->setText(QString::fromStdString(CoreSettingsGetDefaultStringValue(SettingsID::Core_SaveStatePath)));
    this->saveSramDirLineEdit->setText(QString::fromStdString(CoreSettingsGetDefaultStringValue(SettingsID::Core_SaveSRAMPath)));
}

void SettingsDialog::loadDefault64DDSettings(void)
{
    this->japaneseIPLRomLineEdit->setText(QString::fromStdString(CoreSettingsGetDefaultStringValue(SettingsID::Core_64DD_JapaneseIPL)));
    this->americanIPLRomLineEdit->setText(QString::fromStdString(CoreSettingsGetDefaultStringValue(SettingsID::Core_64DD_AmericanIPL)));
    this->developmentIPLRomLineEdit->setText(QString::fromStdString(CoreSettingsGetDefaultStringValue(SettingsID::Core_64DD_DevelopmentIPL)));
    this->diskSaveTypeComboBox->setCurrentIndex(CoreSettingsGetDefaultIntValue(SettingsID::Core_64DD_SaveDiskFormat));
}

void SettingsDialog::loadDefaultHotkeySettings(void)
{
    this->commonHotkeySettings(SettingsDialogAction::LoadDefaultSettings);
}

void SettingsDialog::loadDefaultInterfaceGeneralSettings(void)
{
    this->themeComboBox->setCurrentText(QString::fromStdString(CoreSettingsGetDefaultStringValue(SettingsID::GUI_Theme)));
    this->iconThemeComboBox->setCurrentText(QString::fromStdString(CoreSettingsGetDefaultStringValue(SettingsID::GUI_IconTheme)));
#ifdef UPDATER
    this->checkForUpdatesCheckBox->setChecked(CoreSettingsGetDefaultBoolValue(SettingsID::GUI_CheckForUpdates));
#endif // UPDATER
}

void SettingsDialog::loadDefaultInterfaceEmulationSettings(void)
{
    this->pauseEmulationOnFocusCheckbox->setChecked(CoreSettingsGetDefaultBoolValue(SettingsID::GUI_PauseEmulationOnFocusLoss));
    this->resumeEmulationOnFocusCheckBox->setChecked(CoreSettingsGetDefaultBoolValue(SettingsID::GUI_ResumeEmulationOnFocus));
    this->hideCursorCheckBox->setChecked(CoreSettingsGetDefaultBoolValue(SettingsID::GUI_HideCursorInEmulation));
    this->hideCursorFullscreenCheckBox->setChecked(CoreSettingsGetDefaultBoolValue(SettingsID::GUI_HideCursorInFullscreenEmulation));
    this->automaticFullscreenCheckbox->setChecked(CoreSettingsGetDefaultBoolValue(SettingsID::GUI_AutomaticFullscreen));
    this->confirmDragDropCheckBox->setChecked(CoreSettingsGetDefaultBoolValue(SettingsID::GUI_ConfirmDragDrop));
    this->confirmExitWhileInGameCheckBox->setChecked(CoreSettingsGetDefaultBoolValue(SettingsID::GUI_ConfirmExitWhileInGame));
    this->statusBarMessageDurationSpinBox->setValue(CoreSettingsGetDefaultIntValue(SettingsID::GUI_StatusbarMessageDuration));
    this->openglTypeComboBox->setCurrentIndex(CoreSettingsGetDefaultBoolValue(SettingsID::GUI_OpenGLES));

}

void SettingsDialog::loadDefaultInterfaceRomBrowserSettings(void)
{
    this->searchSubDirectoriesCheckbox->setChecked(CoreSettingsGetDefaultBoolValue(SettingsID::RomBrowser_Recursive));
    this->romSearchLimitSpinBox->setValue(CoreSettingsGetDefaultIntValue(SettingsID::RomBrowser_MaxItems));
}

void SettingsDialog::loadDefaultInterfaceLogSettings(void)
{
    this->showVerboseLogMessagesCheckBox->setChecked(CoreSettingsGetDefaultBoolValue(SettingsID::GUI_ShowVerboseLogMessages));
}

void SettingsDialog::loadDefaultInterfaceOSDSettings(void)
{
    this->osdEnabledCheckBox->setChecked(CoreSettingsGetDefaultBoolValue(SettingsID::GUI_OnScreenDisplayEnabled));
    this->osdLocationComboBox->setCurrentIndex(CoreSettingsGetDefaultIntValue(SettingsID::GUI_OnScreenDisplayLocation));
    this->osdVerticalPaddingSpinBox->setValue(CoreSettingsGetDefaultIntValue(SettingsID::GUI_OnScreenDisplayPaddingY));
    this->osdHorizontalPaddingSpinBox->setValue(CoreSettingsGetDefaultIntValue(SettingsID::GUI_OnScreenDisplayPaddingX));
    this->osdDurationSpinBox->setValue(CoreSettingsGetDefaultIntValue(SettingsID::GUI_OnScreenDisplayDuration));

    const std::vector<int> backgroundColor = CoreSettingsGetDefaultIntListValue(SettingsID::GUI_OnScreenDisplayBackgroundColor);
    const std::vector<int> textColor = CoreSettingsGetDefaultIntListValue(SettingsID::GUI_OnScreenDisplayTextColor);
    if (backgroundColor.size() == 4)
    {
        this->currentBackgroundColor = QColor(backgroundColor.at(0), backgroundColor.at(1), 
                                              backgroundColor.at(2), backgroundColor.at(3));
        this->chooseColor(this->changeBackgroundColorButton, &this->currentBackgroundColor, true);
    }
    if (textColor.size() == 4)
    {
        this->currentTextColor = QColor(textColor.at(0), textColor.at(1), textColor.at(2), textColor.at(3));
        this->chooseColor(this->changeTextColorButton, &this->currentTextColor, true);
    }
}

void SettingsDialog::loadDefaultInterfaceNetplaySettings(void)
{
    this->netplayNicknameLineEdit->setText(QString::fromStdString(CoreSettingsGetDefaultStringValue(SettingsID::Netplay_Nickname)));
    this->netplayServerUrlLineEdit->setText(QString::fromStdString(CoreSettingsGetDefaultStringValue(SettingsID::Netplay_ServerJsonUrl)));
}

void SettingsDialog::saveSettings(void)
{
    this->saveCoreSettings();
    if (this->showGameSettings)
    {
        // clean 'game settings'
        CoreSettingsDeleteSection(this->gameSection);
        this->saveGameSettings();
        this->saveGameCoreSettings();
        this->saveGamePluginSettings();
    }
    this->savePluginSettings();
    this->saveDirectorySettings();
    this->save64DDSettings();
    this->saveHotkeySettings();
    this->saveInterfaceGeneralSettings();
    this->saveInterfaceEmulationSettings();
    this->saveVRSettings();
#ifdef RMG_XR
    if (xrCaptureHotkey) XRCaptureSettings::SetShortcutEnabled(xrCaptureHotkey->isChecked());
#endif
    this->saveInterfaceRomBrowserSettings();
    this->saveInterfaceLogSettings();
    this->saveInterfaceOSDSettings();
    this->saveInterfaceNetplaySettings();
    CoreSettingsSave();
}

void SettingsDialog::saveCoreSettings(void)
{
    bool disableExtraMem = (this->coreMemorySizeComboBox->currentIndex() == 0);
    int counterFactor = this->coreCounterFactorComboBox->currentIndex() + 1;
    const int cpuEmulator = this->coreCpuEmulatorComboBox->currentIndex();
    const int videoCaptureBackend = this->coreVideoCaptureBackendComboBox->currentIndex();
    const int saveFilenameFormat = this->coreSaveFilenameFormatComboBox->currentIndex();
    int siDmaDuration = this->coreSiDmaDurationSpinBox->value();
    const bool randomizeInterrupt = this->coreRandomizeTimingCheckBox->isChecked();
    const bool usePIF = this->usePifRomGroupBox->isChecked();
    const QString ntscPifROM = this->ntscPifRomLineEdit->text();
    const QString palPifROM = this->palPifRomLineEdit->text();
    const bool overrideGameSettings = this->coreOverrideGameSettingsGroup->isChecked();

    CoreSettingsSetValue(SettingsID::CoreOverlay_CPU_Emulator, cpuEmulator);
    CoreSettingsSetValue(SettingsID::CoreOverlay_GbCameraVideoCaptureBackend1, std::string((videoCaptureBackend == 1) ? "sdl3" : ""));
    CoreSettingsSetValue(SettingsID::CoreOverLay_SaveFileNameFormat, saveFilenameFormat);
    CoreSettingsSetValue(SettingsID::CoreOverlay_RandomizeInterrupt, randomizeInterrupt);
    CoreSettingsSetValue(SettingsID::Core_PIF_Use, usePIF);
    CoreSettingsSetValue(SettingsID::Core_PIF_NTSC, ntscPifROM.toStdString());
    CoreSettingsSetValue(SettingsID::Core_PIF_PAL, palPifROM.toStdString());
    CoreSettingsSetValue(SettingsID::Core_OverrideGameSpecificSettings, overrideGameSettings);

    if (!overrideGameSettings)
    {
        disableExtraMem = false;
        counterFactor = 0;
        siDmaDuration = -1;
    }

    CoreSettingsSetValue(SettingsID::CoreOverlay_DisableExtraMem, disableExtraMem);
    CoreSettingsSetValue(SettingsID::CoreOverlay_CountPerOp, counterFactor);
    CoreSettingsSetValue(SettingsID::CoreOverlay_SiDmaDuration, siDmaDuration);
}

void SettingsDialog::saveGameSettings(void)
{
    const bool disableExtraMem = this->gameMemorySizeComboBox->currentIndex() == 0;
    const int saveType = this->gameSaveTypeComboBox->currentIndex();
    const int countPerOp = this->gameCounterFactorComboBox->currentIndex() + 1;
    const bool transferPak = this->gameTransferPakComboBox->currentIndex() != 0;
    const int siDmaDuration = this->gameSiDmaDurationSpinBox->value();

    if ((this->defaultGameSettings.DisableExtraMem != disableExtraMem) ||
        (this->defaultGameSettings.SaveType != saveType) ||
        (this->defaultGameSettings.CountPerOp != countPerOp) ||
        (this->defaultGameSettings.TransferPak != transferPak) ||
        (this->defaultGameSettings.SiDMADuration != siDmaDuration))
    {
        CoreSettingsSetValue(SettingsID::Game_OverrideSettings, this->gameSection, true);
        CoreSettingsSetValue(SettingsID::Game_TransferPak, this->gameSection, transferPak);
        CoreSettingsSetValue(SettingsID::Game_DisableExtraMem, this->gameSection, disableExtraMem);
        CoreSettingsSetValue(SettingsID::Game_SaveType, this->gameSection, saveType);
        CoreSettingsSetValue(SettingsID::Game_CountPerOp, this->gameSection, countPerOp);
        CoreSettingsSetValue(SettingsID::Game_SiDmaDuration, this->gameSection, siDmaDuration);
    }

    // update cache when needed
    if (!this->currentGameFile.isEmpty())
    {
        CoreRomSettings romSettings = this->currentGameSettings;
        romSettings.SaveType = saveType;
        romSettings.DisableExtraMem = disableExtraMem;
        romSettings.CountPerOp = countPerOp;
        romSettings.TransferPak = transferPak;
        romSettings.SiDMADuration = siDmaDuration;
        CoreUpdateCachedRomHeaderAndSettings(this->currentGameFile.toStdU32String(), this->currentGameType, this->currentGameHeader, this->defaultGameSettings, romSettings);
    }
}

void SettingsDialog::saveGameCoreSettings(void)
{
    const bool overrideEnabled = gameOverrideCoreSettingsGroupBox->isChecked();
    const int cpuEmulator = gameCoreCpuEmulatorComboBox->currentIndex();
    const int overclockingFactor = gameOverclockingFactorSpinBox->value();
    const bool randomizeInterrupt = gameRandomizeTimingCheckBox->isChecked();

    const bool defaultOverrideEnabled = CoreSettingsGetDefaultBoolValue(SettingsID::Game_OverrideCoreSettings);
    const int defaultCpuEmulator = CoreSettingsGetDefaultIntValue(SettingsID::Game_CPU_Emulator);
    const int defaultoverclockingFactor = CoreSettingsGetDefaultIntValue(SettingsID::Game_CountPerOpDenomPot);
    const bool defaultRandomizeInterrupt = CoreSettingsGetDefaultBoolValue(SettingsID::Game_RandomizeInterrupt);

    if ((defaultOverrideEnabled != overrideEnabled) ||
        (defaultCpuEmulator != cpuEmulator) ||
        (defaultoverclockingFactor != overclockingFactor) ||
        (defaultRandomizeInterrupt != randomizeInterrupt))
    {
        CoreSettingsSetValue(SettingsID::Game_OverrideCoreSettings, this->gameSection, overrideEnabled);
        CoreSettingsSetValue(SettingsID::Game_CPU_Emulator, this->gameSection, cpuEmulator);
        CoreSettingsSetValue(SettingsID::Game_CountPerOpDenomPot, this->gameSection, overclockingFactor);
        CoreSettingsSetValue(SettingsID::Game_RandomizeInterrupt, this->gameSection, randomizeInterrupt);
    }
}

void SettingsDialog::saveGamePluginSettings(void)
{
    QComboBox *comboBoxArray[] = {this->gameVideoPluginsComboBox, this->gameAudioPluginsComboBox,
                                   this->gameInputPluginsComboBox, this->gameRspPluginsComboBox};
    SettingsID settingsIdArray[] = {SettingsID::Game_GFX_Plugin, SettingsID::Game_AUDIO_Plugin,
                                     SettingsID::Game_INPUT_Plugin, SettingsID::Game_RSP_Plugin};
    QComboBox *comboBox;
    SettingsID id;

    for (int i = 0; i < 4; i++)
    {
        comboBox = comboBoxArray[i];
        id = settingsIdArray[i];

        if (comboBox->currentIndex() != 0)
        {
            CoreSettingsSetValue(id, this->gameSection, comboBox->currentData().toString().toStdString());
        }
    }
}

void SettingsDialog::savePluginSettings(void)
{
    QComboBox *comboBoxArray[] = {this->videoPluginsComboBox, this->audioPluginsComboBox, this->inputPluginsComboBox,
                                   this->rspPluginsComboBox};
    SettingsID settings[] = {SettingsID::Core_GFX_Plugin, SettingsID::Core_AUDIO_Plugin, 
                                SettingsID::Core_INPUT_Plugin, SettingsID::Core_RSP_Plugin};
    QComboBox *comboBox;
    SettingsID settingId;

    for (int i = 0; i < 4; i++)
    {
        comboBox = comboBoxArray[i];
        settingId = settings[i];

        CoreSettingsSetValue(settingId, comboBox->currentData().toString().toStdString());
    }
}

void SettingsDialog::saveDirectorySettings(void)
{
    CoreSettingsSetValue(SettingsID::Core_ScreenshotPath, this->screenshotDirLineEdit->text().toStdString());
    CoreSettingsSetValue(SettingsID::Core_SaveStatePath, this->saveStateDirLineEdit->text().toStdString());
    CoreSettingsSetValue(SettingsID::Core_SaveSRAMPath, this->saveSramDirLineEdit->text().toStdString());
}

void SettingsDialog::save64DDSettings(void)
{
    CoreSettingsSetValue(SettingsID::Core_64DD_JapaneseIPL, this->japaneseIPLRomLineEdit->text().toStdString());
    CoreSettingsSetValue(SettingsID::Core_64DD_AmericanIPL, this->americanIPLRomLineEdit->text().toStdString());
    CoreSettingsSetValue(SettingsID::Core_64DD_DevelopmentIPL, this->developmentIPLRomLineEdit->text().toStdString());
    CoreSettingsSetValue(SettingsID::Core_64DD_SaveDiskFormat, this->diskSaveTypeComboBox->currentIndex());
}

void SettingsDialog::saveHotkeySettings(void)
{
    this->commonHotkeySettings(SettingsDialogAction::SaveSettings);
}

void SettingsDialog::saveInterfaceGeneralSettings(void)
{
    CoreSettingsSetValue(SettingsID::GUI_Theme, this->themeComboBox->currentText().toStdString());
    CoreSettingsSetValue(SettingsID::GUI_IconTheme, this->iconThemeComboBox->currentText().toStdString());
#ifdef UPDATER
    CoreSettingsSetValue(SettingsID::GUI_CheckForUpdates, this->checkForUpdatesCheckBox->isChecked());
#endif // UPDATER
}

void SettingsDialog::saveInterfaceEmulationSettings(void)
{
    CoreSettingsSetValue(SettingsID::GUI_HideCursorInEmulation, this->hideCursorCheckBox->isChecked());
    CoreSettingsSetValue(SettingsID::GUI_HideCursorInFullscreenEmulation, this->hideCursorFullscreenCheckBox->isChecked());
    CoreSettingsSetValue(SettingsID::GUI_PauseEmulationOnFocusLoss, this->pauseEmulationOnFocusCheckbox->isChecked());
    CoreSettingsSetValue(SettingsID::GUI_ResumeEmulationOnFocus, this->resumeEmulationOnFocusCheckBox->isChecked());
    CoreSettingsSetValue(SettingsID::GUI_AutomaticFullscreen, this->automaticFullscreenCheckbox->isChecked());
    CoreSettingsSetValue(SettingsID::GUI_ConfirmDragDrop, this->confirmDragDropCheckBox->isChecked());
    CoreSettingsSetValue(SettingsID::GUI_ConfirmExitWhileInGame, this->confirmExitWhileInGameCheckBox->isChecked());
    CoreSettingsSetValue(SettingsID::GUI_StatusbarMessageDuration, this->statusBarMessageDurationSpinBox->value());
    CoreSettingsSetValue(SettingsID::GUI_OpenGLES, this->openglTypeComboBox->currentIndex() == 1);

}

void SettingsDialog::saveInterfaceRomBrowserSettings(void)
{
    CoreSettingsSetValue(SettingsID::RomBrowser_Recursive, this->searchSubDirectoriesCheckbox->isChecked());
    CoreSettingsSetValue(SettingsID::RomBrowser_MaxItems, this->romSearchLimitSpinBox->value());
}

void SettingsDialog::saveInterfaceLogSettings(void)
{
    CoreSettingsSetValue(SettingsID::GUI_ShowVerboseLogMessages, this->showVerboseLogMessagesCheckBox->isChecked());
}

void SettingsDialog::saveInterfaceOSDSettings(void)
{
    CoreSettingsSetValue(SettingsID::GUI_OnScreenDisplayEnabled, this->osdEnabledCheckBox->isChecked());
    CoreSettingsSetValue(SettingsID::GUI_OnScreenDisplayLocation, this->osdLocationComboBox->currentIndex());
    CoreSettingsSetValue(SettingsID::GUI_OnScreenDisplayPaddingY, this->osdVerticalPaddingSpinBox->value());
    CoreSettingsSetValue(SettingsID::GUI_OnScreenDisplayPaddingX, this->osdHorizontalPaddingSpinBox->value());
    CoreSettingsSetValue(SettingsID::GUI_OnScreenDisplayDuration, this->osdDurationSpinBox->value());
    CoreSettingsSetValue(SettingsID::GUI_OnScreenDisplayBackgroundColor, std::vector<int>({ this->currentBackgroundColor.red(),
                                                                                            this->currentBackgroundColor.green(),
                                                                                            this->currentBackgroundColor.blue(),
                                                                                            this->currentBackgroundColor.alpha()
                                                                                           }));
    CoreSettingsSetValue(SettingsID::GUI_OnScreenDisplayTextColor, std::vector<int>({ this->currentTextColor.red(),
                                                                                      this->currentTextColor.green(),
                                                                                      this->currentTextColor.blue(),
                                                                                      this->currentTextColor.alpha()
                                                                                    }));
}

void SettingsDialog::saveInterfaceNetplaySettings(void)
{
    CoreSettingsSetValue(SettingsID::Netplay_Nickname, this->netplayNicknameLineEdit->text().toStdString());
    CoreSettingsSetValue(SettingsID::Netplay_ServerJsonUrl, this->netplayServerUrlLineEdit->text().toStdString());
}

void SettingsDialog::commonHotkeySettings(SettingsDialogAction action)
{
    struct keybinding
    {
        KeybindButton* button;
        SettingsID settingId;
    };

    std::vector<keybinding> keybindings;

    std::vector<keybinding> keybindings_System =
    {
        { this->startRomKeyButton, SettingsID::KeyBinding_StartROM },
        { this->startComboKeyButton, SettingsID::KeyBinding_StartCombo },
        { this->shutdownKeyButton, SettingsID::KeyBinding_Shutdown },
        { this->refreshRomListKeyButton, SettingsID::KeyBinding_RefreshROMList },
        { this->exitKeyButton, SettingsID::KeyBinding_Exit },
        { this->softResetKeyButton, SettingsID::KeyBinding_SoftReset },
        { this->hardResetKeyButton, SettingsID::KeyBinding_HardReset },
        { this->pauseKeyButton, SettingsID::KeyBinding_Resume },
        { this->generateBitmapKeyButton, SettingsID::KeyBinding_Screenshot },
        { this->limitFPSKeyButton, SettingsID::KeyBinding_LimitFPS },
        { this->saveStateKeyButton, SettingsID::KeyBinding_SaveState },
        { this->saveAsKeyButton, SettingsID::KeyBinding_SaveAs },
        { this->loadStateKeyButton, SettingsID::KeyBinding_LoadState },
        { this->loadKeyButton, SettingsID::KeyBinding_Load },
        { this->cheatsKeyButton, SettingsID::KeyBinding_Cheats },
        { this->gsButtonKeyButton, SettingsID::KeyBinding_GSButton },
    };

    std::vector<keybinding> keybindings_SpeedFactor =
    {
        { this->speedFactor25KeyButton, SettingsID::KeyBinding_SpeedFactor25 },
        { this->speedFactor50KeyButton, SettingsID::KeyBinding_SpeedFactor50 },
        { this->speedFactor75KeyButton, SettingsID::KeyBinding_SpeedFactor75 },
        { this->speedFactor100KeyButton, SettingsID::KeyBinding_SpeedFactor100 },
        { this->speedFactor125KeyButton, SettingsID::KeyBinding_SpeedFactor125 },
        { this->speedFactor150KeyButton, SettingsID::KeyBinding_SpeedFactor150 },
        { this->speedFactor175KeyButton, SettingsID::KeyBinding_SpeedFactor175 },
        { this->speedFactor200KeyButton, SettingsID::KeyBinding_SpeedFactor200 },
        { this->speedFactor225KeyButton, SettingsID::KeyBinding_SpeedFactor225 },
        { this->speedFactor250KeyButton, SettingsID::KeyBinding_SpeedFactor250 },
        { this->speedFactor275KeyButton, SettingsID::KeyBinding_SpeedFactor275 },
        { this->speedFactor300KeyButton, SettingsID::KeyBinding_SpeedFactor300 },
    };

    std::vector<keybinding> keybindings_CurrentSaveState =
    {
        { this->saveState0KeyButton, SettingsID::KeyBinding_SaveStateSlot0 },
        { this->saveState1KeyButton, SettingsID::KeyBinding_SaveStateSlot1 },
        { this->saveState2KeyButton, SettingsID::KeyBinding_SaveStateSlot2 },
        { this->saveState3KeyButton, SettingsID::KeyBinding_SaveStateSlot3 },
        { this->saveState4KeyButton, SettingsID::KeyBinding_SaveStateSlot4 },
        { this->saveState5KeyButton, SettingsID::KeyBinding_SaveStateSlot5 },
        { this->saveState6KeyButton, SettingsID::KeyBinding_SaveStateSlot6 },
        { this->saveState7KeyButton, SettingsID::KeyBinding_SaveStateSlot7 },
        { this->saveState8KeyButton, SettingsID::KeyBinding_SaveStateSlot8 },
        { this->saveState9KeyButton, SettingsID::KeyBinding_SaveStateSlot9 },
    };

    std::vector<keybinding> keybindings_Audio =
    {
        { this->increaseVolumeKeyButton, SettingsID::KeyBinding_IncreaseVolume },
        { this->decreaseVolumeKeyButton, SettingsID::KeyBinding_DecreaseVolume },
        { this->muteVolumeKeyButton, SettingsID::KeyBinding_ToggleMuteVolume },
    };

    std::vector<keybinding> keybindings_Settings =
    {
        { this->graphicsSettingsKeyButton, SettingsID::KeyBinding_GraphicsSettings },
        { this->audioSettingsKeyButton, SettingsID::KeyBinding_AudioSettings },
        { this->rspSettingsKeyButton, SettingsID::KeyBinding_RspSettings },
        { this->inputSettingsKeyButton, SettingsID::KeyBinding_InputSettings },
        { this->settingsKeyButton, SettingsID::KeyBinding_Settings },
    };

    std::vector<keybinding> keybindings_View =
    {
        { this->fullscreenKeyButton, SettingsID::KeyBinding_Fullscreen },
        { this->logKeyButton, SettingsID::KeyBinding_ViewLog },
        { this->refreshRomListKeyButton, SettingsID::KeyBinding_RefreshROMList },
        { this->searchKeyButton, SettingsID::KeyBinding_ViewSearch }
    };


    if (action == SettingsDialogAction::LoadDefaultSettings)
    {
        int index = this->keybindingsMenuTabWidget->currentIndex();
        switch (index)
        {
        default:
        case 0:
            keybindings.insert(keybindings.end(), keybindings_System.begin(), keybindings_System.end());
            break;
        case 1:
            keybindings.insert(keybindings.end(), keybindings_SpeedFactor.begin(), keybindings_SpeedFactor.end());
            break;
        case 2:
            keybindings.insert(keybindings.end(), keybindings_CurrentSaveState.begin(), keybindings_CurrentSaveState.end());
            break;
        case 3:
            keybindings.insert(keybindings.end(), keybindings_Audio.begin(), keybindings_Audio.end());
            break;
        case 4:
            keybindings.insert(keybindings.end(), keybindings_Settings.begin(), keybindings_Settings.end());
            break;
        case 5:
            keybindings.insert(keybindings.end(), keybindings_View.begin(), keybindings_View.end());
            break;
        }
    }
    else
    {
        keybindings.insert(keybindings.end(), keybindings_System.begin(), keybindings_System.end());
        keybindings.insert(keybindings.end(), keybindings_SpeedFactor.begin(), keybindings_SpeedFactor.end());
        keybindings.insert(keybindings.end(), keybindings_CurrentSaveState.begin(), keybindings_CurrentSaveState.end());
        keybindings.insert(keybindings.end(), keybindings_Audio.begin(), keybindings_Audio.end());
        keybindings.insert(keybindings.end(), keybindings_Settings.begin(), keybindings_Settings.end());
        keybindings.insert(keybindings.end(), keybindings_View.begin(), keybindings_View.end());
    }

    switch (action)
    {
        default:
            break;
        case SettingsDialogAction::LoadSettings:
            this->removeDuplicateHotkeysCheckBox->setChecked(CoreSettingsGetBoolValue(SettingsID::KeyBinding_RemoveDuplicates));
            break;
        case SettingsDialogAction::LoadDefaultSettings:
            this->removeDuplicateHotkeysCheckBox->setChecked(CoreSettingsGetDefaultBoolValue(SettingsID::KeyBinding_RemoveDuplicates));
            break;
        case SettingsDialogAction::SaveSettings:
            CoreSettingsSetValue(SettingsID::KeyBinding_RemoveDuplicates, this->removeDuplicateHotkeysCheckBox->isChecked());
            break;
    }

    for (const auto& keybinding : keybindings)
    {
        switch (action)
        {
        default:
        case SettingsDialogAction::ConnectSignals:
            connect(keybinding.button, &KeybindButton::KeybindingChanged, this, &SettingsDialog::on_KeybindButton_KeybindingChanged);
            connect(keybinding.button, &KeybindButton::Clicked, this, &SettingsDialog::on_KeybindButton_Clicked);
            break;
        case SettingsDialogAction::LoadSettings:
            keybinding.button->SetText(QString::fromStdString(CoreSettingsGetStringValue(keybinding.settingId)));
            break;
        case SettingsDialogAction::LoadDefaultSettings:
            keybinding.button->SetText(QString::fromStdString(CoreSettingsGetDefaultStringValue(keybinding.settingId)));
            break;
        case SettingsDialogAction::SaveSettings:
            CoreSettingsSetValue(keybinding.settingId, keybinding.button->GetCurrentText().toStdString());
            break;
        }
    }
}

void SettingsDialog::commonPluginSettings(SettingsDialogAction action)
{
    QComboBox *comboBoxArray[] = {this->rspPluginsComboBox, this->videoPluginsComboBox, 
                                    this->audioPluginsComboBox, this->inputPluginsComboBox};
    SettingsID settingsIdArray[] = {SettingsID::Core_RSP_Plugin, SettingsID::Core_GFX_Plugin, 
                                    SettingsID::Core_AUDIO_Plugin, SettingsID::Core_INPUT_Plugin};
    bool pluginFound[] = {false, false, false, false};
    QString pluginFileNames[4];

    QComboBox *comboBox;
    QString pluginName;
    QString pluginFileName;
    int index = 0;

    // clear combobox items
    for (const auto& c : comboBoxArray)
    {
        c->clear();
    }

    for (int i = 0; i < 4; i++)
    {
        pluginFileName = action == SettingsDialogAction::LoadSettings ? 
                            QString::fromStdString(CoreSettingsGetStringValue(settingsIdArray[i])) :
                            QString::fromStdString(CoreSettingsGetDefaultStringValue(settingsIdArray[i]));

        // account for full path (<v0.3.5 we used the full path)
        pluginFileName = QFileInfo(pluginFileName).fileName();
        
        pluginFileNames[i] = pluginFileName;
    }

    for (const auto &p : this->pluginList)
    {
        index = (static_cast<int>(p.Type) - 1);
        comboBox = comboBoxArray[index];
        pluginFileName = pluginFileNames[index];
        pluginName = QString::fromStdString(p.Name);

        comboBox->addItem(pluginName, QString::fromStdString(p.File));

        if (pluginFileName == QString::fromStdString(p.File))
        {
            comboBox->setCurrentText(pluginName);
            pluginFound[index] = true;
        }
    }

    for (int i = 0; i < 4; i++)
    {
        comboBox = comboBoxArray[i];
        if (!pluginFound[i])
        {
            pluginName = pluginFileNames[i] + " (not found)";

            comboBox->addItem(pluginName, pluginFileNames[i]);
            comboBox->setCurrentText(pluginName);
        }
        else
        { // find duplicates and append filename
            for (int i = 0; i < comboBox->count(); i++)
            {
                pluginName = comboBox->itemText(i);
                bool foundDuplicate = false;
                for (int x = i + 1; x < comboBox->count(); x++)
                {
                    if (comboBox->itemText(x) == pluginName)
                    {
                        pluginFileName = QFileInfo(comboBox->itemData(x).toString()).fileName();
                        comboBox->setItemText(x, pluginName + " (" + pluginFileName + ")");
                        foundDuplicate = true;
                    }
                }
                if (foundDuplicate)
                {
                    pluginFileName = QFileInfo(comboBox->itemData(i).toString()).fileName();
                    comboBox->setItemText(i, pluginName + " (" + pluginFileName + ")");
                }
            }
        }
    }
}

void SettingsDialog::setIconsForEmulationInfoText(void)
{
    QLabel* labels[] = {
        this->infoIconLabel_0, this->infoIconLabel_1, this->infoIconLabel_2,
        this->infoIconLabel_3, this->infoIconLabel_4, this->infoIconLabel_5,
        this->infoIconLabel_7, this->infoIconLabel_6, this->infoIconLabel_8,
        this->infoIconLabel_9
    };

    QIcon infoIcon = QIcon::fromTheme("information-line");
    QPixmap infoIconPixmap = infoIcon.pixmap(16, 16);

    for (QLabel* label : labels)
    {
        label->setPixmap(infoIconPixmap);
    }
}

void SettingsDialog::hideEmulationInfoText(void)
{
    QHBoxLayout *layouts[] = {this->emulationInfoLayout_0, this->emulationInfoLayout_1, 
                                this->emulationInfoLayout_2, this->emulationInfoLayout_3,
                                this->emulationInfoLayout_9};

    for (const auto &layout : layouts)
    {
        for (int i = 0; i < layout->count(); i++)
        {
            QWidget *widget = layout->itemAt(i)->widget();
            widget->hide();
        }
    }
}

void SettingsDialog::chooseDirectory(QLineEdit *lineEdit, QString caption)
{
    QString currentDir = lineEdit->text();
    if (!QDir(currentDir).exists())
    {
        currentDir = "";
    }

    QString dir = QFileDialog::getExistingDirectory(this, caption, currentDir);
    if (dir.isEmpty())
    {
        return;
    }

    lineEdit->setText(QDir::toNativeSeparators(dir));
}

void SettingsDialog::chooseFile(QLineEdit *lineEdit, QString caption, QString filter, QStringList md5List)
{
    QString file = QFileDialog::getOpenFileName(this, caption, "", filter);
    if (file.isEmpty())
    {
        return;
    }

    if (!md5List.isEmpty())
    {
        QFile qFile(file);
        if (!qFile.open(QFile::ReadOnly))
        {
            QtMessageBox::Error(this, "Failed to open file", "QFile::open() Failed");
            return;
        }

        QCryptographicHash hash(QCryptographicHash::Algorithm::Md5);
        if (!hash.addData(&qFile))
        {
            QtMessageBox::Error(this, "MD5 hashing failed", "QCryptographicHash::addData() Failed");
            return;
        }

        QString md5Hash = QString(hash.result().toHex());

        bool hashFound = false;
        for (const QString& md5 : md5List)
        {
            if (md5Hash == md5)
            {
                hashFound = true;
                break;
            }
        }

        if (!hashFound)
        {
            QtMessageBox::Error(this, "MD5 mismatch", "Expected file with MD5: \"" + md5List.first() + "\"");
            return;
        }
    }

    lineEdit->setText(QDir::toNativeSeparators(file));
}

void SettingsDialog::chooseColor(QPushButton *pushButton, QColor *initialColor, bool skipChoice)
{
    QColor color = QColor::Invalid;

    if (skipChoice)
    {
        color = *initialColor;
    }
    else
    {
        color = QColorDialog::getColor(*initialColor, this, "", QColorDialog::ColorDialogOption::ShowAlphaChannel);
    }

    if (!color.isValid())
    {
        return;
    }

    pushButton->setStyleSheet("background-color: " + color.name());
    *initialColor = color;
}

bool SettingsDialog::applyPluginSettings(void)
{
    // attempt to apply plugin settings when emulation
    // isn't running, when it fails, show the user the error and
    // don't allow the user to save invalid settings
    if (!CoreIsEmulationPaused() && !CoreIsEmulationRunning())
    {
        if (!CoreApplyPluginSettings())
        {
            QtMessageBox::Error(this, "CoreApplyPluginSettings() Failed", QString::fromStdString(CoreGetError()));
            return false;
        }
    }
    return true;
}

void SettingsDialog::closeEvent(QCloseEvent* event)
{
    if (this->applyPluginSettings())
    {
        event->accept();
    }
    else
    {
        event->ignore();
    }
}

void SettingsDialog::timerEvent(QTimerEvent* event)
{
    this->keybindButtonTimeLeft--;

    if (this->currentKeybindButton != nullptr)
    {
        this->currentKeybindButton->SetSecondsLeft(this->keybindButtonTimeLeft);
    }

    if (this->keybindButtonTimeLeft == 0)
    {
        this->killTimer(this->keybindButtonTimerId);
        this->keybindButtonTimerId = -1;
        this->currentKeybindButton = nullptr;
    }
}

void SettingsDialog::on_buttonBox_clicked(QAbstractButton *button)
{
    QPushButton *pushButton = (QPushButton *)button;
    QPushButton *defaultButton = this->buttonBox->button(QDialogButtonBox::RestoreDefaults);
    QPushButton *cancelButton = this->buttonBox->button(QDialogButtonBox::Cancel);
    QPushButton *okButton = this->buttonBox->button(QDialogButtonBox::Ok);


    if (pushButton == cancelButton || pushButton == okButton)
    {
#ifdef RMG_XR
        if(xrHunterPanel&&!xrHunterPanel->confirmDiscardEdits())return;
#endif
        if (pushButton == okButton)
        {
            this->saveSettings();
            this->xrLiveTuningCommitted = true;

            // re-load OSD settings
            OnScreenDisplayLoadSettings();
        }

        if (!this->applyPluginSettings())
        {
            return;
        }
    }

    if (pushButton == defaultButton)
    {
        this->restoreDefaults(this->currentIndex());
    }
    else if (pushButton == cancelButton)
    {
        this->reject();
    }
    else if (pushButton == okButton)
    {
        this->accept();
    }
}

void SettingsDialog::on_changeScreenShotDirButton_clicked(void)
{
    this->chooseDirectory(this->screenshotDirLineEdit, tr("Select Screenshot Directory"));
}

void SettingsDialog::on_changeSaveStateDirButton_clicked(void)
{
    this->chooseDirectory(this->saveStateDirLineEdit, tr("Select Save (State) Directory"));
}

void SettingsDialog::on_changeSaveSramDirButton_clicked(void)
{
    this->chooseDirectory(this->saveSramDirLineEdit, tr("Select Save (SRAM) Directory"));
}

void SettingsDialog::on_changeJapaneseIPLRomPathButton_clicked(void)
{
    this->chooseFile(this->japaneseIPLRomLineEdit, tr("Open Japanese Retail 64DD IPL"), "IPL ROMs (*.n64)");
}

void SettingsDialog::on_changeAmericanIPLRomPathButton_clicked(void)
{
    this->chooseFile(this->americanIPLRomLineEdit, tr("Open American Retail 64DD IPL"), "IPL ROMs (*.n64)");
}

void SettingsDialog::on_changeDevelopmentIPLRomPathButton_clicked(void)
{
    this->chooseFile(this->developmentIPLRomLineEdit, tr("Open Japanese Development 64DD IPL"), "IPL ROMs (*.n64)");
}

void SettingsDialog::on_clearJapaneseIPLRomPathButton_clicked(void)
{
    this->japaneseIPLRomLineEdit->clear();
}

void SettingsDialog::on_clearAmericanIPLRomPathButton_clicked(void)
{
    this->americanIPLRomLineEdit->clear();
}

void SettingsDialog::on_clearDevelopmentIPLRomPathButton_clicked(void)
{
    this->developmentIPLRomLineEdit->clear();
}

void SettingsDialog::on_changeBackgroundColorButton_clicked(void)
{
    this->chooseColor(this->changeBackgroundColorButton, &this->currentBackgroundColor);
}

void SettingsDialog::on_changeTextColorButton_clicked(void)
{
    this->chooseColor(this->changeTextColorButton, &this->currentTextColor);
}

void SettingsDialog::on_KeybindButton_KeybindingChanged(KeybindButton* button)
{
    if (this->keybindButtonTimerId != -1)
    {
        this->killTimer(this->keybindButtonTimerId);
        this->keybindButtonTimerId = -1;
    }

    if (this->currentKeybindButton != nullptr)
    {
        this->currentKeybindButton->Reset();
        this->currentKeybindButton = nullptr;
    }
   
    if (!this->removeDuplicateHotkeysCheckBox->isChecked())
    {
        return;
    }

    QString text = button->GetCurrentText();
    if (text.isEmpty())
    {
        return;
    }

    QList<KeybindButton*> rombrowserKeybindButtons =
    {
        this->startRomKeyButton,
        this->startComboKeyButton,
        this->shutdownKeyButton,
        this->exitKeyButton,
        this->graphicsSettingsKeyButton,
        this->audioSettingsKeyButton,
        this->rspSettingsKeyButton,
        this->inputSettingsKeyButton,
        this->settingsKeyButton,
        this->logKeyButton,
        this->refreshRomListKeyButton,
    };

    QList<KeybindButton*> emulationKeybindButtons =
    {
        this->shutdownKeyButton,
        this->softResetKeyButton,
        this->hardResetKeyButton,
        this->pauseKeyButton,
        this->generateBitmapKeyButton,
        this->limitFPSKeyButton,
        this->speedFactor25KeyButton,
        this->speedFactor50KeyButton,
        this->speedFactor75KeyButton,
        this->speedFactor100KeyButton,
        this->speedFactor125KeyButton,
        this->speedFactor150KeyButton,
        this->speedFactor175KeyButton,
        this->speedFactor200KeyButton,
        this->speedFactor225KeyButton,
        this->speedFactor250KeyButton,
        this->speedFactor275KeyButton,
        this->speedFactor300KeyButton,
        this->saveStateKeyButton,
        this->saveAsKeyButton, 
        this->loadStateKeyButton,
        this->loadKeyButton,
        this->cheatsKeyButton, 
        this->gsButtonKeyButton,
        this->saveState0KeyButton,
        this->saveState1KeyButton,
        this->saveState2KeyButton,
        this->saveState3KeyButton,
        this->saveState4KeyButton,
        this->saveState5KeyButton,
        this->saveState6KeyButton,
        this->saveState7KeyButton,
        this->saveState8KeyButton,
        this->saveState9KeyButton,
        this->increaseVolumeKeyButton,
        this->decreaseVolumeKeyButton,
        this->muteVolumeKeyButton,
        this->exitKeyButton,
        this->graphicsSettingsKeyButton,
        this->audioSettingsKeyButton,
        this->rspSettingsKeyButton,
        this->inputSettingsKeyButton,
        this->settingsKeyButton,
        this->logKeyButton,
        this->fullscreenKeyButton,
    };

    QList<KeybindButton*> keybindButtons;

    if (rombrowserKeybindButtons.contains(button))
    {
        keybindButtons.append(rombrowserKeybindButtons);
    }
    if (emulationKeybindButtons.contains(button))
    {
        keybindButtons.append(emulationKeybindButtons);
    }

    for (KeybindButton* keybindButton : keybindButtons)
    {
        if (keybindButton != button)
        {
            if (keybindButton->GetCurrentText() == text)
            {
                keybindButton->Clear();
            }
        }
    }
}

void SettingsDialog::on_KeybindButton_Clicked(KeybindButton* button)
{
    if (this->currentKeybindButton == button)
    {
        return;
    }

    if (this->currentKeybindButton != nullptr)
    {
        this->currentKeybindButton->Reset();
        this->currentKeybindButton = nullptr;
    }

    if (this->keybindButtonTimerId != -1)
    {
        this->killTimer(this->keybindButtonTimerId);
        this->keybindButtonTimerId = -1;
    }

    this->currentKeybindButton  = button;
    this->keybindButtonTimeLeft = 5;
    this->keybindButtonTimerId  = this->startTimer(1000);

    // notify button
    this->currentKeybindButton->SetSecondsLeft(5);
}

void SettingsDialog::on_xrModeComboBox_currentIndexChanged(int index)
{
    const bool native = index==7 || (index==2 && qEnvironmentVariableIntValue("RMG_XR_DIRECT_EYES")==1);
    if(sbsGroup)sbsGroup->setVisible(index==7);
    this->xrHudPlacementComboBox->setEnabled(index==2);this->xrHudSizeSlider->setEnabled(index==2);this->xrHudOffsetXSlider->setEnabled(index==2);this->xrHudOffsetYSlider->setEnabled(index==2);this->xrHudDistanceSlider->setEnabled(index==2);
    for(auto* slider:{this->xrWorldSizeSlider,this->xrWorldXSlider,this->xrWorldYSlider,this->xrWorldDepthSlider})slider->setEnabled(native);
    this->xrHudResetButton->setEnabled(index==2);
    this->xrWorldResetButton->setEnabled(native);this->xrBackgroundGroupBox->setEnabled(native&&index!=7);
    VRNumericControls::SyncEnabled(vrTab);
#ifdef RMG_XR
    if(xrLiveTuningReady)xrModeChangedInDialog=true;
    if(canPreviewVR()&&CoreHasRomOpen())XR::SetLiveMode(index);
#endif
}

void SettingsDialog::on_xrStereoStrengthDoubleSpinBox_valueChanged(double value)
{
    const int sliderValue = static_cast<int>(std::lround(value * 100.0));
    if (this->xrStereoStrengthSlider->value() != sliderValue)
    {
        this->xrStereoStrengthSlider->setValue(sliderValue);
    }
#ifdef RMG_XR
    if (this->canPreviewVR())
    {
        XR::SetLiveStereoStrength(static_cast<float>(value));
    }
#else
    Q_UNUSED(value);
#endif // RMG_XR
}

void SettingsDialog::on_xrStereoStrengthSlider_valueChanged(int value)
{
    const double spinValue = static_cast<double>(value) / 100.0;
    if (!qFuzzyCompare(this->xrStereoStrengthDoubleSpinBox->value() + 1.0, spinValue + 1.0))
    {
        this->xrStereoStrengthDoubleSpinBox->setValue(spinValue);
    }
}

void SettingsDialog::on_xrStereoConvergenceDoubleSpinBox_valueChanged(double value)
{
    const int sliderValue = static_cast<int>(std::lround(value * 100.0));
    if (this->xrStereoConvergenceSlider->value() != sliderValue)
    {
        this->xrStereoConvergenceSlider->setValue(sliderValue);
    }
#ifdef RMG_XR
    if (this->canPreviewVR())
    {
        XR::SetLiveStereoConvergence(static_cast<float>(value));
    }
#else
    Q_UNUSED(value);
#endif // RMG_XR
}

void SettingsDialog::on_xrStereoConvergenceSlider_valueChanged(int value)
{
    const double spinValue = static_cast<double>(value) / 100.0;
    if (!qFuzzyCompare(this->xrStereoConvergenceDoubleSpinBox->value() + 1.0, spinValue + 1.0))
    {
        this->xrStereoConvergenceDoubleSpinBox->setValue(spinValue);
    }
}

void SettingsDialog::on_coreCpuEmulatorComboBox_currentIndexChanged(int index)
{
    // hide PIF ROM options when using dynamic recompiler
    // because the dynarec crashes when using a PIF ROM
    this->usePifRomGroupBox->setVisible(index != 2);
}

void SettingsDialog::on_changeNTSCPifRomButton_clicked(void)
{
    this->chooseFile(this->ntscPifRomLineEdit, tr("Open NTSC PIF ROM"), "PIF ROMs (*.rom)", { "5C124E7948ADA85DA603A522782940D0", "4921D5F2165DEE6E2496F4388C4C81DA" });
}

void SettingsDialog::on_changePALPifRomButton_clicked(void)
{
    this->chooseFile(this->palPifRomLineEdit, tr("Open PAL PIF ROM"), "PIF ROMs (*.rom)", { "D4232DC935CAD0650AC2664D52281F3A", "2B6EEC586FAA43F3462333B844834554" });
}

void SettingsDialog::previewXrWorld(){
    if(xrSaveToGame&&xrLiveTuningReady)xrSaveToGame->setText(tr("Save to per-game settings"));
 VRNumericControls::Value(xrWorldSizeValue,xrWorldSizeSlider->value()/2.);
 VRNumericControls::Value(xrWorldXValue,xrWorldXSlider->value()/100.);
 VRNumericControls::Value(xrWorldYValue,xrWorldYSlider->value()/100.);
 VRNumericControls::Value(xrWorldDepthValue,xrWorldDepthSlider->value()/100.);
 VRNumericControls::Value(xrWorldYawValue,xrWorldYawSlider->value());VRNumericControls::Value(xrWorldPitchValue,xrWorldPitchSlider->value());VRNumericControls::Value(xrWorldRollValue,xrWorldRollSlider->value());
#ifdef RMG_XR
 if(this->canPreviewVR() && (xrGameProfileMode || RMGVRSettings::ActiveProfile().empty()))
     XR::SetLiveGameCameraLock(xrGameCameraLockComboBox->currentData().toInt());
 if(this->canPreviewVR())XR::SetLiveWorldRotation(xrWorldYawSlider->value(),xrWorldPitchSlider->value(),xrWorldRollSlider->value());
 if(this->canPreviewVR())XR::SetLiveWorld(this->xrWorldSizeSlider->value()/200.f,this->xrWorldXSlider->value()/100.f,this->xrWorldYSlider->value()/100.f,this->xrWorldDepthSlider->value()/100.f);
#endif
}
void SettingsDialog::on_xrWorldSizeSlider_valueChanged(int){previewXrWorld();}
void SettingsDialog::on_xrWorldXSlider_valueChanged(int){previewXrWorld();}
void SettingsDialog::on_xrWorldYSlider_valueChanged(int){previewXrWorld();}
void SettingsDialog::on_xrWorldDepthSlider_valueChanged(int){previewXrWorld();}
void SettingsDialog::on_xrWorldResetButton_clicked(){xrWorldSizeSlider->setValue(200);xrWorldXSlider->setValue(0);xrWorldYSlider->setValue(0);xrWorldDepthSlider->setValue(0);xrWorldYawSlider->setValue(0);xrWorldPitchSlider->setValue(0);xrWorldRollSlider->setValue(0);xrGameCameraLockComboBox->setCurrentIndex(0);previewXrWorld();}
void SettingsDialog::previewXrBackground(){
    VRNumericControls::Value(xrBackgroundSizeSliderValue,xrBackgroundSizeSlider->value()/100.);
    VRNumericControls::Value(xrBackgroundHeightValue,xrBackgroundHeightSlider->value()/100.);
    VRNumericControls::Value(xrBackgroundCopiesValue,xrBackgroundCopiesSlider->value());xrBackgroundCopiesValue->setSuffix(tr(" per side (%1 total)").arg(1+2*xrBackgroundCopiesSlider->value()));
    VRNumericControls::Value(xrBackgroundParallaxValue,xrBackgroundParallaxSlider->value());
    VRNumericControls::Value(xrBackgroundDistanceSliderValue,xrBackgroundDistanceSlider->value()/100.);
    VRNumericControls::Value(xrBackgroundOffsetXSliderValue,xrBackgroundOffsetXSlider->value()/100.);
    VRNumericControls::Value(xrBackgroundOffsetYSliderValue,xrBackgroundOffsetYSlider->value()/100.);
    if(xrSaveToGame&&xrLiveTuningReady)xrSaveToGame->setText(tr("Save to per-game settings"));
#ifdef RMG_XR
    if(canPreviewVR())XR::SetLiveBackground(xrBackgroundGroupBox->isChecked()?1:0,xrBackgroundPlacementComboBox->currentIndex(),xrBackgroundSizeSlider->value()/100.f,xrBackgroundHeightSlider->value()/100.f,xrBackgroundDistanceSlider->value()/100.f,xrBackgroundOffsetXSlider->value()/100.f,xrBackgroundOffsetYSlider->value()/100.f,xrBackgroundCopiesSlider->value(),xrBackgroundParallaxSlider->value()/100.f);
#endif
}
void SettingsDialog::on_xrBackgroundGroupBox_toggled(bool){previewXrBackground();}
void SettingsDialog::on_xrBackgroundPlacementComboBox_currentIndexChanged(int){previewXrBackground();}
void SettingsDialog::on_xrBackgroundSizeSlider_valueChanged(int){syncBackgroundAspect(true);previewXrBackground();}
void SettingsDialog::on_xrBackgroundHeightSlider_valueChanged(int){syncBackgroundAspect(false);previewXrBackground();}
void SettingsDialog::syncBackgroundAspect(bool widthChanged){
    if(!xrLiveTuningReady||!xrBackgroundLockAspectCheckBox->isChecked()||!std::isfinite(xrBackgroundAspect)||xrBackgroundAspect<=0)return;
    long w=xrBackgroundSizeSlider->value(),h=xrBackgroundHeightSlider->value();
    if(widthChanged){h=std::clamp(std::lround(w/xrBackgroundAspect),long(xrBackgroundHeightSlider->minimum()),long(xrBackgroundHeightSlider->maximum()));w=std::clamp(std::lround(h*xrBackgroundAspect),long(xrBackgroundSizeSlider->minimum()),long(xrBackgroundSizeSlider->maximum()));}
    else{w=std::clamp(std::lround(h*xrBackgroundAspect),long(xrBackgroundSizeSlider->minimum()),long(xrBackgroundSizeSlider->maximum()));h=std::clamp(std::lround(w/xrBackgroundAspect),long(xrBackgroundHeightSlider->minimum()),long(xrBackgroundHeightSlider->maximum()));}
    const QSignalBlocker a(xrBackgroundSizeSlider),b(xrBackgroundHeightSlider);
    xrBackgroundSizeSlider->setValue(int(w));xrBackgroundHeightSlider->setValue(int(h));
}
void SettingsDialog::on_xrBackgroundLockAspectCheckBox_toggled(bool checked){
    if(checked)xrBackgroundAspect=double(xrBackgroundSizeSlider->value())/std::max(1,xrBackgroundHeightSlider->value());
    previewXrBackground();
}
void SettingsDialog::on_xrBackgroundCopiesSlider_valueChanged(int){previewXrBackground();}
void SettingsDialog::on_xrBackgroundParallaxSlider_valueChanged(int){previewXrBackground();}
void SettingsDialog::on_xrBackgroundDistanceSlider_valueChanged(int){previewXrBackground();}
void SettingsDialog::on_xrBackgroundOffsetXSlider_valueChanged(int){previewXrBackground();}
void SettingsDialog::on_xrBackgroundOffsetYSlider_valueChanged(int){previewXrBackground();}
void SettingsDialog::on_xrBackgroundResetButton_clicked(){
    const QSignalBlocker a(xrBackgroundSizeSlider),b(xrBackgroundDistanceSlider),c(xrBackgroundOffsetXSlider),d(xrBackgroundOffsetYSlider),e(xrBackgroundPlacementComboBox),f(xrBackgroundHeightSlider),g(xrBackgroundCopiesSlider),h(xrBackgroundParallaxSlider);
    const float defaultHeight=CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_BackgroundImageHeight);
    xrBackgroundHeightSlider->setValue(std::lround((defaultHeight>0?defaultHeight:CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_BackgroundWidth)*.75f)*100.f));
    xrBackgroundCopiesSlider->setValue(CoreSettingsGetDefaultIntValue(SettingsID::GUI_XR_BackgroundCopies));
    xrBackgroundParallaxSlider->setValue(std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_BackgroundParallax)*100.f));
    xrBackgroundPlacementComboBox->setCurrentIndex(CoreSettingsGetDefaultIntValue(SettingsID::GUI_XR_BackgroundPlacement));
    xrBackgroundSizeSlider->setValue(std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_BackgroundWidth)*100.f));
    xrBackgroundDistanceSlider->setValue(std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_BackgroundDistance)*100.f));
    xrBackgroundOffsetXSlider->setValue(std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_BackgroundOffsetX)*100.f));
    xrBackgroundOffsetYSlider->setValue(std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_BackgroundOffsetY)*100.f));
    xrBackgroundLockAspectCheckBox->setChecked(CoreSettingsGetDefaultIntValue(SettingsID::GUI_XR_BackgroundLockAspect)!=0);
    xrBackgroundAspect=double(xrBackgroundSizeSlider->value())/std::max(1,xrBackgroundHeightSlider->value());
    previewXrBackground();
}
void SettingsDialog::previewXrHud(){
    if(xrSaveToGame&&xrLiveTuningReady)xrSaveToGame->setText(tr("Save to per-game settings"));
    VRNumericControls::Value(xrHudSizeSliderValue,xrHudSizeSlider->value()/2.);
    VRNumericControls::Value(xrHudDistanceSliderValue,xrHudDistanceSlider->value()/100.);
    VRNumericControls::Value(xrHudOffsetXSliderValue,xrHudOffsetXSlider->value()/100.);
    VRNumericControls::Value(xrHudOffsetYSliderValue,xrHudOffsetYSlider->value()/100.);
#ifdef RMG_XR
    if(this->canPreviewVR())XR::SetLiveHud(this->xrHudPlacementComboBox->currentIndex(),float(this->xrHudSizeSlider->value())/100.f,float(this->xrHudDistanceSlider->value())/100.f,float(this->xrHudOffsetXSlider->value())/100.f,float(this->xrHudOffsetYSlider->value())/100.f);
#endif
}
void SettingsDialog::on_xrHudPlacementComboBox_currentIndexChanged(int){this->previewXrHud();}
void SettingsDialog::on_xrHudSizeSlider_valueChanged(int){this->previewXrHud();}
void SettingsDialog::on_xrHudDistanceSlider_valueChanged(int){this->previewXrHud();}

void SettingsDialog::on_xrHudOffsetXSlider_valueChanged(int){this->previewXrHud();}
void SettingsDialog::on_xrHudOffsetYSlider_valueChanged(int){this->previewXrHud();}
void SettingsDialog::on_xrHudResetButton_clicked(){
    const QSignalBlocker a(xrHudPlacementComboBox),b(xrHudSizeSlider),c(xrHudDistanceSlider),d(xrHudOffsetXSlider),e(xrHudOffsetYSlider);
    xrHudPlacementComboBox->setCurrentIndex(CoreSettingsGetDefaultIntValue(SettingsID::GUI_XR_HudPlacement));
    xrHudSizeSlider->setValue(std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_HudWidth)*100.f));
    xrHudDistanceSlider->setValue(std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_HudDistance)*100.f));
    xrHudOffsetXSlider->setValue(std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_HudOffsetX)*100.f));
    xrHudOffsetYSlider->setValue(std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_HudOffsetY)*100.f));
    previewXrHud();
}

void SettingsDialog::resetVrSceneLayers()
{
    on_xrWorldResetButton_clicked();
    on_xrHudResetButton_clicked();
    {
        const QSignalBlocker block(xrBackgroundGroupBox);
        xrBackgroundGroupBox->setChecked(CoreSettingsGetDefaultIntValue(SettingsID::GUI_XR_BackgroundScreen) != 0);
    }
    on_xrBackgroundResetButton_clicked();
    xrLayerRotationsReset = true;
#ifdef RMG_XR
    if (canPreviewVR() && CoreHasRomOpen())
    {
        if (!xrLayerRotationPreview)
        {
            XR::GetLiveHudRotation(initialHudRotation);
            initialBackgroundRotation = XR::GetLiveBackgroundRotation();
            xrLayerRotationPreview = true;
        }
        XR::SetLiveLayerRotations({}, {});
    }
#endif
}

void SettingsDialog::loadVRSettings(void)
{
    const auto gameProfile = RMGVRSettings::ProfileSection(gameSection);
    const bool readGameProfile = xrGameProfileMode &&
        (CoreSettingsGetBoolValue(SettingsID::GUI_XR_UseGameProfile, gameProfile) ||
         CoreSettingsGetBoolValue(SettingsID::GUI_XR_GameProfileSaved, gameProfile));
    const auto profile = readGameProfile ? gameProfile : std::string{};
    xrResolutionScale->setValue(RMGVRSettings::ResolutionScalePercent(profile));
    {
        // Loading another game's profile must never preview it in the running ROM.
        const QSignalBlocker mode(xrMrMode),hide(xrMrHide);
        xrMrMode->setCurrentIndex(RMGVRSettings::MixedReality(profile));
        xrMrHide->setChecked(RMGVRSettings::HideBackdrop(profile));
    }
    xrLayerRotationsReset = false;
    if (stereoWindowGroup)
    {
        bool enabled = xrInt(SettingsID::GUI_XR_StereoWindow) != 0;
        float depth = xrFloat(SettingsID::GUI_XR_StereoWindowDepth);
#ifdef RMG_XR
        if (CoreHasRomOpen() && (xrGameProfileMode ? isRunningVRProfileGame()
                                                 : RMGVRSettings::ActiveProfile().empty()))
            XR::GetLiveStereoWindow(enabled, depth);
#endif
        stereoWindowGroup->setChecked(enabled);
        stereoWindowDepth->setValue(std::lround(depth * 100.f));
    }
    if(sbsSize){sbsSize->setValue(std::lround(xrFloat(SettingsID::GUI_XR_SbsImageSize)*100));sbsDepth->setValue(std::lround(xrFloat(SettingsID::GUI_XR_SbsDepth)*100));sbsConvergence->setValue(std::lround(xrFloat(SettingsID::GUI_XR_SbsConvergence)*100));}
    if(vrFixesWidget) vrFixesWidget->Reload();
    this->xrWorldSizeSlider->setValue(std::lround(xrFloat(SettingsID::GUI_XR_WorldScale)*200.f));
    this->xrWorldXSlider->setValue(std::lround(xrFloat(SettingsID::GUI_XR_WorldOffsetX)*100.f));
    this->xrWorldYSlider->setValue(std::lround(xrFloat(SettingsID::GUI_XR_WorldOffsetY)*100.f));
    // Scope changes refresh only the description. Keep every camera ID selectable
    // while loading defaults, an independent game profile or a live Quest edit.
    const bool paper = xrGameProfileMode &&
        rmgxr::paper_tabletop::Supported(currentGameHeader.CRC1, currentGameHeader.CRC2);
    const auto interactive = paper
        ? tr("Frames each room on entry, then holds the world still as Mario moves.")
        : tr("Reframes after a detected scene change, then holds the world still. Detection varies by game.");
    const auto fixed = tr("Keeps the same angle and position across rooms and menus. Move your head to look around.");
    const int interactiveRow = xrGameCameraLockComboBox->findData(rmgxr::paper_tabletop::Hybrid);
    const int fixedRow = xrGameCameraLockComboBox->findData(rmgxr::paper_tabletop::Mode);
    xrGameCameraLockComboBox->setItemText(interactiveRow, paper
        ? tr("Tabletop: Interactive Camera (Recommended)") : tr("Tabletop: Interactive Camera (Experimental)"));
    xrGameCameraLockComboBox->setItemData(interactiveRow, interactive, Qt::ToolTipRole);
    xrGameCameraLockComboBox->setItemData(fixedRow, fixed, Qt::ToolTipRole);
    if (auto* help = xrWorldGroupBox->findChild<QLabel*>("xrTabletopCameraHelp"))
        help->setText(tr("<b>Interactive Camera</b> — %1<br><b>All Still Camera</b> — %2")
                          .arg(interactive.toHtmlEscaped(), fixed.toHtmlEscaped()));
    const int cameraMode = xrInt(SettingsID::GUI_XR_GameCameraLock);
    const int cameraIndex = xrGameCameraLockComboBox->findData(cameraMode);
    xrGameCameraLockComboBox->setCurrentIndex(cameraIndex >= 0 ? cameraIndex :
        std::clamp(cameraMode, 0, rmgxr::paper_tabletop::FixedCamera));
    xrWorldYawSlider->setValue(std::lround(xrFloat(SettingsID::GUI_XR_WorldYaw)));
    xrWorldPitchSlider->setValue(std::lround(xrFloat(SettingsID::GUI_XR_WorldPitch)));
    xrWorldRollSlider->setValue(std::lround(xrFloat(SettingsID::GUI_XR_WorldRoll)));
    this->xrWorldDepthSlider->setValue(std::lround(xrFloat(SettingsID::GUI_XR_WorldDepth)*100.f));
    this->previewXrWorld();

    const QSignalBlocker backgroundWidthBlock(xrBackgroundSizeSlider),backgroundHeightBlock(xrBackgroundHeightSlider),backgroundLockBlock(xrBackgroundLockAspectCheckBox);
    xrBackgroundGroupBox->setChecked(xrInt(SettingsID::GUI_XR_BackgroundScreen)!=0);
    const float imageHeight=xrFloat(SettingsID::GUI_XR_BackgroundImageHeight);
    xrBackgroundHeightSlider->setValue(std::lround((imageHeight>0?imageHeight:xrFloat(SettingsID::GUI_XR_BackgroundWidth)*.75f)*100.f));
    xrBackgroundCopiesSlider->setValue(xrInt(SettingsID::GUI_XR_BackgroundCopies));
    xrBackgroundParallaxSlider->setValue(std::lround(xrFloat(SettingsID::GUI_XR_BackgroundParallax)*100.f));
    xrBackgroundPlacementComboBox->setCurrentIndex(xrInt(SettingsID::GUI_XR_BackgroundPlacement));
    xrBackgroundSizeSlider->setValue(std::lround(xrFloat(SettingsID::GUI_XR_BackgroundWidth)*100.f));
    xrBackgroundLockAspectCheckBox->setChecked(xrInt(SettingsID::GUI_XR_BackgroundLockAspect)!=0);
    xrBackgroundAspect=double(xrBackgroundSizeSlider->value())/std::max(1,xrBackgroundHeightSlider->value());
    xrBackgroundDistanceSlider->setValue(std::lround(xrFloat(SettingsID::GUI_XR_BackgroundDistance)*100.f));
    xrBackgroundOffsetXSlider->setValue(std::lround(xrFloat(SettingsID::GUI_XR_BackgroundOffsetX)*100.f));
    xrBackgroundOffsetYSlider->setValue(std::lround(xrFloat(SettingsID::GUI_XR_BackgroundOffsetY)*100.f));
    previewXrBackground();
    int displayedMode=xrInt(SettingsID::GUI_XR_Mode);
#ifdef RMG_XR
    CoreRomSettings modeGame;
    if(CoreHasRomOpen()&&XR::GetLiveMode()>=0&&(!xrGameProfileMode||(CoreGetCurrentRomSettings(modeGame)&&modeGame.MD5==gameSection)))displayedMode=XR::GetLiveMode();
#endif
    this->xrModeComboBox->setCurrentIndex(displayedMode);
    this->xrHudPlacementComboBox->setCurrentIndex(xrInt(SettingsID::GUI_XR_HudPlacement));
    this->xrHudSizeSlider->setValue(std::lround(xrFloat(SettingsID::GUI_XR_HudWidth)*100.f));
    this->xrHudDistanceSlider->setValue(std::lround(xrFloat(SettingsID::GUI_XR_HudDistance)*100.f));
    this->xrHudOffsetYSlider->setValue(std::lround(xrFloat(SettingsID::GUI_XR_HudOffsetY)*100.f));
    this->xrHudOffsetXSlider->setValue(std::lround(xrFloat(SettingsID::GUI_XR_HudOffsetX)*100.f));
    this->xrScreenDistanceDoubleSpinBox->setValue(xrFloat(SettingsID::GUI_XR_ScreenDistance));
    this->xrScreenWidthDoubleSpinBox->setValue(xrFloat(SettingsID::GUI_XR_ScreenWidth));
    this->xrSbsEyeShiftDoubleSpinBox->setValue(xrFloat(SettingsID::GUI_XR_SBSEyeShift));
    this->xrStereoStrengthDoubleSpinBox->setValue(xrFloat(SettingsID::GUI_XR_StereoStrength));
    this->xrStereoStrengthSlider->setValue(static_cast<int>(std::lround(
        this->xrStereoStrengthDoubleSpinBox->value() * 100.0)));
    this->xrStereoConvergenceDoubleSpinBox->setValue(xrFloat(SettingsID::GUI_XR_StereoConvergence));
    this->xrStereoConvergenceSlider->setValue(static_cast<int>(std::lround(
        this->xrStereoConvergenceDoubleSpinBox->value() * 100.0)));
    this->previewXrHud();
    this->on_xrModeComboBox_currentIndexChanged(this->xrModeComboBox->currentIndex());
#ifndef RMG_XR
    this->xrGroupBox->setEnabled(false);
    this->xrStatusLabel->setText("This build was compiled without OpenXR support.");
#endif // !RMG_XR
}

void SettingsDialog::loadDefaultVRSettings(void)
{
    xrResolutionScale->setValue(RMGVRSettings::DefaultResolutionScale);
    if(stereoWindowGroup){stereoWindowGroup->setChecked(false);stereoWindowDepth->setValue(200);}
    if(sbsSize){sbsSize->setValue(100);sbsDepth->setValue(100);sbsConvergence->setValue(250);}
    if(vrFixesWidget) vrFixesWidget->Reload(true);
    this->xrWorldSizeSlider->setValue(std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_WorldScale)*200.f));
    this->xrWorldXSlider->setValue(std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_WorldOffsetX)*100.f));
    this->xrWorldYSlider->setValue(std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_WorldOffsetY)*100.f));
    xrGameCameraLockComboBox->setCurrentIndex(0);
    xrWorldYawSlider->setValue(0);
    xrWorldPitchSlider->setValue(0);
    xrWorldRollSlider->setValue(0);
    this->xrWorldDepthSlider->setValue(std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_WorldDepth)*100.f));
    this->previewXrWorld();

    xrBackgroundGroupBox->setChecked(CoreSettingsGetDefaultIntValue(SettingsID::GUI_XR_BackgroundScreen)!=0);
    on_xrBackgroundResetButton_clicked();
    this->xrModeComboBox->setCurrentIndex(CoreSettingsGetDefaultIntValue(SettingsID::GUI_XR_Mode));
    this->xrHudPlacementComboBox->setCurrentIndex(CoreSettingsGetDefaultIntValue(SettingsID::GUI_XR_HudPlacement));
    this->xrHudSizeSlider->setValue(std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_HudWidth)*100.f));
    this->xrHudDistanceSlider->setValue(std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_HudDistance)*100.f));
    this->xrHudOffsetYSlider->setValue(std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_HudOffsetY)*100.f));
    this->xrHudOffsetXSlider->setValue(std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_HudOffsetX)*100.f));
    this->xrScreenDistanceDoubleSpinBox->setValue(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_ScreenDistance));
    this->xrScreenWidthDoubleSpinBox->setValue(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_ScreenWidth));
    this->xrSbsEyeShiftDoubleSpinBox->setValue(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_SBSEyeShift));
    this->xrStereoStrengthDoubleSpinBox->setValue(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_StereoStrength));
    this->xrStereoStrengthSlider->setValue(static_cast<int>(std::lround(
        this->xrStereoStrengthDoubleSpinBox->value() * 100.0)));
    this->xrStereoConvergenceDoubleSpinBox->setValue(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_StereoConvergence));
    this->xrStereoConvergenceSlider->setValue(static_cast<int>(std::lround(
        this->xrStereoConvergenceDoubleSpinBox->value() * 100.0)));
    this->previewXrHud();
    this->on_xrModeComboBox_currentIndexChanged(this->xrModeComboBox->currentIndex());
}

void SettingsDialog::setupVRNumericControls(){
    xrResetControlsToCameraButton->setToolTip(tr("Relearn controls from the current game camera without changing world size, placement or frozen camera reference. Resume the game if paused. Also runs automatically after headset focus reconnects. Shortcut: hold LEFT stick click 1 second, both sticks centered and other controls released."));
    connect(xrResetControlsToCameraButton,&QPushButton::clicked,this,[]{
#ifdef RMG_XR
        XR::RequestControlsReset();
#endif
    });
    xrWorldSizeSlider->setRange(2,6400); // Enforce1%..3200% on every dialog entry, before editor binding.
    xrWorldSizeSlider->setToolTip(tr("World size ranges from 1% to 3200%. In All Linked, resizing stops when any linked layer reaches its limit. Select World to resize it independently."));
    // The persistent camera IDs are independent of the order in the menu.
    for (int row = 0; row < xrGameCameraLockComboBox->count(); ++row)
        xrGameCameraLockComboBox->setItemData(row, row);
    xrGameCameraLockComboBox->addItem(tr("Tabletop: Interactive Camera (Experimental)"), rmgxr::paper_tabletop::Hybrid);
    xrGameCameraLockComboBox->addItem(tr("Tabletop: All Still Camera"), rmgxr::paper_tabletop::Mode);
    auto* help = new QLabel(xrWorldGroupBox);
    help->setObjectName("xrTabletopCameraHelp");
    help->setWordWrap(true);
    xrWorldControlsLayout->removeWidget(xrResetControlsToCameraButton);
    xrWorldControlsLayout->addWidget(help, 9, 0, 1, 2);
    xrWorldControlsLayout->addWidget(xrResetControlsToCameraButton, 10, 0, 1, 2);
    xrGameCameraLockComboBox->addItem(tr("Follow game camera (yaw only)"), rmgxr::camera_lock::FollowYaw);
    connect(xrGameCameraLockComboBox,qOverload<int>(&QComboBox::currentIndexChanged),this,[this]{previewXrWorld();});
    connect(xrGameCameraLockComboBox, qOverload<int>(&QComboBox::activated), this, [this](int row)
    {
        const int mode = xrGameCameraLockComboBox->itemData(row).toInt();
        if (!stereoWindowGroup || (mode != 0 && !rmgxr::paper_tabletop::IsTabletop(mode)))
            return;

#ifdef RMG_XR
        if (canPreviewVR())
            XR::SetLiveGameCameraLock(mode);
#endif
        // Re-selecting the current camera should also leave the 3D window.
        // Loading settings or syncing from Quest must keep the saved window state.
        if (stereoWindowGroup->isChecked())
            stereoWindowGroup->setChecked(false);
        else
            previewStereoWindow();
    });
    xrGameCameraLockComboBox->setToolTip(tr(
        "Yaw only follows the camera's position and horizontal turns, holds the starting pitch and removes roll.\n"
        "Camera locks are experimental. Some games and transitions may not support them. "
        "Switch to normal and back to capture a new reference."));
    VRNumericControls::Bind(this,xrWorldRollSlider,xrWorldRollValue,1,0,tr(" deg"));VRNumericControls::ResetButton(this,xrWorldRollSlider,0);
    connect(xrWorldRollSlider,&QSlider::valueChanged,this,[this]{previewXrWorld();});
    VRNumericControls::Bind(this,xrWorldPitchSlider,xrWorldPitchValue,1,0,tr(" deg"));VRNumericControls::ResetButton(this,xrWorldPitchSlider,0);
    connect(xrWorldPitchSlider,&QSlider::valueChanged,this,[this]{previewXrWorld();});
    VRNumericControls::Bind(this,xrWorldYawSlider,xrWorldYawValue,1,0,tr(" deg"));VRNumericControls::ResetButton(this,xrWorldYawSlider,0);
    connect(xrWorldYawSlider,&QSlider::valueChanged,this,[this]{previewXrWorld();});
    VRNumericControls::Bind(this,xrHudSizeSlider,xrHudSizeSliderValue,2,1,tr(" %"));
    VRNumericControls::Bind(this,xrWorldSizeSlider,xrWorldSizeValue,2,1,tr(" %"));
    VRNumericControls::Bind(this,xrWorldXSlider,xrWorldXValue,100,2,tr(" m"));
    VRNumericControls::Bind(this,xrWorldYSlider,xrWorldYValue,100,2,tr(" m"));
    VRNumericControls::Bind(this,xrWorldDepthSlider,xrWorldDepthValue,100,2,tr(" m"));
    VRNumericControls::Bind(this,xrHudDistanceSlider,xrHudDistanceSliderValue,100,2,tr(" m"));
    VRNumericControls::Bind(this,xrHudOffsetXSlider,xrHudOffsetXSliderValue,100,2,tr(" m"));
    VRNumericControls::Bind(this,xrHudOffsetYSlider,xrHudOffsetYSliderValue,100,2,tr(" m"));
    VRNumericControls::Bind(this,xrBackgroundSizeSlider,xrBackgroundSizeSliderValue,100,2,tr(" m"));
    VRNumericControls::Bind(this,xrBackgroundHeightSlider,xrBackgroundHeightValue,100,2,tr(" m"));
    VRNumericControls::Bind(this,xrBackgroundDistanceSlider,xrBackgroundDistanceSliderValue,100,2,tr(" m"));
    VRNumericControls::Bind(this,xrBackgroundOffsetXSlider,xrBackgroundOffsetXSliderValue,100,2,tr(" m"));
    VRNumericControls::Bind(this,xrBackgroundOffsetYSlider,xrBackgroundOffsetYSliderValue,100,2,tr(" m"));
    VRNumericControls::Bind(this,xrBackgroundCopiesSlider,xrBackgroundCopiesValue,1,0,tr(" per side (1 total)"));
    VRNumericControls::Bind(this,xrBackgroundParallaxSlider,xrBackgroundParallaxValue,1,0,tr(" %"));
    VRNumericControls::ResetButton(this,xrHudSizeSlider,std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_HudWidth)*100));
    VRNumericControls::ResetButton(this,xrWorldSizeSlider,std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_WorldScale)*200));
    VRNumericControls::ResetButton(this,xrWorldXSlider,std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_WorldOffsetX)*100));
    VRNumericControls::ResetButton(this,xrWorldYSlider,std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_WorldOffsetY)*100));
    VRNumericControls::ResetButton(this,xrWorldDepthSlider,std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_WorldDepth)*100));
    VRNumericControls::ResetButton(this,xrHudDistanceSlider,std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_HudDistance)*100));
    VRNumericControls::ResetButton(this,xrHudOffsetXSlider,std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_HudOffsetX)*100));
    VRNumericControls::ResetButton(this,xrHudOffsetYSlider,std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_HudOffsetY)*100));
    VRNumericControls::ResetButton(this,xrBackgroundSizeSlider,std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_BackgroundWidth)*100));
    VRNumericControls::ResetButton(this,xrBackgroundDistanceSlider,std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_BackgroundDistance)*100));
    VRNumericControls::ResetButton(this,xrBackgroundOffsetXSlider,std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_BackgroundOffsetX)*100));
    VRNumericControls::ResetButton(this,xrBackgroundOffsetYSlider,std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_BackgroundOffsetY)*100));
    VRNumericControls::ResetButton(this,xrBackgroundParallaxSlider,std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_BackgroundParallax)*100));
    VRNumericControls::ResetButton(this,xrStereoStrengthSlider,std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_StereoStrength)*100));
    VRNumericControls::ResetButton(this,xrStereoConvergenceSlider,std::lround(CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_StereoConvergence)*100));
    VRNumericControls::ResetButton(this,xrBackgroundHeightSlider,std::lround((CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_BackgroundImageHeight)>0?CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_BackgroundImageHeight):CoreSettingsGetDefaultFloatValue(SettingsID::GUI_XR_BackgroundWidth)*.75f)*100));
    VRNumericControls::ResetButton(this,xrBackgroundCopiesSlider,CoreSettingsGetDefaultIntValue(SettingsID::GUI_XR_BackgroundCopies));
    VRNumericControls::ResetButton(this,sbsSize,100);VRNumericControls::ResetButton(this,sbsDepth,100);VRNumericControls::ResetButton(this,sbsConvergence,250);
    for(auto*editor:{xrScreenDistanceDoubleSpinBox,xrScreenWidthDoubleSpinBox,xrSbsEyeShiftDoubleSpinBox,xrStereoStrengthDoubleSpinBox,xrStereoConvergenceDoubleSpinBox})editor->setSingleStep(1);
    for(auto*slider:{xrStereoStrengthSlider,xrStereoConvergenceSlider}){slider->setSingleStep(100);slider->setPageStep(100);}
}

void SettingsDialog::setupVRResolution()
{
    auto* row = new QWidget(xrGroupBox);
    row->setObjectName("xrResolutionScaleRow");
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);

    xrResolutionScale = new QSlider(Qt::Horizontal, row);
    xrResolutionScale->setObjectName("xrResolutionScale");
    xrResolutionScale->setRange(RMGVRSettings::MinResolutionScale,
                                RMGVRSettings::MaxResolutionScale);
    xrResolutionScale->setValue(RMGVRSettings::DefaultResolutionScale);
    layout->addWidget(xrResolutionScale, 1);
    auto* value = new QDoubleSpinBox(row);
    value->setObjectName("xrResolutionScaleValue");
    value->setMinimumWidth(110);
    layout->addWidget(value);
    VRNumericControls::Bind(this, xrResolutionScale, value, 1, 0, tr(" %"));
    VRNumericControls::ResetButton(this, xrResolutionScale,
                                   RMGVRSettings::DefaultResolutionScale);

    const auto help = tr("Per-eye world resolution in OpenXR. 100% uses the runtime's "
                         "recommended resolution. Restart the game to apply.");
    row->setToolTip(help);
    xrResolutionScale->setToolTip(help);
    value->setToolTip(help);

    auto* label = new QLabel(tr("VR resolution scale"), xrGroupBox);
    label->setBuddy(xrResolutionScale);
    label->setToolTip(help);
    xrFormLayout->insertRow(1, label, row);
}

void SettingsDialog::setupStereoWindow(){

    stereoWindowGroup=new QGroupBox(tr("OpenXR 3D window"),vrTab);stereoWindowGroup->setObjectName("stereoWindowGroup");stereoWindowGroup->setCheckable(true);stereoWindowGroup->setChecked(false);
    auto*grid=new QGridLayout(stereoWindowGroup);grid->addWidget(new QLabel(tr("Stereo depth"),stereoWindowGroup),0,0);
    stereoWindowDepth=new QSlider(Qt::Horizontal,stereoWindowGroup);stereoWindowDepth->setObjectName("stereoWindowDepth");stereoWindowDepth->setRange(0,300);stereoWindowDepth->setValue(200);grid->addWidget(stereoWindowDepth,0,1);
    auto*value=new QDoubleSpinBox(stereoWindowGroup);value->setObjectName("stereoWindowDepthValue");value->setMinimumWidth(110);grid->addWidget(value,0,2);
    VRNumericControls::Bind(this,stereoWindowDepth,value,1,0,tr(" %"));VRNumericControls::ResetButton(this,stereoWindowDepth,200);
    auto*help=new QLabel(tr("Keep the game in a room-fixed stereo window using its original camera. World controls move, rotate and resize the whole window. 0% depth is flat. Changes preview live; Save to per-game settings keeps this game's choice and depth. Cancel restores unsaved changes."),stereoWindowGroup);help->setWordWrap(true);grid->addWidget(help,1,0,1,3);
    connect(stereoWindowGroup,&QGroupBox::toggled,this,[this]{previewStereoWindow();});connect(stereoWindowDepth,&QSlider::valueChanged,this,[this]{previewStereoWindow();});vrContentsLayout->insertWidget(0,stereoWindowGroup);
}
void SettingsDialog::previewStereoWindow(){
#ifdef RMG_XR
    if(stereoWindowGroup&&canPreviewVR())XR::SetLiveStereoWindow(stereoWindowGroup->isChecked(),stereoWindowDepth->value()/100.f);
#endif
}

void SettingsDialog::setupStandaloneSbs(){
    sbsGroup=new QGroupBox(tr("Standalone SBS"),vrTab);sbsGroup->setObjectName("sbsGroup");
    auto* grid=new QGridLayout(sbsGroup);
    auto add=[&](int row,const char* name,const QString& title,int low,int high,int value,bool percent){
        grid->addWidget(new QLabel(title,sbsGroup),row,0);auto*slider=new QSlider(Qt::Horizontal,sbsGroup);slider->setObjectName(name);slider->setRange(low,high);slider->setValue(value);grid->addWidget(slider,row,1);
        auto*editor=new QDoubleSpinBox(sbsGroup);editor->setObjectName(QString::fromLatin1(name)+"Value");editor->setMinimumWidth(110);grid->addWidget(editor,row,2);
        VRNumericControls::Bind(this,slider,editor,percent?1.:100.,percent?0:2,percent?tr(" %"):tr(" m"));
        connect(slider,&QSlider::valueChanged,this,[this]{previewStandaloneSbs();});return slider;
    };
    sbsSize=add(0,"sbsSize",tr("Image size"),25,200,100,true);
    sbsDepth=add(1,"sbsDepth",tr("Stereo depth"),0,200,100,true);
    sbsConvergence=add(2,"sbsConvergence",tr("Zero-parallax distance"),25,2000,250,false);
    auto*help=new QLabel(tr("Choose Half-SBS in Virtual Desktop to see the desktop output in 3D. Mode, size and depth update live; 0% depth is flat. This mode does not use OpenXR or head tracking. Save to per-game settings keeps your changes; Cancel restores them."),sbsGroup);help->setWordWrap(true);grid->addWidget(help,3,0,1,3);vrContentsLayout->insertWidget(0,sbsGroup);
}
void SettingsDialog::previewStandaloneSbs(){
#ifdef RMG_XR
    if(xrLiveTuningReady&&sbsSize&&canPreviewVR())XR::SetLiveStandaloneSbs(sbsSize->value()/100.f,sbsDepth->value()/100.f,sbsConvergence->value()/100.f);
#endif
}

void SettingsDialog::syncQuestSizing(bool initial){
#ifdef RMG_XR
    XR::QuestSizing sizing;CoreRomSettings active;
    if(!CoreHasRomOpen()||!CoreGetCurrentRomSettings(active)||(xrGameProfileMode&&active.MD5!=gameSection))return;
    // Cancel must restore live values even when the dialog edits global
    // defaults. Never copy an independent game's values into those defaults.
    const bool importLive = xrGameProfileMode || !CoreSettingsGetBoolValue(
        SettingsID::GUI_XR_UseGameProfile, RMGVRSettings::ProfileSection(active.MD5));
    const auto quick=XR::quest::LiveQuickSettings();
    const bool headsetSaved=quick.savedRevision && quick.savedRevision!=questQuickSavedSeen;
    questQuickSavedSeen=quick.savedRevision;
    if(vrFixesWidget && active.MD5==gameSection)vrFixesWidget->SyncPerformance(headsetSaved);
    if(initial || headsetSaved){
        initialMrMode=quick.mr;initialMrHide=quick.hideBackdrop;
    }
    if(headsetSaved && !initial && !importLive && (questQuickSeen || questSizingSeen)){
        // The active ROM just switched from inheriting globals to its own
        // profile. Discard imported previews before OK can write them globally.
        const bool ready=xrLiveTuningReady;
        xrLiveTuningReady=false;
        loadVRSettings();
        xrLiveTuningReady=ready;
        questQuickSeen=questSizingSeen=0;
    }
    if(headsetSaved && xrGameProfileMode){
        const QSignalBlocker useProfile(xrUseGameProfile);
        xrUseGameProfile->setChecked(CoreSettingsGetBoolValue(
            SettingsID::GUI_XR_UseGameProfile,RMGVRSettings::ProfileSection(active.MD5)));
        updateVRProfileControls();
    }
    if(headsetSaved || (quick.revision && quick.revision!=questQuickSeen)){
        // A confirmed headset save also becomes the desktop Cancel point.
        if(initial || headsetSaved){
            initialXrHudPlacement=quick.hudPlacement;
            initialBackgroundPlacement=quick.backgroundPlacement;
            initialBackgroundCopies=quick.copies;
            initialBackgroundParallax=quick.parallax;
            initialStereoWindow=quick.window;
            initialStereoWindowDepth=quick.depth;
            initialGameCameraLock=quick.camera;
        }
        if(importLive){
            questQuickSeen=quick.revision;
            const QSignalBlocker mode(xrMrMode),hide(xrMrHide);
            xrMrMode->setCurrentIndex(quick.mr);
            xrMrHide->setChecked(quick.hideBackdrop);
            const QSignalBlocker hud(xrHudPlacementComboBox),bg(xrBackgroundPlacementComboBox);
            xrHudPlacementComboBox->setCurrentIndex(quick.hudPlacement);
            xrBackgroundPlacementComboBox->setCurrentIndex(quick.backgroundPlacement);
            const QSignalBlocker copiesBlock(xrBackgroundCopiesSlider),parallaxBlock(xrBackgroundParallaxSlider);
            xrBackgroundCopiesSlider->setValue(quick.copies);
            xrBackgroundParallaxSlider->setValue(qRound(quick.parallax*100));
            if(stereoWindowGroup){
                const QSignalBlocker window(stereoWindowGroup),depth(stereoWindowDepth);
                stereoWindowGroup->setChecked(quick.window);
                stereoWindowDepth->setValue(std::lround(quick.depth*100.f));
            }
        }
    }
    const bool captureLayout=initial || headsetSaved;
    if(headsetSaved && xrLayerRotationPreview){
        XR::GetLiveHudRotation(initialHudRotation);
        initialBackgroundRotation=XR::GetLiveBackgroundRotation();
    }
    if(!captureLayout && !importLive)return;
    const int liveCamera=XR::GetLiveGameCameraLock();
    if(initial)initialGameCameraLock=liveCamera;
    if(importLive){
        const QSignalBlocker lock(xrGameCameraLockComboBox);
        const int cameraIndex = xrGameCameraLockComboBox->findData(liveCamera);
        xrGameCameraLockComboBox->setCurrentIndex(cameraIndex >= 0 ? cameraIndex :
            std::clamp(liveCamera, 0, rmgxr::paper_tabletop::FixedCamera));
    }
    if(!XR::GetQuestSizing(sizing)||(!captureLayout&&sizing.revision==questSizingSeen))return;
    if(captureLayout){
     initialBackgroundEnabled=sizing.backgroundEnabled;
     initialBackgroundX=sizing.backgroundX;initialBackgroundY=sizing.backgroundY;initialBackgroundDistance=sizing.backgroundDistance;
    }
    if(captureLayout){initialWorldScale=sizing.world;initialWorldDepth=sizing.worldDepth;initialWorldYaw=sizing.yaw;initialWorldPitch=sizing.pitch;initialWorldRoll=sizing.roll;initialWorldX=sizing.worldX;initialWorldY=sizing.worldY;initialXrHudWidth=sizing.hud;initialBackgroundWidth=sizing.background;initialBackgroundHeight=sizing.height;
        initialXrHudOffsetX=sizing.hudX;initialXrHudOffsetY=sizing.hudY;initialXrHudDistance=sizing.hudDistance;}
    if(!importLive)return;
    questSizingSeen=sizing.revision;
    const bool ready=xrLiveTuningReady;xrLiveTuningReady=false;
    {
     const QSignalBlocker enabled(xrBackgroundGroupBox),x(xrBackgroundOffsetXSlider),y(xrBackgroundOffsetYSlider),distance(xrBackgroundDistanceSlider);
     xrBackgroundGroupBox->setChecked(sizing.backgroundEnabled);
     xrBackgroundOffsetXSlider->setValue(std::lround(sizing.backgroundX*100));
     xrBackgroundOffsetYSlider->setValue(std::lround(sizing.backgroundY*100));
     xrBackgroundDistanceSlider->setValue(std::lround(sizing.backgroundDistance*100));
    }
    {const QSignalBlocker a(xrWorldSizeSlider),b(xrHudSizeSlider),c(xrBackgroundSizeSlider),d(xrBackgroundHeightSlider),e(xrWorldDepthSlider),f(xrWorldXSlider),g(xrWorldYSlider),h(xrWorldYawSlider),j(xrWorldPitchSlider),k(xrWorldRollSlider);
     const QSignalBlocker hudX(xrHudOffsetXSlider),hudY(xrHudOffsetYSlider),hudDistance(xrHudDistanceSlider);
     xrWorldSizeSlider->setValue(std::lround(sizing.world*200));xrWorldDepthSlider->setValue(std::lround(sizing.worldDepth*100));xrHudSizeSlider->setValue(std::lround(sizing.hud*100));
     xrHudOffsetXSlider->setValue(std::lround(sizing.hudX*100));xrHudOffsetYSlider->setValue(std::lround(sizing.hudY*100));xrHudDistanceSlider->setValue(std::lround(sizing.hudDistance*100));
     xrBackgroundSizeSlider->setValue(std::lround(sizing.background*100));xrBackgroundHeightSlider->setValue(std::lround(sizing.height*100));xrWorldXSlider->setValue(std::lround(sizing.worldX*100));xrWorldYSlider->setValue(std::lround(sizing.worldY*100));xrWorldYawSlider->setValue(std::lround(sizing.yaw));xrWorldPitchSlider->setValue(std::lround(sizing.pitch));xrWorldRollSlider->setValue(std::lround(sizing.roll));}
    xrBackgroundAspect=double(xrBackgroundSizeSlider->value())/std::max(1,xrBackgroundHeightSlider->value());
    previewXrWorld();previewXrHud();previewXrBackground();xrLiveTuningReady=ready;
    if(xrSaveToGame)xrSaveToGame->setText(tr("Save to per-game settings"));
#else
    (void)initial;
#endif
}

void SettingsDialog::setupMixedReality(){
    xrMixedRealityPage=new QWidget(vrTab);auto*layout=new QVBoxLayout(xrMixedRealityPage);
    auto*title=new QLabel(tr("Mixed Reality - Virtual Desktop"),xrMixedRealityPage);layout->addWidget(title);
    xrMrMode=new QComboBox(xrMixedRealityPage);xrMrMode->setObjectName("xrMrMode");
    xrMrMode->addItems({tr("Off - normal VR"),tr("3D game world in your room - VD color key"),tr("Floating game screen in your room - VD color key")});
    initialMrMode=std::clamp(CoreSettingsGetIntValue(SettingsID::GUI_XR_MixedReality),0,2);xrMrMode->setCurrentIndex(initialMrMode);layout->addWidget(xrMrMode);
    xrMrHide=new QCheckBox(tr("Hide detected sky, background screens and full-scene fades in 3D MR"),xrMixedRealityPage);xrMrHide->setObjectName("xrMrHide");initialMrHide=CoreSettingsGetBoolValue(SettingsID::GUI_XR_MRHideBackdrop);xrMrHide->setChecked(initialMrHide);layout->addWidget(xrMrHide);
    const int savedKey=CoreSettingsGetIntValue(SettingsID::GUI_XR_MRKeyRgb);
    initialMrKeyRgb=xrMrKeyRgb=savedKey>=0&&savedKey<=0xffffff?savedKey:0xff00ff;
    auto* colors=new QHBoxLayout;
    colors->addWidget(new QLabel(tr("Passthrough key color (global)"),xrMixedRealityPage));
    auto* keyButton=new QPushButton(xrMixedRealityPage);
    keyButton->setObjectName("xrMrKeyColor");
    colors->addWidget(keyButton,1);
    auto* resetKey=new QPushButton(tr("Reset color"),xrMixedRealityPage);
    resetKey->setObjectName("xrMrResetKeyColor");
    colors->addWidget(resetKey);
    layout->addLayout(colors);
    auto*help=new QLabel(tr("Enable VR Passthrough in Virtual Desktop and enter the same RGB values there. Matching colors in the game can also become transparent.\n\n3D mode uses the World and HUD settings. Floating-screen mode uses the HUD settings. Save to per-game settings keeps the mode and background visibility for this game. The passthrough color is shared across games."),xrMixedRealityPage);
    help->setWordWrap(true);layout->addWidget(help);layout->addStretch();
    const auto preview=[this]{
#ifdef RMG_XR
        if(canPreviewVR())
            XR::SetLiveMixedReality(xrMrMode->currentIndex(),xrMrHide->isChecked(),xrMrKeyRgb);
#endif
    };
    connect(xrMrMode,qOverload<int>(&QComboBox::currentIndexChanged),this,preview);connect(xrMrHide,&QCheckBox::toggled,this,preview);
    const auto updateSwatch=[this,keyButton,resetKey]{
        const QColor color=QColor::fromRgb(QRgb(xrMrKeyRgb));
        QPixmap swatch(20,16);
        swatch.fill(color);
        keyButton->setIcon(QIcon(swatch));
        keyButton->setText(tr("%1  (RGB %2, %3, %4)").arg(color.name().toUpper())
            .arg(color.red()).arg(color.green()).arg(color.blue()));
        resetKey->setEnabled(xrMrKeyRgb!=0xff00ff);
    };
    updateSwatch();
    const auto setKey=[this,preview,updateSwatch](const QColor& color){
        xrMrKeyRgb=int(color.rgb()&0xffffffu);
        updateSwatch();
        preview();
    };
    connect(resetKey,&QPushButton::clicked,this,[setKey]{setKey(QColor(Qt::magenta));});
    connect(keyButton,&QPushButton::clicked,this,[this,setKey]{
        const QColor previous=QColor::fromRgb(QRgb(xrMrKeyRgb));
        QColorDialog palette(previous,this);
        palette.setWindowTitle(tr("Passthrough key color"));
        palette.setOption(QColorDialog::DontUseNativeDialog);
        connect(&palette,&QColorDialog::currentColorChanged,this,setKey);
        if(palette.exec()!=QDialog::Accepted)setKey(previous);
    });
}

void SettingsDialog::setupDesktopDisplay(){
    setupMixedReality();
    auto*desktopPanel=new QWidget(vrTab);desktopPanel->setObjectName("xrDesktopPanel");
    auto* desktopRow=new QHBoxLayout(desktopPanel);desktopRow->setContentsMargins(0,0,0,0);
    desktopRow->addWidget(new QLabel(tr("Desktop mirror"),desktopPanel));
    xrDesktopDisplay=new QComboBox(vrTab);xrDesktopDisplay->setObjectName("xrDesktopDisplay");
    xrDesktopDisplay->addItem(tr("Normal game view"),0);xrDesktopDisplay->addItem(tr("Headset mirror"),1);xrDesktopDisplay->addItem(tr("Stereo - side by side (SBS)"),3);
    xrDesktopDisplay->setToolTip(tr("Headset mirror shows one eye and the HUD. In Mixed Reality, the desktop mirror uses black behind the game. Your room is composited on the headset. SBS shows both eyes side by side."));
    initialDesktopDisplay=std::clamp(CoreSettingsGetIntValue(SettingsID::GUI_XR_DesktopDisplay),0,3);if(initialDesktopDisplay==2)initialDesktopDisplay=1;xrDesktopDisplay->setCurrentIndex(xrDesktopDisplay->findData(initialDesktopDisplay));
    desktopRow->addWidget(xrDesktopDisplay);vrPageLayout->addWidget(desktopPanel);
    auto*controllers=new QGroupBox(tr("Quest controllers - player 1"),vrTab);controllers->setObjectName("xrQuestControllerGroup");auto*controls=new QVBoxLayout(controllers);
    xrQuestControllers=new QCheckBox(tr("Use Quest Touch controllers for game input (global)"),controllers);xrQuestControllers->setObjectName("xrQuestControllers");
    xrQuestControllers->setToolTip(tr("Quest Touch can control player 1 even when Input Device is set to None."));
    initialQuestControllers=CoreSettingsGetBoolValue(SettingsID::GUI_XR_QuestControllers);xrQuestControllers->setChecked(initialQuestControllers);controls->addWidget(xrQuestControllers);
    auto addGuide=[&](const QString& title,const std::initializer_list<std::pair<const char*,const char*>>& rows){
        auto*group=new QGroupBox(title,controllers);auto*form=new QFormLayout(group);form->setVerticalSpacing(10);
        for(const auto&row:rows){auto*key=new QLabel(tr(row.first),group);auto*description=new QLabel(tr(row.second),group);description->setWordWrap(true);form->addRow(key,description);}controls->addWidget(group);
    };
    controls->addWidget(new QuestBindingsWidget(controllers));
    addGuide(tr("Default game controls"),{{"Left stick","Move"},{"Right stick","N64 C buttons"},{"A / B or X","N64 A / N64 B"},{"Y","C-Up"},{"Left trigger / left grip","Z / L"},{"Right trigger or grip","R"},{"Left menu or right stick click","Start"}});
    addGuide(tr("Quick shortcuts"),{{"Double-click left stick","Toggle Analog / D-pad (stick centered)"},{"Hold left stick click for 1 second","Reset controls to the current camera (stick centered)"},{"Left stick click + move","Temporary D-pad"}});
    addGuide(tr("Move and resize the scene"),{{"Hold both stick clicks","Enter editing mode"},{"Y while editing","Select All, World, HUD or Background"},{"Left trigger on All","Toggle linked resizing with both grips released"},{"One grip / both grips","Move the selection / rotate and resize it around the midpoint of your hands"},{"Left stick / right stick up or down","Move left, right, up, down / move nearer or farther"},{"X while editing","Reset the selected layer to defaults"},{"A / B","Keep changes / undo this edit session"}});
    auto*note=new QLabel(tr("Changes are live. Save to per-game settings keeps the scene layout for this game. Quest input needs an active OpenXR session; your gamepad remains available."),controllers);note->setWordWrap(true);controls->addWidget(note);vrPageLayout->addWidget(controllers);
    connect(xrQuestControllers,&QCheckBox::toggled,this,[](bool on){CoreXRInputSetEnabled(on);});
#ifdef RMG_XR
    connect(xrDesktopDisplay,qOverload<int>(&QComboBox::currentIndexChanged),this,[this](int){XR::SetLiveDesktopDisplay(xrDesktopDisplay->currentData().toInt());});
#endif
}

void SettingsDialog::saveVRSettings(void)
{
    if(auto*bindings=static_cast<QuestBindingsWidget*>(findChild<QGroupBox*>("xrQuestBindings")))bindings->Commit();
    CoreSettingsSetValue(SettingsID::GUI_XR_QuestControllers,xrQuestControllers->isChecked());
    CoreSettingsSetValue(SettingsID::GUI_XR_MRKeyRgb,xrMrKeyRgb);
    CoreSettingsSetValue(SettingsID::GUI_XR_DesktopDisplay,xrDesktopDisplay->currentData().toInt());
    if(showGameSettings && vrFixesWidget) vrFixesWidget->SaveForGame(gameSection);
    syncQuestSizing();
    if(xrGameProfileMode&&!xrUseGameProfile->isChecked()){
        CoreSettingsSetValue(SettingsID::GUI_XR_UseGameProfile,RMGVRSettings::ProfileSection(gameSection),false);
        return;
    }

    writeVRValues(xrGameProfileMode,xrModeChangedInDialog);
    if(xrGameProfileMode){
        const auto section=RMGVRSettings::ProfileSection(gameSection);
        CoreSettingsSetValue(SettingsID::GUI_XR_UseGameProfile,section,true);
        CoreSettingsSetValue(SettingsID::GUI_XR_GameProfileSaved,section,true);
    }
}

float SettingsDialog::xrFloat(SettingsID id){
    return xrGameProfileMode&&(CoreSettingsGetBoolValue(SettingsID::GUI_XR_UseGameProfile,RMGVRSettings::ProfileSection(gameSection))||CoreSettingsGetBoolValue(SettingsID::GUI_XR_GameProfileSaved,RMGVRSettings::ProfileSection(gameSection)))?CoreSettingsGetFloatValue(id,RMGVRSettings::ProfileSection(gameSection)):CoreSettingsGetFloatValue(id);
}
int SettingsDialog::xrInt(SettingsID id){
    return xrGameProfileMode&&(CoreSettingsGetBoolValue(SettingsID::GUI_XR_UseGameProfile,RMGVRSettings::ProfileSection(gameSection))||CoreSettingsGetBoolValue(SettingsID::GUI_XR_GameProfileSaved,RMGVRSettings::ProfileSection(gameSection)))?CoreSettingsGetIntValue(id,RMGVRSettings::ProfileSection(gameSection)):CoreSettingsGetIntValue(id);
}
bool SettingsDialog::writeVRValues(bool toGame,bool saveMode){
    bool saved=true;
    const auto set=[&](SettingsID id,auto value){
        const bool ok=toGame?CoreSettingsSetValue(id,RMGVRSettings::ProfileSection(gameSection),value):CoreSettingsSetValue(id,value);
        saved=ok&&saved;
    };
    set(SettingsID::GUI_XR_ResolutionScalePercent, xrResolutionScale->value());
    set(SettingsID::GUI_XR_MixedReality,xrMrMode->currentIndex());
    set(SettingsID::GUI_XR_MRHideBackdrop,xrMrHide->isChecked());
    set(SettingsID::GUI_XR_StereoWindow,stereoWindowGroup->isChecked()?1:0);set(SettingsID::GUI_XR_StereoWindowDepth,stereoWindowDepth->value()/100.f);
    set(SettingsID::GUI_XR_SbsImageSize,sbsSize->value()/100.f);set(SettingsID::GUI_XR_SbsDepth,sbsDepth->value()/100.f);set(SettingsID::GUI_XR_SbsConvergence,sbsConvergence->value()/100.f);
    set(SettingsID::GUI_XR_WorldScale,this->xrWorldSizeSlider->value()/200.f);
    set(SettingsID::GUI_XR_WorldOffsetX,this->xrWorldXSlider->value()/100.f);
    set(SettingsID::GUI_XR_WorldOffsetY,this->xrWorldYSlider->value()/100.f);
    set(SettingsID::GUI_XR_GameCameraLock,xrGameCameraLockComboBox->currentData().toInt());
    set(SettingsID::GUI_XR_WorldYaw,float(xrWorldYawSlider->value()));
    set(SettingsID::GUI_XR_WorldPitch,float(xrWorldPitchSlider->value()));
    set(SettingsID::GUI_XR_WorldRoll,float(xrWorldRollSlider->value()));
    set(SettingsID::GUI_XR_WorldDepth,this->xrWorldDepthSlider->value()/100.f);

    set(SettingsID::GUI_XR_BackgroundScreen,xrBackgroundGroupBox->isChecked()?1:0);
    set(SettingsID::GUI_XR_BackgroundImageHeight,xrBackgroundHeightSlider->value()/100.f);
    set(SettingsID::GUI_XR_BackgroundCopies,xrBackgroundCopiesSlider->value());
    set(SettingsID::GUI_XR_BackgroundLockAspect,xrBackgroundLockAspectCheckBox->isChecked()?1:0);
    set(SettingsID::GUI_XR_BackgroundParallax,xrBackgroundParallaxSlider->value()/100.f);
    set(SettingsID::GUI_XR_BackgroundWidth,xrBackgroundSizeSlider->value()/100.f);
    set(SettingsID::GUI_XR_BackgroundPlacement,xrBackgroundPlacementComboBox->currentIndex());
    set(SettingsID::GUI_XR_BackgroundOffsetX,xrBackgroundOffsetXSlider->value()/100.f);
    set(SettingsID::GUI_XR_BackgroundOffsetY,xrBackgroundOffsetYSlider->value()/100.f);
    set(SettingsID::GUI_XR_BackgroundDistance,xrBackgroundDistanceSlider->value()/100.f);
    if(saveMode)set(SettingsID::GUI_XR_Mode, this->xrModeComboBox->currentIndex());
    else if(toGame)set(SettingsID::GUI_XR_Mode,xrInt(SettingsID::GUI_XR_Mode));
    set(SettingsID::GUI_XR_HudPlacement,this->xrHudPlacementComboBox->currentIndex());
    set(SettingsID::GUI_XR_HudWidth,float(this->xrHudSizeSlider->value())/100.f);
    set(SettingsID::GUI_XR_HudDistance,float(this->xrHudDistanceSlider->value())/100.f);
    set(SettingsID::GUI_XR_HudOffsetY,float(this->xrHudOffsetYSlider->value())/100.f);
    set(SettingsID::GUI_XR_HudOffsetX,float(this->xrHudOffsetXSlider->value())/100.f);
#ifdef RMG_XR
    std::array<float,3> hudRotation{};
    const bool liveHudRotation = isRunningVRProfileGame() && XR::GetLiveHudRotation(hudRotation);
    if ((toGame && liveHudRotation) || xrLayerRotationsReset) {
        if (xrLayerRotationsReset && !xrLayerRotationPreview)
            hudRotation = {};
        set(SettingsID::GUI_XR_HudYaw,hudRotation[0]);
        set(SettingsID::GUI_XR_HudPitch,hudRotation[1]);
        set(SettingsID::GUI_XR_HudRoll,hudRotation[2]);

        const auto backgroundRotation = xrLayerRotationsReset && !xrLayerRotationPreview
            ? std::array<float,3>{} : XR::GetLiveBackgroundRotation();
        set(SettingsID::GUI_XR_BackgroundYaw,backgroundRotation[0]);
        set(SettingsID::GUI_XR_BackgroundPitch,backgroundRotation[1]);
        set(SettingsID::GUI_XR_BackgroundRoll,backgroundRotation[2]);
    }
#endif
    set(SettingsID::GUI_XR_ScreenDistance, static_cast<float>(this->xrScreenDistanceDoubleSpinBox->value()));
    set(SettingsID::GUI_XR_ScreenWidth, static_cast<float>(this->xrScreenWidthDoubleSpinBox->value()));
    set(SettingsID::GUI_XR_SBSEyeShift, static_cast<float>(this->xrSbsEyeShiftDoubleSpinBox->value()));
    set(SettingsID::GUI_XR_StereoStrength, static_cast<float>(this->xrStereoStrengthDoubleSpinBox->value()));
    set(SettingsID::GUI_XR_StereoConvergence, static_cast<float>(this->xrStereoConvergenceDoubleSpinBox->value()));
    return saved;
}
bool SettingsDialog::saveCurrentVRToGame(){
    syncQuestSizing();
    if(!showGameSettings||gameSection.empty())return false;
    if(vrFixesWidget) vrFixesWidget->SaveForGame(gameSection);
    const auto section=RMGVRSettings::ProfileSection(gameSection);
    if(!writeVRValues(true)||!CoreSettingsSetValue(SettingsID::GUI_XR_GameProfileSaved,section,true)||
       !CoreSettingsSetValue(SettingsID::GUI_XR_UseGameProfile,section,true)||!CoreSettingsSave()){
        if(xrSaveToGame)xrSaveToGame->setText(tr("Save failed - try again"));
        return false;
    }
    if(xrUseGameProfile){const QSignalBlocker block(xrUseGameProfile);xrUseGameProfile->setChecked(true);}
    if(xrGameProfileMode)updateVRProfileControls();
    CoreRomSettings active;
    if(canPreviewVR()&&CoreHasRomOpen()&&CoreGetCurrentRomSettings(active)&&active.MD5==gameSection){
        previewXrWorld();previewXrHud();previewXrBackground();previewStandaloneSbs();previewStereoWindow();
#ifdef RMG_XR
        if (xrLayerRotationPreview)
        {
            XR::GetLiveHudRotation(initialHudRotation);
            initialBackgroundRotation = XR::GetLiveBackgroundRotation();
        }
        // An explicit game save becomes the rollback point for the display mode too.
        initialXrMode=xrModeComboBox->currentIndex();
        initialMrMode=xrMrMode->currentIndex();
        initialMrHide=xrMrHide->isChecked();
        XR::SetLiveMixedReality(initialMrMode,initialMrHide,xrMrKeyRgb);
        XR::SetLiveStereoStrength(xrStereoStrengthDoubleSpinBox->value());
        XR::SetLiveStereoConvergence(xrStereoConvergenceDoubleSpinBox->value());
#endif

        // Cancel after an explicit save restores this saved preview, including
        // any later unsaved edits, rather than the values from dialog entry.
        initialBackgroundEnabled=xrBackgroundGroupBox->isChecked()?1:0;
        initialBackgroundHeight=xrBackgroundHeightSlider->value()/100.f;initialBackgroundCopies=xrBackgroundCopiesSlider->value();initialBackgroundParallax=xrBackgroundParallaxSlider->value()/100.f;
        initialBackgroundPlacement=xrBackgroundPlacementComboBox->currentIndex();
        initialBackgroundX=xrBackgroundOffsetXSlider->value()/100.f;initialBackgroundY=xrBackgroundOffsetYSlider->value()/100.f;
        initialBackgroundWidth=xrBackgroundSizeSlider->value()/100.f;initialBackgroundDistance=xrBackgroundDistanceSlider->value()/100.f;
        initialStereoWindow=stereoWindowGroup->isChecked();initialStereoWindowDepth=stereoWindowDepth->value()/100.f;
        initialSbsSize=sbsSize->value()/100.f;initialSbsDepth=sbsDepth->value()/100.f;initialSbsConvergence=sbsConvergence->value()/100.f;
        initialWorldScale=xrWorldSizeSlider->value()/200.f;
        initialGameCameraLock=xrGameCameraLockComboBox->currentData().toInt();
        initialWorldYaw=xrWorldYawSlider->value();initialWorldPitch=xrWorldPitchSlider->value();initialWorldRoll=xrWorldRollSlider->value();
        initialWorldX=xrWorldXSlider->value()/100.f;initialWorldY=xrWorldYSlider->value()/100.f;initialWorldDepth=xrWorldDepthSlider->value()/100.f;
        initialXrHudPlacement=xrHudPlacementComboBox->currentIndex();initialXrHudWidth=xrHudSizeSlider->value()/100.f;
        initialXrHudDistance=xrHudDistanceSlider->value()/100.f;initialXrHudOffsetX=xrHudOffsetXSlider->value()/100.f;initialXrHudOffsetY=xrHudOffsetYSlider->value()/100.f;
        initialXrStereoStrength=xrStereoStrengthDoubleSpinBox->value();initialXrStereoConvergence=xrStereoConvergenceDoubleSpinBox->value();
    }
    if(auto*bindings=static_cast<QuestBindingsWidget*>(findChild<QGroupBox*>("xrQuestBindings"))){
        if(!bindings->SaveForGame(gameSection)){if(xrSaveToGame)xrSaveToGame->setText(tr("Controller save failed - try again"));return false;}
    }
    if(xrSaveToGame)xrSaveToGame->setText(tr("Saved to per-game settings"));
    return true;
}
bool SettingsDialog::isRunningVRProfileGame() const
{
    CoreRomSettings active;
    return CoreHasRomOpen() && CoreGetCurrentRomSettings(active) && active.MD5 == gameSection;
}

void SettingsDialog::updateVRProfileControls()
{
#ifdef RMG_XR
    const bool independent = xrUseGameProfile->isChecked();
    const bool runningGame = isRunningVRProfileGame();
    const bool editable = independent || runningGame;
    xrGroupBox->setEnabled(editable);
    xrMrMode->setEnabled(editable);
    xrMrHide->setEnabled(editable);
    if(sbsGroup)sbsGroup->setEnabled(editable);
    if(stereoWindowGroup)stereoWindowGroup->setEnabled(editable);
    VRNumericControls::SyncEnabled(vrTab);
    if (independent)
        xrStatusLabel->setText(tr("Changes preview live. OK saves this game's settings. Cancel restores unsaved changes."));
    else if (runningGame)
        xrStatusLabel->setText(tr("Changes apply to this session. Use Save to per-game settings to keep them for this game."));
    else
        xrStatusLabel->setText(tr("Enable independent VR settings to edit this profile."));
#endif
}

bool SettingsDialog::canPreviewVR(){
    return xrLiveTuningReady && (!xrGameProfileMode || isRunningVRProfileGame());
}
void SettingsDialog::ShowGameVRTab(void){
#ifdef RMG_XR
    if(xrHunterPanel)
        xrHunterPanel->setGameScope(showGameSettings?currentGameHeader.Name:std::string{},
                                    showGameSettings&&isRunningVRProfileGame());
#endif
    if(!showGameSettings){ShowVRTab();return;}
    xrGameProfileMode=true;
    if(auto*bindings=static_cast<QuestBindingsWidget*>(findChild<QGroupBox*>("xrQuestBindings")))bindings->SetGameScope(gameSection);
    xrProfileLabel->setText(tr("VR profile: %1").arg(QString::fromStdString(currentGameSettings.GoodName)));
    const bool ready=xrLiveTuningReady;xrLiveTuningReady=false;
    xrUseGameProfile->setChecked(CoreSettingsGetBoolValue(SettingsID::GUI_XR_UseGameProfile,RMGVRSettings::ProfileSection(gameSection)));
    xrUseGameProfile->show();
    loadVRSettings();
    updateVRProfileControls();
    xrLiveTuningReady=ready;questSizingSeen=questQuickSeen=0;syncQuestSizing();
    ShowVRTab();
}
