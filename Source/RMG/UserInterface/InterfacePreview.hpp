#pragma once
#include <QCoreApplication>
#include <QFileInfo>
#include <QtGlobal>
namespace InterfacePreview {
inline bool Enabled()
{
    static const bool enabled = [] {
        bool explicitOverride = false;
        const int mode = qEnvironmentVariableIntValue("XRM64_UI_PREVIEW", &explicitOverride);
        if (explicitOverride) return mode == 1;

        // The portable preview opts in alongside its executable, including when opened from Explorer.
        return QCoreApplication::instance() &&
               QFileInfo(QCoreApplication::applicationDirPath() + "/interface-preview.txt").isFile();
    }();
    return enabled;
}
inline constexpr auto Style = R"(
QWidget#previewLibrary,QWidget#vrTab {background:#101820;color:#eef6f9;}
QWidget#previewLibrary QLabel,QWidget#vrTab QLabel,QWidget#vrTab QCheckBox {color:#edf6f8;}
QLabel#previewHeading {font-size:25px;font-weight:700;}
QWidget#previewLibrary QLabel#previewNote {color:#a3b6c4;}
QFrame#previewDetail,QWidget#vrTab QGroupBox {background:#172530;border:1px solid #304451;border-radius:10px;}
QWidget#vrTab QGroupBox {margin-top:13px;padding:10px;color:#e5f3f6;}
QWidget#vrTab QGroupBox::title {subcontrol-origin:margin;left:10px;padding:0 4px;}
QWidget#previewLibrary QPushButton,QWidget#vrTab QPushButton,QWidget#previewLibrary QLineEdit,QWidget#vrTab QComboBox,QWidget#vrTab QDoubleSpinBox,QWidget#vrTab QSpinBox {
 background:#1c2c38;color:#eef6f9;border:1px solid #324853;border-radius:7px;padding:6px 9px;}
QWidget#previewLibrary QPushButton:hover,QWidget#vrTab QPushButton:hover {border-color:#81efe0;}
QWidget#previewLibrary QPushButton:checked,QWidget#vrTab QPushButton:checked {background:#214447;color:#9fffee;}
QWidget#previewLibrary QPushButton:disabled,QWidget#vrTab QPushButton:disabled {color:#819099;}
QPushButton#previewPrimary,QPushButton#xrSaveToGame:enabled {background:#81efe0;color:#122f32;font-weight:700;}
QWidget#previewLibrary QListView,QWidget#previewLibrary QTableView,QWidget#previewLibrary QHeaderView::section {background:#15222d;color:#eef6f9;border:0;selection-background-color:#234a4d;selection-color:#eaffff;}
QWidget#previewLibrary QHeaderView::section {padding:6px 8px;background:#1c2c38;border-bottom:1px solid #304451;}
QWidget#previewLibrary QTableView::item {padding:4px 6px;}
QWidget#previewLibrary QListView::item {padding:4px;border-radius:6px;}
QWidget#previewLibrary QListView::item:hover {background:#1c2c38;}
QWidget#previewLibrary QListView::item:selected {background:#285357;}
QWidget#vrTab QScrollArea,QWidget#vrScrollContents {background:#101820;border:none;}
)";
}
