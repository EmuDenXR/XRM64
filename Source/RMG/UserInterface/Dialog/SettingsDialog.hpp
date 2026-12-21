/*
 * Rosalie's Mupen GUI - https://github.com/Rosalie241/RMG
 *  Copyright (C) 2020-2026 Rosalie Wanders <rosalie@mailbox.org>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License version 3.
 *  You should have received a copy of the GNU General Public License
 *  along with this program. If not, see <https://www.gnu.org/licenses/>.
 */
#ifndef SETTINGSDIALOG_HPP
#define SETTINGSDIALOG_HPP

#include <string>
#include <vector>
#include <array>

#include <QStandardItemModel>
#include <QHBoxLayout>
#include <QStringList>
#include <QTreeWidget>
#include <QDialog>
#include <cstdint>
#include <QString>
#include <QWidget>
#include <QColor>
#include <QMutex>

#include <RMG-Core/RomSettings.hpp>
#include <RMG-Core/RomHeader.hpp>
#include <RMG-Core/Plugins.hpp>
#include <RMG-Core/Rom.hpp>

// needed for KeyBindButton in ui_SettingsDialog
#include "UserInterface/Widget/KeybindButton.hpp"
#include "UserInterface/Widget/VRFixesWidget.hpp"

using namespace UserInterface::Widget;

#include "ui_SettingsDialog.h"

namespace UserInterface
{
namespace Dialog
{
class HunterControlDialog;
class SettingsDialog : public QDialog, private Ui::SettingsDialog
{
    Q_OBJECT

    HunterControlDialog* xrHunterPanel=nullptr;

  private:
    enum class SettingsDialogAction
    {
      ConnectSignals = 0,
      LoadSettings,
      LoadDefaultSettings,
      SaveSettings
    };

    bool showGameSettings = false;

    QString currentGameFile;
    CoreRomType     currentGameType;
    CoreRomHeader   currentGameHeader;
    CoreRomSettings currentGameSettings;
    CoreRomSettings defaultGameSettings;
    std::string     gameSection;

    int             keybindButtonTimerId  = -1;
    int             keybindButtonTimeLeft = 5;
    KeybindButton*  currentKeybindButton  = nullptr;

    QColor currentBackgroundColor;
    QColor currentTextColor;

    std::vector<CorePlugin> pluginList;

    // XR strength/convergence are previewed live but remain normal dialog
    // settings: Cancel restores the values that were active on entry.
    bool  xrLiveTuningReady = false;
    bool  xrModeChangedInDialog = false;
    bool  xrLiveTuningCommitted = false;
    bool xrLayerRotationsReset = false;
    bool xrLayerRotationPreview = false;
    std::array<float, 3> initialHudRotation{}, initialBackgroundRotation{};
    void resetVrSceneLayers();
    float initialXrStereoStrength = 1.5f;
    float initialXrStereoConvergence = 0.10f;

    int initialXrHudPlacement=1;
    void setupDesktopDisplay();
    void setupVRResolution();
    QSlider* xrResolutionScale = nullptr;
    void setupMixedReality();
    QWidget*xrMixedRealityPage=nullptr;QComboBox*xrMrMode=nullptr;QCheckBox*xrMrHide=nullptr;
    int initialMrMode=0;bool initialMrHide=true;
    int initialMrKeyRgb=0xff00ff,xrMrKeyRgb=0xff00ff;
    void syncQuestSizing(bool initial=false);
    std::uint64_t questSizingSeen=0,questQuickSeen=0,questQuickSavedSeen=0;
    void setupStandaloneSbs();
    void setupVRNumericControls();
    void setupStereoWindow();void previewStereoWindow();
    QGroupBox* stereoWindowGroup=nullptr;QSlider* stereoWindowDepth=nullptr;
    bool initialStereoWindow=false;float initialStereoWindowDepth=2.f;
    void previewStandaloneSbs();
    QGroupBox* sbsGroup=nullptr;
    QSlider *sbsSize=nullptr,*sbsDepth=nullptr,*sbsConvergence=nullptr;
    float initialSbsSize=1,initialSbsDepth=1,initialSbsConvergence=2.5f;
    bool initialQuestControllers=true;
    QCheckBox* xrQuestControllers=nullptr;
    int initialDesktopDisplay=0,initialXrMode=0;
    QComboBox* xrDesktopDisplay=nullptr;
    float initialXrHudWidth=2.f,initialXrHudDistance=2.5f,initialXrHudOffsetX=0.f,initialXrHudOffsetY=.15f;
    int initialGameCameraLock=0;
    float initialWorldScale=1,initialWorldX=0,initialWorldY=0,initialWorldDepth=0,initialWorldYaw=0,initialWorldPitch=0,initialWorldRoll=0;
    int initialBackgroundEnabled=0,initialBackgroundPlacement=1;
    float initialBackgroundWidth=20,initialBackgroundDistance=20,initialBackgroundX=0,initialBackgroundY=0;
    float initialBackgroundHeight=0,initialBackgroundParallax=1;int initialBackgroundCopies=0;
    double xrBackgroundAspect=4.0/3.0;
    void syncBackgroundAspect(bool widthChanged);
    void previewXrBackground();
    void previewXrWorld();
    void previewXrHud();
    Widget::VRFixesWidget* vrFixesWidget=nullptr;
    QPushButton* xrSaveToGame=nullptr;
    QCheckBox* xrUseGameProfile=nullptr;
    QLabel* xrProfileLabel=nullptr;
    QTabWidget* xrSettingsTabs=nullptr;
    QCheckBox* xrCaptureHotkey = nullptr;
    bool xrGameProfileMode=false;
    float xrFloat(SettingsID id);
    int xrInt(SettingsID id);
    bool writeVRValues(bool toGame, bool saveMode = true);
    bool saveCurrentVRToGame();
    bool canPreviewVR();
    bool isRunningVRProfileGame() const;
    void updateVRProfileControls();
    void loadVRSettings(void);
    void loadDefaultVRSettings(void);
    void saveVRSettings(void);

    int currentIndex(void);

    void restoreDefaults(int);
    void loadSettings(int);
    void saveSettings(int);

    void loadCoreSettings(void);
    void loadGameSettings(void);
    void loadGameCoreSettings(void);
    void loadGamePluginSettings(void);
    void loadPluginSettings(void);
    void loadDirectorySettings(void);
    void load64DDSettings(void);
    void loadHotkeySettings(void);
    void loadInterfaceGeneralSettings(void);
    void loadInterfaceEmulationSettings(void);
    void loadInterfaceRomBrowserSettings(void);
    void loadInterfaceLogSettings(void);
    void loadInterfaceOSDSettings(void);
    void loadInterfaceNetplaySettings(void);

    void loadDefaultCoreSettings(void);
    void loadDefaultGameSettings(void);
    void loadDefaultGameCoreSettings(void);
    void loadDefaultGamePluginSettings(void);
    void loadDefaultPluginSettings(void);
    void loadDefaultDirectorySettings(void);
    void loadDefault64DDSettings(void);
    void loadDefaultHotkeySettings(void);
    void loadDefaultInterfaceGeneralSettings(void);
    void loadDefaultInterfaceEmulationSettings(void);
    void loadDefaultInterfaceRomBrowserSettings(void);
    void loadDefaultInterfaceLogSettings(void);
    void loadDefaultInterfaceOSDSettings(void);
    void loadDefaultInterfaceNetplaySettings(void);

    void saveSettings(void);
    void saveCoreSettings(void);
    void saveGameSettings(void);
    void saveGameCoreSettings(void);
    void saveGamePluginSettings(void);
    void savePluginSettings(void);
    void saveDirectorySettings(void);
    void save64DDSettings(void);
    void saveHotkeySettings(void);
    void saveInterfaceGeneralSettings(void);
    void saveInterfaceEmulationSettings(void);
    void saveInterfaceRomBrowserSettings(void);
    void saveInterfaceLogSettings(void);
    void saveInterfaceOSDSettings(void);
    void saveInterfaceNetplaySettings(void);

    void commonHotkeySettings(SettingsDialogAction);
    void commonPluginSettings(SettingsDialogAction);

    void setIconsForEmulationInfoText(void);
    void hideEmulationInfoText(void);

    void chooseDirectory(QLineEdit *, QString caption);
    void chooseFile(QLineEdit *, QString caption, QString filter = "", QStringList md5List = {});
    void chooseColor(QPushButton *, QColor *, bool skipChoice = false);

    bool applyPluginSettings(void);

  protected:
    void closeEvent(QCloseEvent* event) Q_DECL_OVERRIDE;
    void timerEvent(QTimerEvent* event) Q_DECL_OVERRIDE;

  private slots:
    void on_buttonBox_clicked(QAbstractButton *);

    void on_changeScreenShotDirButton_clicked(void);
    void on_changeSaveStateDirButton_clicked(void);
    void on_changeSaveSramDirButton_clicked(void);

    void on_changeJapaneseIPLRomPathButton_clicked(void);
    void on_changeAmericanIPLRomPathButton_clicked(void);
    void on_changeDevelopmentIPLRomPathButton_clicked(void);

    void on_clearJapaneseIPLRomPathButton_clicked(void);
    void on_clearAmericanIPLRomPathButton_clicked(void);
    void on_clearDevelopmentIPLRomPathButton_clicked(void);

    void on_changeBackgroundColorButton_clicked(void);
    void on_changeTextColorButton_clicked(void);

    void on_KeybindButton_KeybindingChanged(KeybindButton* button);
    void on_KeybindButton_Clicked(KeybindButton* button);

    void on_xrHudPlacementComboBox_currentIndexChanged(int);
    void on_xrHudSizeSlider_valueChanged(int);
    void on_xrWorldSizeSlider_valueChanged(int);
    void on_xrWorldXSlider_valueChanged(int);
    void on_xrWorldYSlider_valueChanged(int);
    void on_xrWorldDepthSlider_valueChanged(int);
    void on_xrWorldResetButton_clicked();
    void on_xrHudDistanceSlider_valueChanged(int);
    void on_xrBackgroundGroupBox_toggled(bool);
    void on_xrBackgroundSizeSlider_valueChanged(int);
    void on_xrBackgroundHeightSlider_valueChanged(int);
    void on_xrBackgroundLockAspectCheckBox_toggled(bool);
    void on_xrBackgroundCopiesSlider_valueChanged(int);
    void on_xrBackgroundParallaxSlider_valueChanged(int);
    void on_xrBackgroundPlacementComboBox_currentIndexChanged(int);
    void on_xrBackgroundOffsetXSlider_valueChanged(int);
    void on_xrBackgroundOffsetYSlider_valueChanged(int);
    void on_xrBackgroundDistanceSlider_valueChanged(int);
    void on_xrBackgroundResetButton_clicked();
    void on_xrHudOffsetXSlider_valueChanged(int);
    void on_xrHudOffsetYSlider_valueChanged(int);
    void on_xrHudResetButton_clicked();
    void on_xrModeComboBox_currentIndexChanged(int);
    void on_xrStereoStrengthDoubleSpinBox_valueChanged(double);
    void on_xrStereoStrengthSlider_valueChanged(int);
    void on_xrStereoConvergenceDoubleSpinBox_valueChanged(double);
    void on_xrStereoConvergenceSlider_valueChanged(int);

    void on_coreCpuEmulatorComboBox_currentIndexChanged(int);

    void on_changeNTSCPifRomButton_clicked(void);
    void on_changePALPifRomButton_clicked(void);
  signals:
    void VRTabActive(bool active);
    void RequestXrCapture();

  public:
    SettingsDialog(QWidget *parent, QString file = "");
    ~SettingsDialog(void);

    void ShowGameTab(void);
    void ShowVRTab(void);
    void ShowShaderHunter();
    void done(int result) override;
    void ShowGameVRTab(void);
};
} // namespace Dialog
} // namespace UserInterface

#endif // SETTINGSDIALOG_HPP
