#include "HunterControlDialog.hpp"
#include "../VRNumericControls.hpp"
#include "HunterProfileEditor.hpp"

#ifdef RMG_XR

#include "RMG-Core/Directories.hpp"
#include "RMG-Core/Settings.hpp"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QColorDialog>
#include <QCloseEvent>
#include <QComboBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFileInfo>
#include <QFontMetrics>
#include <QGridLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QHideEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QTabWidget>
#include <QSplitter>
#include <QScrollArea>
#include <QScreen>
#include <QMessageBox>
#include <QLibrary>
#include <QPushButton>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QShowEvent>
#include <QStandardItemModel>
#include <QStringList>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include <cstring>
#include <array>
#include <algorithm>

namespace UserInterface::Dialog
{
namespace
{
QString idString(std::uint64_t value)
{
    return QStringLiteral("%1").arg(static_cast<qulonglong>(value), 16, 16, QLatin1Char('0'));
}

QString percentString(float value)
{
    return QStringLiteral("%1%").arg(value * 100.0f, 0, 'f', 0);
}

QString positionString(float x, float y)
{
    return QStringLiteral("%1, %2").arg(x, 0, 'f', 3).arg(y, 0, 'f', 3);
}

QString scopeName(std::uint32_t scope)
{
    switch (scope) {
    case RMGXR_HUNTER_SCOPE_PIPELINE: return QObject::tr("Shader group");
    case RMGXR_HUNTER_SCOPE_MATERIAL: return QObject::tr("Material");
    case RMGXR_HUNTER_SCOPE_ELEMENT: return QObject::tr("Draw element");
    }
    return QObject::tr("Shader group");
}

QString renderModeName(std::uint32_t mode)
{
    switch (mode) {
    case RMGXR_HUNTER_RENDER_DEFAULT_WORLD: return QObject::tr("Normal rendering");
    case RMGXR_HUNTER_RENDER_HEADLOCKED_HUD: return QObject::tr("Headlocked HUD");
    case RMGXR_HUNTER_RENDER_WORLD_LOCKED_SCREEN: return QObject::tr("World-locked Screen");
    case RMGXR_HUNTER_RENDER_FULLSCREEN: return QObject::tr("Fullscreen");
    case RMGXR_HUNTER_RENDER_MONO: return QObject::tr("Mono");
    case RMGXR_HUNTER_RENDER_FAR_BACKGROUND: return QObject::tr("Far Background");
    case RMGXR_HUNTER_RENDER_SKIP: return QObject::tr("Hide");
    case RMGXR_HUNTER_RENDER_CUSTOM_DEPTH: return QObject::tr("Custom Depth");
    case RMGXR_HUNTER_RENDER_MANUAL_HUD:return QObject::tr("HUD (fixed screen)");
    case RMGXR_HUNTER_RENDER_MANUAL_WORLD:return QObject::tr("World (3D)");
    case RMGXR_HUNTER_RENDER_MANUAL_BACKGROUND:return QObject::tr("Background");
    }
    return QObject::tr("Default / World");
}

std::uint64_t encodeFloat(float value)
{
    std::uint32_t bits = 0;
    static_assert(sizeof(bits) == sizeof(value), "Hunter float ABI requires 32-bit float");
    std::memcpy(&bits, &value, sizeof(bits));
    return bits;
}

QStringList candidatePluginFiles()
{
    QStringList result;
    const QString configured = QString::fromStdString(CoreSettingsGetStringValue(SettingsID::Core_GFX_Plugin));
    const QString pluginDirectory = QString::fromStdString(CoreGetPluginDirectory().string());
    const QString gfxDirectory = pluginDirectory + QDir::separator() + QStringLiteral("GFX");

    if (!configured.isEmpty()) {
        const QFileInfo configuredInfo(configured);
        result.push_back(configuredInfo.isAbsolute() ? configuredInfo.absoluteFilePath()
                                                     : gfxDirectory + QDir::separator() + configured);
    }

#ifdef _WIN32
    result.push_back(gfxDirectory + QDir::separator() + QStringLiteral("mupen64plus-video-GLideN64.dll"));
#else
    result.push_back(gfxDirectory + QDir::separator() + QStringLiteral("mupen64plus-video-GLideN64.so"));
#endif

    const QDir directory(gfxDirectory);
    for (const QFileInfo& info : directory.entryInfoList(QDir::Files)) {
        if (info.fileName().contains(QStringLiteral("GLideN64"), Qt::CaseInsensitive))
            result.push_back(info.absoluteFilePath());
    }
    result.removeDuplicates();
    return result;
}
}

HunterControlDialog::HunterControlDialog(QWidget* parent,bool embed)
    : QWidget(parent,embed?Qt::Widget:Qt::Dialog),embedded(embed)
{
    setWindowTitle(tr("XRM64 - Shader Hunter"));
    if(!embedded)setWindowFlag(Qt::WindowContextHelpButtonHint, false);
    QFont readable=font();if(QFontMetrics(readable).height()<16)readable.setPixelSize(14);setFont(readable);
    if(!embedded){
        setMinimumSize(840,560);
        const auto available=screen()->availableGeometry();resize(qMin(1160,available.width()-40),qMin(780,available.height()-40));
    }

    auto* rootLayout = new QVBoxLayout(this);

    connectionLabel = new QLabel(this);
    connectionLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    rootLayout->addWidget(connectionLabel);
    tabs=new QTabWidget(this);tabs->setObjectName("hunterTabs");rootLayout->addWidget(tabs,1);
    auto* livePage=new QWidget(tabs);auto* liveLayout=new QVBoxLayout(livePage);
    tabs->addTab(livePage,tr("Find && adjust"));
    const auto profileDirectory=(CoreGetUserDataDirectory()/"RMG-XR"/"HunterProfiles").u8string();
    profileEditor=new HunterProfileEditor(QString::fromUtf8(reinterpret_cast<const char*>(profileDirectory.data()),qsizetype(profileDirectory.size())),tabs);
    profileEditor->previewActive=[this](const rmgxr::hunter_profile::Profile&draft,bool dirty){
        if(!resolveApi()||!previewProfileFn)return false;std::ostringstream output;if(!rmgxr::hunter_profile::Write(output,draft))return false;const auto csv=output.str();const auto name=profileEditor->gameName().toUtf8();std::array<char,64>game{};if(name.size()>=64)return false;std::copy(name.begin(),name.end(),game.begin());return previewProfileFn(game.data(),csv.data(),unsigned(csv.size()),dirty?1:0)!=0;
    };
    profileEditor->changed=[this]{syncDocumentControls();};
    profileEditor->previewChanged=[this](bool on){onEnableChanged(on);};
    tabs->addTab(profileEditor,tr("Game profiles"));
    connect(tabs,&QTabWidget::currentChanged,this,[this](int index){if(index==0){profileEditor->followRunningGame();syncDocumentControls();}});
    auto* steps=new QLabel(tr("Select an item and choose a preview effect. Use Action to save a rule."),livePage);
    steps->setWordWrap(true);liveLayout->addWidget(steps);


    auto* controlGroup = new QGroupBox(tr("Find an item"), this);
    auto* controlLayout = new QGridLayout(controlGroup);

    enableCheckBox = new QCheckBox(tr("Preview changes"), controlGroup);
    selectionPreviewComboBox = new QComboBox(controlGroup);
    selectionPreviewComboBox->addItem(tr("Off"), RMGXR_HUNTER_PREVIEW_OFF);
    selectionPreviewComboBox->addItem(tr("Hide"), RMGXR_HUNTER_PREVIEW_HIDE);
    selectionPreviewComboBox->addItem(tr("Flash"), RMGXR_HUNTER_PREVIEW_FLASH);
    selectionPreviewComboBox->addItem(tr("Color"), RMGXR_HUNTER_PREVIEW_COLOR);
    selectionPreviewComboBox->setToolTip(tr("Temporarily apply an effect to the selected shader."));
    selectionPreviewComboBox->setEnabled(false);
    chooseSelectionColorButton = new QPushButton(tr("Choose color…"), controlGroup);
    chooseSelectionColorButton->setEnabled(false);
    isolateCheckBox = new QCheckBox(tr("Show only this item"), controlGroup);
    isolateCheckBox->setToolTip(tr("Diagnostic: hide every draw outside the selected Pipeline, Material or Element."));

    scopeComboBox = new QComboBox(controlGroup);
    scopeComboBox->addItem(tr("Shader group"), RMGXR_HUNTER_SCOPE_PIPELINE);
    scopeComboBox->addItem(tr("Texture / material"), RMGXR_HUNTER_SCOPE_MATERIAL);
    scopeComboBox->addItem(tr("One draw element"), RMGXR_HUNTER_SCOPE_ELEMENT);

    filterComboBox = new QComboBox(controlGroup);
    filterComboBox->addItem(tr("HUD"), RMGXR_HUNTER_FILTER_HUD);
    filterComboBox->addItem(tr("Backgrounds"), RMGXR_HUNTER_FILTER_BACKGROUND);
    filterComboBox->addItem(tr("World"), RMGXR_HUNTER_FILTER_WORLD);
    filterComboBox->addItem(tr("Unknown"), RMGXR_HUNTER_FILTER_UNKNOWN);
    filterComboBox->addItem(tr("All items"), RMGXR_HUNTER_FILTER_ALL);

    previousButton = new QPushButton(tr("◀ Previous"), controlGroup);
    nextButton = new QPushButton(tr("Next ▶"), controlGroup);
    refreshButton = new QPushButton(tr("Find new items"), controlGroup);
    captureTraceButton = new QPushButton(tr("Capture draw trace"), controlGroup);
    captureTraceButton->setToolTip(tr("Capture up to 8192 drawer observations / 4 MiB. Skip up to 120 display-only frames to find original draws. No textures or RAM are saved. Resume emulation to capture a paused scene. Output: RMG-XR/RenderTraces in the user data folder."));
    connect(captureTraceButton, &QPushButton::clicked, this, [this]{sendCommand(RMGXR_HUNTER_COMMAND_CAPTURE_TRACE);});
    panicResetButton = new QPushButton(tr("Restore normal view"), controlGroup);
    panicResetButton->setToolTip(tr("Turn off preview and the game profile, and clear current rules. The saved profile file is kept; reload it to restore saved rules."));
    panicResetButton->setStyleSheet(QStringLiteral("QPushButton { color: white; background: #b22222; font-weight: bold; padding: 4px 10px; }"));

    controlLayout->addWidget(enableCheckBox,0,0,1,6);
    controlLayout->addWidget(new QLabel(tr("Show:"),controlGroup),1,0);controlLayout->addWidget(filterComboBox,1,1,1,3);controlLayout->addWidget(previousButton,1,4);controlLayout->addWidget(nextButton,1,5);
    controlLayout->addWidget(new QLabel(tr("Match:"),controlGroup),2,0);controlLayout->addWidget(scopeComboBox,2,1,1,3);controlLayout->addWidget(refreshButton,2,4,1,2);
    scopeComboBox->setToolTip(tr("Shader group changes every matching draw. Texture / material is more specific. One draw element is the narrowest match."));
    controlLayout->addWidget(isolateCheckBox,3,0,1,6);
    auto* selectionPreviewLabel = new QLabel(tr("Preview effect:"), controlGroup);
    selectionPreviewLabel->setBuddy(selectionPreviewComboBox);
    controlLayout->addWidget(selectionPreviewLabel,4,0);
    controlLayout->addWidget(selectionPreviewComboBox,4,1,1,3);
    controlLayout->addWidget(chooseSelectionColorButton,4,4,1,2);
    profileCheckBox=new QCheckBox(tr("Apply saved fixes automatically"),controlGroup);
    profileCheckBox->setToolTip(tr("Apply enabled Hide rules for this game. Save the game profile to remember this switch."));

    connect(profileCheckBox,&QCheckBox::toggled,this,[this](bool on){if(!updatingUi)profileEditor->setAutomatic(on);});
    liveLayout->addWidget(controlGroup);

    auto* overrideGroup = new QGroupBox(tr("Adjust selected item"), this);
    auto* overrideLayout = new QGridLayout(overrideGroup);

    renderModeComboBox = new QComboBox(overrideGroup);
    renderModeComboBox->addItem(tr("Automatic (default)"),RMGXR_HUNTER_RENDER_DEFAULT_WORLD);
    renderModeComboBox->addItem(tr("Hide"),RMGXR_HUNTER_RENDER_SKIP);
    renderModeComboBox->addItem(tr("HUD / interface"),RMGXR_HUNTER_RENDER_MANUAL_HUD);
    renderModeComboBox->addItem(tr("World / 3D object"),RMGXR_HUNTER_RENDER_MANUAL_WORLD);
    renderModeComboBox->addItem(tr("Background"),RMGXR_HUNTER_RENDER_MANUAL_BACKGROUND);

    distanceSpinBox = new QDoubleSpinBox(overrideGroup);
    distanceSpinBox->setRange(0.05, 100.0);
    distanceSpinBox->setDecimals(2);
    distanceSpinBox->setSingleStep(0.05);
    distanceSpinBox->setSuffix(tr(" m"));

    scaleSpinBox = new QDoubleSpinBox(overrideGroup);
    scaleSpinBox->setRange(0.01, 10.0);
    scaleSpinBox->setDecimals(3);
    scaleSpinBox->setSingleStep(0.05);

    offsetXSpinBox = new QDoubleSpinBox(overrideGroup);
    offsetXSpinBox->setRange(-2.0, 2.0);
    offsetXSpinBox->setDecimals(3);
    offsetXSpinBox->setSingleStep(0.01);

    offsetYSpinBox = new QDoubleSpinBox(overrideGroup);
    offsetYSpinBox->setRange(-2.0, 2.0);
    offsetYSpinBox->setDecimals(3);
    offsetYSpinBox->setSingleStep(0.01);

    opacitySpinBox = new QDoubleSpinBox(overrideGroup);
    opacitySpinBox->setRange(0.0, 1.0);
    opacitySpinBox->setDecimals(2);
    opacitySpinBox->setSingleStep(0.05);

    resetOverrideButton = new QPushButton(tr("Reset this item"), overrideGroup);
    saveProfileButton = new QPushButton(tr("Save for this game"), overrideGroup);
    reloadProfileButton = new QPushButton(tr("Undo unsaved changes"), overrideGroup);
    routingStatusLabel = new QLabel(overrideGroup);
    routingStatusLabel->setWordWrap(true);

    overrideLayout->addWidget(new QLabel(tr("Action"),overrideGroup),0,0);overrideLayout->addWidget(renderModeComboBox,0,1,1,2);
    auto* editProfile=new QPushButton(tr("Manage saved rules..."),overrideGroup);connect(editProfile,&QPushButton::clicked,this,[this]{tabs->setCurrentWidget(profileEditor);});
    overrideLayout->addWidget(routingStatusLabel,6,0,1,3);overrideLayout->addWidget(resetOverrideButton,7,0,1,3);overrideLayout->addWidget(editProfile,8,0,1,3);
    profileStatusLabel=new QLabel(overrideGroup);profileStatusLabel->setWordWrap(true);
    sizeSlider=new QSlider(Qt::Horizontal,overrideGroup);sizeSlider->setObjectName("hunterSizeSlider");sizeSlider->setRange(1,1000);sizeSlider->setValue(100);
    depthSlider=new QSlider(Qt::Horizontal,overrideGroup);depthSlider->setObjectName("hunterDepthSlider");depthSlider->setRange(5,10000);depthSlider->setValue(150);
    overrideLayout->addWidget(new QLabel(tr("Size"),overrideGroup),1,0);overrideLayout->addWidget(sizeSlider,1,1);overrideLayout->addWidget(scaleSpinBox,1,2);
    overrideLayout->addWidget(new QLabel(tr("Depth"),overrideGroup),2,0);overrideLayout->addWidget(depthSlider,2,1);overrideLayout->addWidget(distanceSpinBox,2,2);
    VRNumericControls::Bind(this,sizeSlider,scaleSpinBox,100,2,tr(" x"));sizeSlider->setSingleStep(1);sizeSlider->setPageStep(1);scaleSpinBox->setSingleStep(.01);VRNumericControls::Bind(this,depthSlider,distanceSpinBox,100,2,tr(" m"));
    VRNumericControls::ResetButton(this,sizeSlider,100);VRNumericControls::ResetButton(this,depthSlider,150);
    connect(sizeSlider,&QSlider::valueChanged,this,[this](int v){if(!updatingUi)onScaleChanged(v/100.);});
    connect(depthSlider,&QSlider::valueChanged,this,[this](int v){if(!updatingUi)onDistanceChanged(v/100.);});
    offsetXSlider=VRNumericControls::AddHunterOffset(this,overrideLayout,3,tr("Horizontal offset (right +)"),QStringLiteral("hunterOffsetXSlider"),offsetXSpinBox);
    offsetYSlider=VRNumericControls::AddHunterOffset(this,overrideLayout,4,tr("Vertical offset (up +)"),QStringLiteral("hunterOffsetYSlider"),offsetYSpinBox);
    connect(offsetXSlider,&QSlider::valueChanged,this,[this](int value){onOffsetXChanged(value/100.);});
    connect(offsetYSlider,&QSlider::valueChanged,this,[this](int value){onOffsetYChanged(value/100.);});
    auto*hint=new QLabel(tr("Choose HUD, World or Background to adjust placement. For World, 1.50 m means no extra depth offset."),overrideGroup);
    hint->setWordWrap(true);overrideLayout->addWidget(hint,5,0,1,3);
    opacitySpinBox->hide();
    liveLayout->addWidget(overrideGroup);

    sessionLabel = new QLabel(this);
    selectionLabel = new QLabel(this);
    selectionLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    liveLayout->addWidget(sessionLabel);
    liveLayout->addWidget(selectionLabel);

    auto* searchRow=new QHBoxLayout;
    searchEdit=new QLineEdit(livePage);searchEdit->setObjectName("hunterSearch");searchEdit->setPlaceholderText(tr("Search items..."));searchEdit->setClearButtonEnabled(true);
    detailsCheckBox=new QCheckBox(tr("Advanced"),livePage);searchStatus=new QLabel(livePage);
    freezeCheckBox=new QCheckBox(tr("Keep list still"),livePage);freezeCheckBox->setObjectName("hunterFreezeList");freezeCheckBox->setChecked(true);freezeCheckBox->setToolTip(tr("Keep rows and selection stable while the game moves. Refresh explicitly to discover new groups."));
    connect(freezeCheckBox,&QCheckBox::toggled,this,[this](bool frozen){sendCommand(RMGXR_HUNTER_COMMAND_FREEZE_LIST,frozen);});
    searchRow->addWidget(freezeCheckBox);searchRow->addWidget(searchEdit,1);searchRow->addWidget(searchStatus);searchRow->addWidget(detailsCheckBox);liveLayout->addLayout(searchRow);
    tableWidget = new QTableWidget(this);
    tableWidget->setColumnCount(12);
    tableWidget->setHorizontalHeaderLabels({tr("#"), tr("Selected Key"), tr("Scope"), tr("Item"),
                                            tr("Primitive"), tr("Action"), tr("Rule"), tr("Target"),
                                            tr("Centre"), tr("Area"), tr("Frames"), tr("Age")});
    tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableWidget->setAlternatingRowColors(true);
    tableWidget->verticalHeader()->setVisible(false);
    tableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    tableWidget->horizontalHeader()->setResizeContentsPrecision(32);
    tableWidget->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    liveLayout->addWidget(tableWidget,1);
    for(int col:{1,2,4,7,8,9,10,11})tableWidget->setColumnHidden(col,true);
    connect(searchEdit,&QLineEdit::textChanged,this,[this]{filterTable();});
    connect(detailsCheckBox,&QCheckBox::toggled,this,[this](bool shown){for(int col:{1,2,4,7,8,9,10,11})tableWidget->setColumnHidden(col,!shown);});

    auto* helpLabel=new QLabel(tr("Changes preview live. Save for this game keeps them; Undo restores your last save. Closing stops Flash and Show only."),livePage);
    helpLabel->setWordWrap(true);liveLayout->addWidget(helpLabel);

    // Reuse the same controls and shared draft in a stable two-pane workflow.
    rootLayout->removeWidget(connectionLabel);auto*header=new QHBoxLayout;header->addWidget(connectionLabel,1);header->addWidget(captureTraceButton);header->addWidget(panicResetButton);rootLayout->insertLayout(0,header);
    for(auto*w:{static_cast<QWidget*>(controlGroup),static_cast<QWidget*>(overrideGroup),static_cast<QWidget*>(tableWidget),static_cast<QWidget*>(sessionLabel),static_cast<QWidget*>(selectionLabel)})liveLayout->removeWidget(w);
    liveLayout->removeItem(searchRow);searchRow->setParent(nullptr);
    auto*split=new QSplitter(Qt::Horizontal,livePage);split->setObjectName("hunterMainSplit");split->setChildrenCollapsible(false);
    auto*browser=new QWidget(split);auto*browserLayout=new QVBoxLayout(browser);browserLayout->setContentsMargins(0,0,0,0);browserLayout->addWidget(controlGroup);browserLayout->addLayout(searchRow);browserLayout->addWidget(tableWidget,1);browserLayout->addWidget(sessionLabel);
    auto*editor=new QWidget;auto*editorLayout=new QVBoxLayout(editor);editorLayout->setContentsMargins(8,0,0,0);selectionLabel->setWordWrap(true);editorLayout->addWidget(selectionLabel);editorLayout->addWidget(overrideGroup);
    auto*saveGroup=new QGroupBox(tr("Keep your changes"),editor);auto*saveLayout=new QVBoxLayout(saveGroup);saveLayout->addWidget(profileCheckBox);saveLayout->addWidget(profileStatusLabel);saveLayout->addWidget(saveProfileButton);saveLayout->addWidget(reloadProfileButton);editorLayout->addWidget(saveGroup);editorLayout->addStretch();
    auto*editorScroll=new QScrollArea(split);editorScroll->setObjectName("hunterAdjustPane");editorScroll->setWidgetResizable(true);editorScroll->setFrameShape(QFrame::NoFrame);editorScroll->setWidget(editor);editorScroll->setMinimumWidth(330);split->addWidget(browser);split->addWidget(editorScroll);split->setStretchFactor(0,3);split->setStretchFactor(1,2);split->setSizes({660,420});
    liveLayout->removeWidget(helpLabel);liveLayout->addWidget(split,1);liveLayout->addWidget(helpLabel);
    isolateCheckBox->hide();routingStatusLabel->hide();sessionLabel->hide();
    connect(detailsCheckBox,&QCheckBox::toggled,this,[this](bool on){isolateCheckBox->setVisible(on);routingStatusLabel->setVisible(on);sessionLabel->setVisible(on);});
    saveProfileButton->setToolTip(tr("Save this game's shared draft from either tab. Saved rules can apply automatically when the game starts."));

    connect(enableCheckBox, &QCheckBox::toggled, this, &HunterControlDialog::onEnableChanged);
    connect(selectionPreviewComboBox, &QComboBox::currentIndexChanged, this, [this] {
        setSelectionPreview(selectionPreviewComboBox->currentData().toUInt());
    });
    connect(chooseSelectionColorButton, &QPushButton::clicked, this, [this] {
        const QColor chosen = QColorDialog::getColor(QColor::fromRgb(selectionColor), this,
            tr("Shader preview color"));
        if (!chosen.isValid())
            return;
        selectionColor = chosen.rgb() & 0xffffffU;
        setSelectionPreview(selectionPreviewComboBox->currentData().toUInt());
    });
    connect(isolateCheckBox, &QCheckBox::toggled, this, &HunterControlDialog::onIsolateChanged);
    connect(filterComboBox, &QComboBox::currentIndexChanged, this, &HunterControlDialog::onFilterChanged);
    connect(scopeComboBox, &QComboBox::currentIndexChanged, this, &HunterControlDialog::onScopeChanged);
    connect(renderModeComboBox, &QComboBox::currentIndexChanged, this, &HunterControlDialog::onRenderModeChanged);
    connect(distanceSpinBox, &QDoubleSpinBox::valueChanged, this, &HunterControlDialog::onDistanceChanged);
    connect(scaleSpinBox, &QDoubleSpinBox::valueChanged, this, &HunterControlDialog::onScaleChanged);
    connect(opacitySpinBox, &QDoubleSpinBox::valueChanged, this, &HunterControlDialog::onOpacityChanged);
    connect(previousButton, &QPushButton::clicked, this, &HunterControlDialog::onPreviousClicked);
    connect(nextButton, &QPushButton::clicked, this, &HunterControlDialog::onNextClicked);
    connect(refreshButton, &QPushButton::clicked, this, &HunterControlDialog::onRefreshClicked);
    connect(panicResetButton, &QPushButton::clicked, this, [this]() {
        sendCommand(RMGXR_HUNTER_COMMAND_PANIC_RESET);
        resetSelectionPreview();
        profileEditor->restoreNormal();
    });
    connect(resetOverrideButton, &QPushButton::clicked, this, &HunterControlDialog::onResetOverrideClicked);
    connect(saveProfileButton, &QPushButton::clicked, this, &HunterControlDialog::onSaveProfileClicked);
    connect(reloadProfileButton, &QPushButton::clicked, this, &HunterControlDialog::onReloadProfileClicked);
    connect(tableWidget, &QTableWidget::itemSelectionChanged, this, &HunterControlDialog::onTableSelectionChanged);

    // Diagnostics must leave time for input and rendering between snapshots.
    refreshTimer.setInterval(750);
    connect(&refreshTimer, &QTimer::timeout, this, &HunterControlDialog::refreshFromPlugin);

    setConnectionStatus(tr("Looking for the loaded GLideN64 Hunter API…"));
}

HunterControlDialog::~HunterControlDialog()
{
    clearApi();
}

void HunterControlDialog::setGameScope(const std::string& romTitle, bool running)
{
    profileEditor->setGameScope(romTitle);
    if (!running) showOfflineProfile();
}

void HunterControlDialog::showOfflineProfile()
{
    // A library edit must never send preview/reset commands to another ROM.
    offlineProfile = true;
    refreshTimer.stop();
    profileEditor->deactivate();
    tabs->setCurrentWidget(profileEditor);
    tabs->setTabEnabled(0, false);
    captureTraceButton->hide();
    panicResetButton->hide();
    setConnectionStatus(tr("Start this game to inspect live draws and preview changes."));
}

bool HunterControlDialog::confirmDiscardEdits()
{
    if(!profileEditor->hasAnyUnsavedEdits())return true;
    if(QMessageBox::question(this,tr("Unsaved profile edits"),tr("Discard unsaved Shader Hunter changes?"),
            QMessageBox::Discard|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Discard)return false;
    profileEditor->discardAllEdits();
    return true;
}

void HunterControlDialog::stopPreview()
{
    resetSelectionPreview();
    if(!resolveApi())return;
    pendingPreview=0;sendCommand(RMGXR_HUNTER_COMMAND_SET_ENABLED,0);
}

void HunterControlDialog::closeEvent(QCloseEvent* event)
{
    if(confirmDiscardEdits()){stopPreview();hide();}
    event->ignore();
}

void HunterControlDialog::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    profileEditor->ensureLoaded();
    refreshFromPlugin();
    if(offlineProfile)return;
    profileEditor->followRunningGame();syncDocumentControls();
    refreshTimer.start();
    sendCommand(RMGXR_HUNTER_COMMAND_FREEZE_LIST,freezeCheckBox->isChecked());
}

void HunterControlDialog::hideEvent(QHideEvent* event)
{
    refreshTimer.stop();
    if(embedded&&!offlineProfile)stopPreview();
    QWidget::hideEvent(event);
}

QString HunterControlDialog::currentPluginDescription() const
{
    return QString::fromStdString(CoreSettingsGetStringValue(SettingsID::Core_GFX_Plugin));
}

bool HunterControlDialog::resolveApi()
{
    if (getStateFn != nullptr && getCandidateFn != nullptr && commandFn != nullptr && previewProfileFn != nullptr) {
#ifdef _WIN32
        HMODULE owner=nullptr;
        if(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(getStateFn),&owner))return true;
        clearApi(); // The ROM may have unloaded its graphics plugin since the last snapshot.
#else
        return true;
#endif
    }

#ifdef _WIN32
    for (const QString& path : candidatePluginFiles()) {
        const QString baseName = QFileInfo(path).fileName();
        HMODULE module = GetModuleHandleW(reinterpret_cast<LPCWSTR>(baseName.utf16()));
        if (module == nullptr)
            continue;

        auto state = reinterpret_cast<RMGXRHunterGetStateFn>(GetProcAddress(module, "RMGXR_Hunter_GetState"));
        auto candidate = reinterpret_cast<RMGXRHunterGetCandidateFn>(GetProcAddress(module, "RMGXR_Hunter_GetCandidate"));
        auto command = reinterpret_cast<RMGXRHunterCommandFn>(GetProcAddress(module, "RMGXR_Hunter_Command"));
        auto preview=reinterpret_cast<RMGXRHunterPreviewProfileFn>(GetProcAddress(module,"RMGXR_Hunter_PreviewProfile"));
        if (state != nullptr && candidate != nullptr && command != nullptr && preview != nullptr) {
            getStateFn = state;
            getCandidateFn = candidate;
            commandFn = command;previewProfileFn=preview;
            return true;
        }
    }
#else
    for (const QString& path : candidatePluginFiles()) {
        auto* library = new QLibrary(path, this);
        if (!library->load()) {
            delete library;
            continue;
        }
        auto state = reinterpret_cast<RMGXRHunterGetStateFn>(library->resolve("RMGXR_Hunter_GetState"));
        auto candidate = reinterpret_cast<RMGXRHunterGetCandidateFn>(library->resolve("RMGXR_Hunter_GetCandidate"));
        auto command = reinterpret_cast<RMGXRHunterCommandFn>(library->resolve("RMGXR_Hunter_Command"));
        auto preview=reinterpret_cast<RMGXRHunterPreviewProfileFn>(library->resolve("RMGXR_Hunter_PreviewProfile"));
        if (state != nullptr && candidate != nullptr && command != nullptr && preview != nullptr) {
            pluginLibrary = library;
            getStateFn = state;
            getCandidateFn = candidate;
            commandFn = command;previewProfileFn=preview;
            return true;
        }
        library->unload();
        delete library;
    }
#endif
    return false;
}

void HunterControlDialog::clearApi()
{
    if(captureTraceButton)captureTraceButton->setEnabled(false);
    getStateFn = nullptr;
    getCandidateFn = nullptr;
    commandFn = nullptr;previewProfileFn=nullptr;
#ifndef _WIN32
    if (pluginLibrary != nullptr) {
        pluginLibrary->unload();
        delete pluginLibrary;
        pluginLibrary = nullptr;
    }
#endif
}

void HunterControlDialog::setConnectionStatus(const QString& text, bool error)
{
    connectionLabel->setText(text);
    connectionLabel->setStyleSheet(error ? QStringLiteral("QLabel { color: #d9534f; }") : QString());
}

bool HunterControlDialog::sendCommand(std::uint32_t command, std::uint64_t value)
{
    return !offlineProfile && resolveApi() && commandFn != nullptr && commandFn(command, value) != 0;
}

bool HunterControlDialog::requestSourceCapture(unsigned frames)
{
    // Resolve the currently loaded plugin rather than retaining a command
    // pointer across a ROM/plugin reload while the Inspector is hidden.
    clearApi();
    const bool accepted = sendCommand(RMGXR_HUNTER_COMMAND_CAPTURE_TRACE, frames);
    captureTraceButton->setEnabled(accepted);
    return accepted;
}

bool HunterControlDialog::sendFloatCommand(std::uint32_t command, float value)
{
    return sendCommand(command, encodeFloat(value));
}

void HunterControlDialog::refreshFromPlugin()
{
    if (!isVisible() || offlineProfile)
        return;
    if (!resolveApi()) {
        if(profileEditor->scoped()){showOfflineProfile();return;}
        setConnectionStatus(tr("Hunter API is unavailable. Loaded video plugin: %1").arg(currentPluginDescription()), true);
        sessionLabel->setText(tr("Start a game to inspect live draws. Saved profiles can be edited in Game profiles."));
        profileEditor->deactivate();profileEditor->selection(0,0,{});profileCheckBox->setEnabled(false);
        tableWidget->setRowCount(0);
        return;
    }

    RMGXRHunterState state{};
    state.structSize = sizeof(state);
    if (getStateFn(&state) == 0 || state.apiVersion != RMGXR_HUNTER_API_VERSION) {
        setConnectionStatus(tr("The loaded GLideN64 Hunter API is incompatible with this panel."), true);
        clearApi();profileEditor->deactivate();
        return;
    }

    if (profileEditor->scoped() &&
        (!state.sessionActive || !profileEditor->acceptsProfile(QString::fromUtf8(state.profilePath)))) {
        showOfflineProfile();
        return;
    }
    if (std::strcmp(lastState.gameName,state.gameName)!=0) {
        resetSelectionPreview();
        pendingPreview=-1;
    }
    if(pendingPreview>=0&&unsigned(pendingPreview)==state.hunterEnabled)pendingPreview=-1;
    const bool previewWanted=pendingPreview>=0?pendingPreview!=0:state.hunterEnabled!=0;
    lastState=state;
    setConnectionStatus(tr("Shader Hunter connected — %1").arg(QString::fromUtf8(state.gameName)));

    updatingUi = true;
    {
        const QSignalBlocker b1(enableCheckBox), b3(isolateCheckBox);
        const QSignalBlocker b4(filterComboBox), b5(scopeComboBox), b6(renderModeComboBox);
        const QSignalBlocker b7(distanceSpinBox), b8(scaleSpinBox), b9(offsetXSpinBox);
        const QSignalBlocker b10(offsetYSpinBox), b11(opacitySpinBox);
        enableCheckBox->setChecked(previewWanted);
        isolateCheckBox->setChecked(state.isolateEnabled != 0);
        const int filterIndex = filterComboBox->findData(state.filter);
        if (filterIndex >= 0) filterComboBox->setCurrentIndex(filterIndex);
        const int scopeIndex = scopeComboBox->findData(state.scope);
        if (scopeIndex >= 0) scopeComboBox->setCurrentIndex(scopeIndex);
        const int modeIndex = renderModeComboBox->findData(state.selectedRenderMode);
        if (modeIndex >= 0) renderModeComboBox->setCurrentIndex(modeIndex);
        {const QSignalBlocker a(depthSlider),b(sizeSlider);depthSlider->setValue(std::lround(state.distance*100));sizeSlider->setValue(std::lround(state.scale*100));}
        distanceSpinBox->setValue(state.distance);
        scaleSpinBox->setValue(state.scale);

        opacitySpinBox->setValue(state.opacity);
    }
    VRNumericControls::SyncReset(sizeSlider);VRNumericControls::SyncReset(depthSlider);
    profileCheckBox->setChecked(state.profileEnabled!=0);
    updatingUi = false;
    profileEditor->session(QString::fromUtf8(state.gameName),QString::fromUtf8(state.profilePath),state.sessionActive!=0,state.profileRevision,state.profileDirty!=0);profileEditor->setPreview(previewWanted);
    if(tabs->currentIndex()==0)profileEditor->followRunningGame();

    const bool active = state.sessionActive != 0;
    profileStatusLabel->setText(tr("Game profile: %1 · %2 rules%3. %4").arg(state.profileEnabled?tr("on"):tr("off")).arg(state.profileRuleCount).arg(state.profileDirty?tr(" · unsaved changes"):QString()).arg(QString::fromUtf8(state.profileMessage)));
    profileCheckBox->setEnabled(active);
    captureTraceButton->setEnabled(active);
    const bool selected = active && state.selectedKey != 0;
    enableCheckBox->setEnabled(active);
    const bool canIdentify = selected && previewWanted;
    selectionPreviewComboBox->setEnabled(canIdentify);
    if (!active || !previewWanted)
        resetSelectionPreview();
    const auto mode = selectionPreviewComboBox->currentData().toUInt();
    chooseSelectionColorButton->setEnabled(canIdentify && mode == RMGXR_HUNTER_PREVIEW_COLOR);
    isolateCheckBox->setEnabled(active && state.hunterEnabled != 0);
    filterComboBox->setEnabled(active);
    scopeComboBox->setEnabled(active);
    previousButton->setEnabled(active && state.hunterEnabled != 0 && state.candidateCount > 0);
    nextButton->setEnabled(active && state.hunterEnabled != 0 && state.candidateCount > 0);
    refreshButton->setEnabled(active);
    tableWidget->setEnabled(active);
    renderModeComboBox->setEnabled(selected && state.hunterEnabled != 0);
    const bool tuning=selected&&state.hunterEnabled&&state.selectedRenderMode>=8&&state.selectedRenderMode<=10;
    distanceSpinBox->setEnabled(tuning);scaleSpinBox->setEnabled(tuning);sizeSlider->setEnabled(tuning);depthSlider->setEnabled(tuning);
    offsetXSpinBox->setEnabled(false);
    offsetYSpinBox->setEnabled(false);
    opacitySpinBox->setEnabled(false);
    resetOverrideButton->setEnabled(selected && state.selectedOverridePresent != 0);
    saveProfileButton->setEnabled(active && state.profileDirty != 0);
    reloadProfileButton->setEnabled(active);

    sessionLabel->setText(active
        ? tr("Frame %1 — %2 active %3 keys in the last 120 frames%4")
              .arg(state.frameIndex).arg(state.candidateCount).arg(scopeName(state.scope))
              .arg(state.profileDirty ? tr(" — profile has unsaved changes") : QString())
        : tr("No active ROM capture session."));

    selectionLabel->setToolTip(idString(state.selectedKey));
    if (selected) {
        selectionLabel->setText(tr("Selected %1 · item %2 of %3%4")
            .arg(scopeName(state.scope)).arg(state.selectedIndex + 1U).arg(state.candidateCount)
            .arg(state.isolateEnabled ? tr(" — ISOLATE ACTIVE") : QString()));
    } else {
        selectionLabel->setText(tr("Select an item from the list."));
    }

    if (state.selectedRenderMode == RMGXR_HUNTER_RENDER_SKIP) {
        routingStatusLabel->setText((state.hunterEnabled||state.profileEnabled) ? tr("Hide is active. Turn off Preview and the game profile to compare normal rendering, or use PANIC RESET.") : tr("Hide rule is stored; both preview and game profile are off."));
        routingStatusLabel->setStyleSheet(QStringLiteral("QLabel { color: #d9534f; font-weight: bold; }"));
    } else if(state.selectedOverridePresent&&state.selectedRenderMode==RMGXR_HUNTER_RENDER_DEFAULT_WORLD){
        routingStatusLabel->setText(tr("Normal rendering for this group; this rule can override a broader Hide rule. Remove the rule to inherit other matching rules."));routingStatusLabel->setStyleSheet(QString());
    } else if(state.selectedRenderMode>=8&&state.selectedRenderMode<=10){
        routingStatusLabel->setText(tr("Manual class rule enabled. Size/depth affect VR only; automatic source targets remain protected."));
    } else if (state.selectedOverridePresent != 0) {
        routingStatusLabel->setText(tr("%1 is a stored/staged diagnostic setting. It does not reroute native XR draws.")
                                        .arg(renderModeName(state.selectedRenderMode)));
        routingStatusLabel->setStyleSheet(QStringLiteral("QLabel { color: #b9770e; }"));
    } else {
        routingStatusLabel->setText(tr("Normal rendering. %1 saved rules; profile %2. %3").arg(state.profileRuleCount).arg(state.profileEnabled?tr("on"):tr("off")).arg(QString::fromUtf8(state.profileMessage)));
        routingStatusLabel->setStyleSheet(QString());
    }

    rebuildTable(state);
}

void HunterControlDialog::rebuildTable(const RMGXRHunterState& state)
{
    const bool firstRows = tableWidget->rowCount() == 0;
    const int previousScroll = tableWidget->verticalScrollBar()->value();
    const bool selectionChanged = lastSelectedKey != state.selectedKey;

    updatingUi = true;
    tableWidget->setUpdatesEnabled(false);
    tableWidget->setRowCount(static_cast<int>(state.candidateCount));

    int selectedRow = -1;
    for (std::uint32_t index = 0; index < state.candidateCount; ++index) {
        RMGXRHunterCandidate candidate{};
        candidate.structSize = sizeof(candidate);
        if (getCandidateFn(index, &candidate) == 0) {
            tableWidget->setRowCount(static_cast<int>(index));
            break;
        }

        const QString status = candidate.overridePresent == 0 ? tr("Default")
            : (candidate.modeIsLive ? tr("LIVE") : tr("Staged"));
        const QStringList values{
            QString::number(candidate.index + 1U), idString(candidate.key), scopeName(candidate.scope),
            profileEditor->ruleLabel(candidate.scope,candidate.key).isEmpty()?QString::fromLatin1(candidate.className):profileEditor->ruleLabel(candidate.scope,candidate.key), QString::fromLatin1(candidate.primitiveName),
            renderModeName(candidate.renderMode), status, QString::fromLatin1(candidate.targetName),
            positionString(candidate.centreX, candidate.centreY), QString::number(candidate.averageArea, 'f', 4),
            QString::number(candidate.framesSeen), QString::number(candidate.ageFrames)
        };

        for (int column = 0; column < values.size(); ++column) {
            auto* item = tableWidget->item(static_cast<int>(index), column);
            if (item == nullptr) {
                item = new QTableWidgetItem;
                if (column == 0 || column >= 5)
                    item->setTextAlignment(Qt::AlignCenter);
                tableWidget->setItem(static_cast<int>(index), column, item);
            }
            // Preserve cells, selection and layout when only counters change.
            if (item->text() != values[column])
                item->setText(values[column]);
            if (item->data(Qt::UserRole).toUInt() != candidate.index ||
                !item->data(Qt::UserRole).isValid())
                item->setData(Qt::UserRole, candidate.index);
            item->setData(Qt::UserRole+1,QVariant::fromValue(qulonglong(candidate.key)));
        }
        if (candidate.key == state.selectedKey)
            selectedRow = static_cast<int>(index);
    }

    if (firstRows){tableWidget->resizeColumnsToContents();tableWidget->setColumnWidth(0,52);}
    if (selectedRow >= 0) {
        tableWidget->selectRow(selectedRow);
        if (selectionChanged)
            tableWidget->scrollToItem(tableWidget->item(selectedRow, 0), QAbstractItemView::PositionAtCenter);
        else
            tableWidget->verticalScrollBar()->setValue(previousScroll);
    }

    tableWidget->setUpdatesEnabled(true);
    updatingUi = false;
    lastSelectedKey = state.selectedKey;
    const QString label=selectedRow>=0?tableWidget->item(selectedRow,3)->text()+tr(" group"):tr("Draw group");
    profileEditor->selection(state.scope,state.sessionActive?state.selectedKey:0,label);
    filterTable();syncDocumentControls();
}

void HunterControlDialog::syncDocumentControls(){
    if(!profileEditor||!renderModeComboBox||!sizeSlider)return;
    rmgxr::hunter_profile::Rule r;const bool same=profileEditor->editingActiveGame();const bool selected=lastState.sessionActive&&lastState.selectedKey&&same;
    const bool wasUpdating=updatingUi;updatingUi=true;
    if(profileEditor->currentRule(r)){
        const QSignalBlocker a(renderModeComboBox),b(sizeSlider),c(depthSlider),d(scaleSpinBox),e(distanceSpinBox),f(profileCheckBox);
        const int mode=renderModeComboBox->findData(r.mode);if(mode>=0)renderModeComboBox->setCurrentIndex(mode);
        sizeSlider->setValue(std::lround(r.scale*100));depthSlider->setValue(std::lround(r.distance*100));scaleSpinBox->setValue(r.scale);distanceSpinBox->setValue(r.distance);profileCheckBox->setChecked(profileEditor->automaticEnabled());
        offsetXSlider->setValue(std::lround(r.offsetX*100));
        offsetYSlider->setValue(std::lround(r.offsetY*100));
        profileStatusLabel->setText(tr("Automatic: %1  -  %2").arg(profileEditor->automaticEnabled()?tr("ON"):tr("OFF")).arg(profileEditor->hasUnsavedEdits()?tr("Unsaved changes"):tr("Saved")));
        if(r.enabled)routingStatusLabel->setText(r.mode==6?tr("Hide / Skip: enabled when Preview or the game profile is on."):r.mode>=8&&r.mode<=10?tr("Manual class: %1. Placement changes preview on the next game frame. Broad Shader group rules can include background artwork.").arg(renderModeName(r.mode)):tr("Normal automatic rendering for this group."));
        if(!r.enabled)routingStatusLabel->setText(tr("This saved rule is disabled. Enable its On checkbox in Game profiles before applying it."));
    }
    if(!same)profileStatusLabel->setText(tr("Switch to Find & adjust to follow the running game automatically. Other unsaved drafts are kept until saved or discarded."));
    const bool tune=selected&&r.enabled&&r.mode>=8&&r.mode<=10&&(enableCheckBox->isChecked()||profileEditor->automaticEnabled());
    sizeSlider->setEnabled(tune);depthSlider->setEnabled(tune);scaleSpinBox->setEnabled(tune);distanceSpinBox->setEnabled(tune);
    offsetXSlider->setEnabled(tune);offsetYSlider->setEnabled(tune);
    offsetXSpinBox->setEnabled(tune);offsetYSpinBox->setEnabled(tune);
    VRNumericControls::SyncReset(offsetXSlider);VRNumericControls::SyncReset(offsetYSlider);
    renderModeComboBox->setEnabled(selected);profileCheckBox->setEnabled(lastState.sessionActive&&same);saveProfileButton->setEnabled(same&&profileEditor->hasUnsavedEdits());resetOverrideButton->setEnabled(selected&&profileEditor->hasCurrentOverride());reloadProfileButton->setEnabled(same);
    VRNumericControls::SyncReset(sizeSlider);VRNumericControls::SyncReset(depthSlider);updatingUi=wasUpdating;
}

void HunterControlDialog::filterTable()
{
    const QSignalBlocker blocker(tableWidget);const QString query=searchEdit->text().trimmed();int visible=0;
    for(int row=0;row<tableWidget->rowCount();++row){bool match=query.isEmpty();for(int col=0;col<tableWidget->columnCount()&&!match;++col)if(const auto*item=tableWidget->item(row,col))match=item->text().contains(query,Qt::CaseInsensitive);tableWidget->setRowHidden(row,!match);visible+=match;}
    searchStatus->setText(tr("%1 / %2").arg(visible).arg(tableWidget->rowCount()));
}

void HunterControlDialog::onEnableChanged(bool checked)
{
    if (!updatingUi && !checked)
        resetSelectionPreview();
    if(!updatingUi){pendingPreview=checked?1:0;const QSignalBlocker blocked(enableCheckBox);enableCheckBox->setChecked(checked);profileEditor->setPreview(checked);sendCommand(RMGXR_HUNTER_COMMAND_SET_ENABLED,checked?1:0);syncDocumentControls();}
}

void HunterControlDialog::setSelectionPreview(unsigned mode)
{
    const auto value = (std::uint64_t(mode) << 24) | selectionColor;
    if (!sendCommand(RMGXR_HUNTER_COMMAND_SET_PREVIEW_EFFECT, value)) {
        resetSelectionPreview();
        return;
    }
    chooseSelectionColorButton->setEnabled(mode == RMGXR_HUNTER_PREVIEW_COLOR);
}

void HunterControlDialog::resetSelectionPreview()
{
    const QSignalBlocker blocker(selectionPreviewComboBox);
    selectionPreviewComboBox->setCurrentIndex(selectionPreviewComboBox->findData(RMGXR_HUNTER_PREVIEW_OFF));
    chooseSelectionColorButton->setEnabled(false);
}

void HunterControlDialog::onIsolateChanged(bool checked)
{
    if (!updatingUi) sendCommand(RMGXR_HUNTER_COMMAND_SET_ISOLATE, checked ? 1U : 0U);
}

void HunterControlDialog::onFilterChanged(int index)
{
    if(!updatingUi&&index>=0){sendCommand(RMGXR_HUNTER_COMMAND_SET_FILTER,filterComboBox->itemData(index).toUInt());lastState.selectedKey=0;profileEditor->selection(scopeComboBox->currentData().toUInt(),0,{});syncDocumentControls();}
}

void HunterControlDialog::onScopeChanged(int index)
{
    if(!updatingUi&&index>=0){const auto scope=scopeComboBox->itemData(index).toUInt();sendCommand(RMGXR_HUNTER_COMMAND_SET_SCOPE,scope);lastState.selectedKey=0;profileEditor->selection(scope,0,{});syncDocumentControls();}
}

void HunterControlDialog::onRenderModeChanged(int index)
{
    if(!updatingUi&&index>=0){rmgxr::hunter_profile::Rule r;if(profileEditor->currentRule(r)){r.mode=renderModeComboBox->itemData(index).toUInt();profileEditor->editCurrent(r);}}
}

void HunterControlDialog::onDistanceChanged(double value)
{
    if(!updatingUi){rmgxr::hunter_profile::Rule r;if(profileEditor->currentRule(r)){r.distance=float(value);profileEditor->editCurrent(r);}}
}

void HunterControlDialog::onScaleChanged(double value)
{
    if(!updatingUi){rmgxr::hunter_profile::Rule r;if(profileEditor->currentRule(r)){r.scale=float(value);profileEditor->editCurrent(r);}}
}

void HunterControlDialog::onOffsetXChanged(double value)
{
    rmgxr::hunter_profile::Rule rule;
    if(!updatingUi&&profileEditor->currentRule(rule)){rule.offsetX=float(value);profileEditor->editCurrent(rule);}
}

void HunterControlDialog::onOffsetYChanged(double value)
{
    rmgxr::hunter_profile::Rule rule;
    if(!updatingUi&&profileEditor->currentRule(rule)){rule.offsetY=float(value);profileEditor->editCurrent(rule);}
}

void HunterControlDialog::onOpacityChanged(double value)
{
    if (!updatingUi) sendFloatCommand(RMGXR_HUNTER_COMMAND_SET_OPACITY, static_cast<float>(value));
}

void HunterControlDialog::onPreviousClicked() { sendCommand(RMGXR_HUNTER_COMMAND_PREVIOUS); }
void HunterControlDialog::onNextClicked() { sendCommand(RMGXR_HUNTER_COMMAND_NEXT); }
void HunterControlDialog::onRefreshClicked() { sendCommand(RMGXR_HUNTER_COMMAND_REFRESH); }
void HunterControlDialog::onResetOverrideClicked() { profileEditor->removeCurrent(); }
void HunterControlDialog::onSaveProfileClicked() { profileEditor->saveEditor(); }
void HunterControlDialog::onReloadProfileClicked() { profileEditor->discardEdits(); }

void HunterControlDialog::onTableSelectionChanged()
{
    if (updatingUi)
        return;
    const QList<QTableWidgetItem*> selected = tableWidget->selectedItems();
    if (!selected.isEmpty()){
        const auto key=selected.first()->data(Qt::UserRole+1).toULongLong();sendCommand(RMGXR_HUNTER_COMMAND_SELECT_KEY,key);
        profileEditor->selection(scopeComboBox->currentData().toUInt(),key,tr("Draw group"));lastState.selectedKey=key;syncDocumentControls();
    }
}
}

#endif // RMG_XR
