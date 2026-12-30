#pragma once

#ifdef RMG_XR

#include <QWidget>
#include <QTimer>
#include <string>

#include "3rdParty/mupen64plus-video-GLideN64/src/RMGXRHunterAPI.h"

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QSlider;
class QLabel;
class QPushButton;
class QTableWidget;
class QLineEdit;
class QTabWidget;

#ifndef _WIN32
class QLibrary;
#endif

namespace UserInterface::Dialog
{
class HunterProfileEditor;
class HunterControlDialog final : public QWidget
{
    Q_OBJECT

public:
    explicit HunterControlDialog(QWidget* parent = nullptr,bool embedded = false);
    ~HunterControlDialog() override;
    bool requestSourceCapture(unsigned frames = 0);
    bool confirmDiscardEdits();
    void setGameScope(const std::string& romTitle, bool running);

protected:
    void closeEvent(QCloseEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private slots:
    void refreshFromPlugin();
    void onEnableChanged(bool checked);
    void setSelectionPreview(unsigned mode);
    void resetSelectionPreview();
    void onIsolateChanged(bool checked);
    void onFilterChanged(int index);
    void onScopeChanged(int index);
    void onRenderModeChanged(int index);
    void onDistanceChanged(double value);
    void onScaleChanged(double value);
    void onOffsetXChanged(double value);
    void onOffsetYChanged(double value);
    void onOpacityChanged(double value);
    void onPreviousClicked();
    void onNextClicked();
    void onRefreshClicked();
    void onResetOverrideClicked();
    void onSaveProfileClicked();
    void onReloadProfileClicked();
    void onTableSelectionChanged();

private:
    friend struct HunterControlDialogTest;
    bool resolveApi();
    void clearApi();
    bool sendCommand(std::uint32_t command, std::uint64_t value = 0);
    bool sendFloatCommand(std::uint32_t command, float value);
    void setConnectionStatus(const QString& text, bool error = false);
    void rebuildTable(const RMGXRHunterState& state);
    QString currentPluginDescription() const;
    void filterTable();
    void syncDocumentControls(bool syncPlacement = true);
    void stopPreview();
    void showOfflineProfile();
    bool offlineProfile = false;
    bool embedded = false;
    RMGXRHunterState lastState{};

    RMGXRHunterGetStateFn getStateFn = nullptr;
    RMGXRHunterGetCandidateFn getCandidateFn = nullptr;
    RMGXRHunterCommandFn commandFn = nullptr;
    RMGXRHunterPreviewProfileFn previewProfileFn = nullptr;

#ifndef _WIN32
    QLibrary* pluginLibrary = nullptr;
#endif

    QLabel* connectionLabel = nullptr;
    QLabel* sessionLabel = nullptr;
    QLabel* selectionLabel = nullptr;
    QLabel* routingStatusLabel = nullptr;
    QCheckBox* enableCheckBox = nullptr;
    QComboBox* selectionPreviewComboBox = nullptr;
    QPushButton* chooseSelectionColorButton = nullptr;
    unsigned selectionColor = 0xff32e6U;
    QCheckBox* isolateCheckBox = nullptr;
    QComboBox* filterComboBox = nullptr;
    QComboBox* scopeComboBox = nullptr;
    QComboBox* renderModeComboBox = nullptr;
    QDoubleSpinBox* distanceSpinBox = nullptr;
    QDoubleSpinBox* scaleSpinBox = nullptr;
    QDoubleSpinBox* offsetXSpinBox = nullptr;
    QDoubleSpinBox* offsetYSpinBox = nullptr;
    QDoubleSpinBox* opacitySpinBox = nullptr;
    QPushButton* previousButton = nullptr;
    QPushButton* nextButton = nullptr;
    QPushButton* refreshButton = nullptr;
    QPushButton* captureTraceButton = nullptr;
    QPushButton* panicResetButton = nullptr;
    QPushButton* resetOverrideButton = nullptr;
    QPushButton* saveProfileButton = nullptr;
    QPushButton* reloadProfileButton = nullptr;
    QTableWidget* tableWidget = nullptr;
    HunterProfileEditor* profileEditor = nullptr;
    QTabWidget* tabs = nullptr;
    QLineEdit* searchEdit = nullptr;
    QLabel* searchStatus = nullptr;
    QLabel* profileStatusLabel = nullptr;
    QCheckBox* profileCheckBox = nullptr;
    QCheckBox* detailsCheckBox = nullptr;
    QCheckBox* freezeCheckBox = nullptr;
    QSlider* sizeSlider = nullptr;
    QSlider* depthSlider = nullptr;
    QSlider* offsetXSlider = nullptr;
    QSlider* offsetYSlider = nullptr;
    QTimer refreshTimer;

    int pendingPreview=-1;
    bool updatingUi = false;
    std::uint64_t lastSelectedKey = 0;
};
}

#endif // RMG_XR
