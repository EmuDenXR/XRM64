/*
 * Rosalie's Mupen GUI - https://github.com/Rosalie241/RMG
 *  Copyright (C) 2020-2026 Rosalie Wanders <rosalie@mailbox.org>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License version 3.
 *  You should have received a copy of the GNU General Public License
 *  along with this program. If not, see <https://www.gnu.org/licenses/>.
 */
#include "RomBrowserWidget.hpp"
#include "CoverCatalog.hpp"

#include <QBuffer>
#include <QImageReader>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QSaveFile>
#include <QToolButton>
#include "UserInterface/InterfacePreview.hpp"
#include <QPushButton>
#include <QSettings>
#include <QSlider>
#include <memory>
#include <utility>
#include <QSet>
#include <QSignalBlocker>

#include <QDesktopServices>
#include <QFileDialog>
#include <QGridLayout>
#include <QBoxLayout>
#include <QScrollBar>
#include <QPixmap>
#include <QLabel>
#include <vector>
#include <QList>
#include <QDir>

#include <RMG-Core/Directories.hpp>
#include <RMG-Core/SaveState.hpp>
#include <RMG-Core/Settings.hpp>
#include <RMG-Core/Plugins.hpp>

using namespace UserInterface::Widget;

//
// Internal Struct
//

struct RomBrowserModelData
{
    QString         file;
    CoreRomType     type;
    CoreRomHeader   header;
    CoreRomSettings settings;
    QString         coverFile;

    RomBrowserModelData() {}

    RomBrowserModelData(QString file, CoreRomType type, CoreRomHeader header, CoreRomSettings settings)
    {
        this->file     = file;
        this->type     = type;
        this->header   = header;
        this->settings = settings;
    }
};

Q_DECLARE_METATYPE(RomBrowserModelData);

namespace {
class LibraryFilter : public QSortFilterProxyModel {
public:
    using QSortFilterProxyModel::QSortFilterProxyModel;
    void SetFavorites(const QStringList& keys, bool only) {
        beginFilterChange();
        favorites = keys;
        favoritesOnly = only;
        endFilterChange(Direction::Rows);
    }
    void SetCoverVisibility(bool visible) {
        if (coversVisible == visible) return;
        coversVisible = visible;
        if (rowCount() != 0)
            emit dataChanged(index(0, 0), index(rowCount() - 1, 0), {Qt::DecorationRole});
    }

    QVariant data(const QModelIndex& index, int role) const override {
        if (!coversVisible && role == Qt::DecorationRole) return {};
        return QSortFilterProxyModel::data(index, role);
    }
protected:
    bool filterAcceptsRow(int row, const QModelIndex& parent) const override {
        if (!QSortFilterProxyModel::filterAcceptsRow(row, parent)) return false;
        if (!favoritesOnly) return true;
        const auto index = sourceModel()->index(row, 0, parent);
        const auto item = index.data(Qt::UserRole + 1).value<RomBrowserModelData>();
        return favorites.contains(QString::fromStdString(item.settings.MD5));
    }
private:
    QStringList favorites;
    bool favoritesOnly = false;
    bool coversVisible = true;
};
}

void RomBrowserWidget::SetupLibraryPreview(QVBoxLayout* layout)
{
    setObjectName("previewLibrary");
    setAttribute(Qt::WA_StyledBackground);
    setStyleSheet(InterfacePreview::Style);
    layout->removeWidget(stackedWidget);
    layout->removeWidget(searchWidget);
    layout->setContentsMargins(23, 18, 23, 18);
    layout->setSpacing(12);

    auto* heading = new QHBoxLayout;
    auto* title = new QLabel(tr("Game library"), this);
    title->setObjectName("previewHeading");
    auto* add = new QPushButton(tr("Add game folder"), this);
    add->setObjectName("previewPrimary");
    connect(add, &QPushButton::clicked, this, &RomBrowserWidget::on_Action_ChangeRomDirectory);
    heading->addWidget(title, 1);
    SetupCoverDownloads(heading);
    heading->addWidget(add);
    layout->addLayout(heading);

    auto* tools = new QHBoxLayout;
    auto* search = new QLineEdit(this);
    search->setObjectName("previewSearch");
    search->setPlaceholderText(tr("Search games…"));
    search->setClearButtonEnabled(true);
    connect(search, &QLineEdit::textChanged, this, &RomBrowserWidget::on_searchWidget_SearchTextChanged);
    auto* filter = new QPushButton(tr("Favorites"), this);
    filter->setCheckable(true);
    auto* count = new QLabel(this);
    count->setObjectName("previewNote");
    auto* grid = new QPushButton(tr("Grid"), this);
    auto* list = new QPushButton(tr("List"), this);
    for (auto* button : {grid, list}) button->setCheckable(true);
    connect(grid, &QPushButton::clicked, this, [this] {
        CoreSettingsSetValue(SettingsID::RomBrowser_ViewMode, 1);
        ShowGrid();
    });
    connect(list, &QPushButton::clicked, this, [this] {
        CoreSettingsSetValue(SettingsID::RomBrowser_ViewMode, 0);
        ShowList();
    });
    tools->addWidget(search, 2);
    tools->addWidget(filter);
    tools->addWidget(count, 1);
    tools->addWidget(grid);
    tools->addWidget(list);

    auto* sizeLabel = new QLabel(tr("Grid size"), this);
    auto* size = new QSlider(Qt::Horizontal, this);
    sizeLabel->setBuddy(size);
    size->setAccessibleName(sizeLabel->text());
    size->setRange(100, 320);
    size->setSingleStep(10);
    size->setPageStep(30);
    size->setFixedWidth(106);
    auto* listCovers = new QPushButton(tr("Show covers"), this);
    listCovers->setCheckable(true);
    tools->addWidget(sizeLabel);
    tools->addWidget(size);
    tools->addWidget(listCovers);
    layout->addLayout(tools);

    auto* content = new QHBoxLayout;
    auto* detail = new QFrame(this);
    detail->setObjectName("previewDetail");
    detail->setMaximumWidth(245);
    auto* details = new QVBoxLayout(detail);
    details->setContentsMargins(14, 14, 14, 14);
    auto* cover = new QLabel(detail);
    cover->setAlignment(Qt::AlignCenter);
    cover->setMinimumHeight(126);
    auto* name = new QLabel(detail);
    name->setTextFormat(Qt::PlainText);
    name->setWordWrap(true);
    auto bold = name->font();
    bold.setBold(true);
    bold.setPointSize(13);
    name->setFont(bold);
    auto* play = new QPushButton(tr("Play"), detail);
    play->setObjectName("previewPrimary");
    auto* profile = new QPushButton(tr("Edit game VR profile"), detail);
    auto* star = new QPushButton(detail);
    for (auto* widget : QList<QWidget*>{cover, name, play, profile, star}) details->addWidget(widget);
    details->addStretch(1);
    content->addWidget(stackedWidget, 1);
    content->addWidget(detail);
    layout->addLayout(content, 1);

    const auto settingsFile = QString::fromStdWString(
        (CoreGetUserConfigDirectory() / "library-preview.ini").wstring());
    libraryPreferences = new QSettings(settingsFile, QSettings::IniFormat, this);
    auto* preferences = libraryPreferences;
    automaticCovers->setChecked(preferences->value("downloadCoversAutomatically", false).toBool());
    const auto resizeGrid = [this](int width) {
        const QSize iconSize(width, qRound(width * 0.7));
        gridViewWidget->setIconSize(iconSize);
        gridViewWidget->setGridSize(iconSize + QSize(12, 32));
    };
    gridViewWidget->setWordWrap(false);
    gridViewWidget->setTextElideMode(Qt::ElideRight);
    size->setValue(gridViewWidget->iconSize().width());
    resizeGrid(size->value());
    connect(size, &QSlider::valueChanged, this, resizeGrid);
    // Keep the grid shortcut and slider on the same size scale.
    disconnect(gridViewWidget, &Widget::RomBrowserGridViewWidget::ZoomIn, this, &RomBrowserWidget::on_ZoomIn);
    disconnect(gridViewWidget, &Widget::RomBrowserGridViewWidget::ZoomOut, this, &RomBrowserWidget::on_ZoomOut);
    connect(gridViewWidget, &Widget::RomBrowserGridViewWidget::ZoomIn, size, [size] {
        size->triggerAction(QAbstractSlider::SliderSingleStepAdd);
    });
    connect(gridViewWidget, &Widget::RomBrowserGridViewWidget::ZoomOut, size, [size] {
        size->triggerAction(QAbstractSlider::SliderSingleStepSub);
    });

    listViewWidget->setIconSize(QSize(58, 40));
    const auto setListCovers = [this](bool visible) {
        static_cast<LibraryFilter*>(listViewProxyModel)->SetCoverVisibility(visible);
        listViewWidget->resizeRowsToContents();
    };
    listCovers->setChecked(preferences->value("listCovers", true).toBool());
    setListCovers(listCovers->isChecked());
    connect(listCovers, &QPushButton::toggled, this, [=](bool enabled) {
        setListCovers(enabled);
        preferences->setValue("listCovers", enabled);
    });
    auto favorites = std::make_shared<QStringList>(preferences->value("favorites").toStringList());
    auto update = [=, this] {
        grid->setChecked(currentViewWidget == gridViewWidget);
        list->setChecked(currentViewWidget == listViewWidget);
        sizeLabel->setVisible(grid->isChecked());
        size->setVisible(grid->isChecked());
        listCovers->setVisible(list->isChecked());
        const auto model = getCurrentModel();
        auto* visibleView = getCurrentModelView();
        const bool loaded = visibleView && visibleView == stackedWidget->currentWidget();
        count->setText(loaded ? tr("%n game(s)", nullptr, model.second->rowCount()) : QString());
        RomBrowserModelData selected;
        const bool hasGame = loaded && getCurrentData(selected);
        detail->setVisible(hasGame);
        if (!hasGame) return;
        name->setText(QString::fromStdString(selected.settings.GoodName));
        const auto sourceIndex = model.second->mapToSource(visibleView->currentIndex());
        const auto* coverItem = gridViewModel->item(sourceIndex.row(), 0);
        cover->setPixmap(coverItem ? coverItem->icon().pixmap(QSize(186, 126), cover->devicePixelRatioF())
                                   : QPixmap());
        const auto key = QString::fromStdString(selected.settings.MD5);
        star->setText(favorites->contains(key) ? tr("Remove from favorites") : tr("Add to favorites"));
    };
    auto applyFilter = [=, this] {
        for (auto* proxy : {gridViewProxyModel, listViewProxyModel})
            static_cast<LibraryFilter*>(proxy)->SetFavorites(*favorites, filter->isChecked());
        update();
    };
    connect(filter, &QPushButton::toggled, this, applyFilter);
    connect(play, &QPushButton::clicked, this, &RomBrowserWidget::on_Action_PlayGame);
    connect(profile, &QPushButton::clicked, this, [this] {
        const auto file = getCurrentRom();
        if (!file.isEmpty()) emit EditGameVRSettings(file);
    });
    connect(star, &QPushButton::clicked, this, [=, this] {
        RomBrowserModelData selected;
        if (!getCurrentData(selected)) return;
        const auto key = QString::fromStdString(selected.settings.MD5);
        if (!favorites->removeAll(key)) favorites->append(key);
        preferences->setValue("favorites", *favorites);
        applyFilter();
    });
    for (auto* view : QList<QAbstractItemView*>{gridViewWidget, listViewWidget}) {
        connect(view->selectionModel(), &QItemSelectionModel::currentChanged, this, update);
        connect(view->model(), &QAbstractItemModel::rowsInserted, this, update);
        connect(view->model(), &QAbstractItemModel::rowsRemoved, this, update);
        connect(view->model(), &QAbstractItemModel::modelReset, this, update);
        connect(view->model(), &QAbstractItemModel::dataChanged, this,
                [view, update](const QModelIndex& first, const QModelIndex& last, const QList<int>& roles) {
            const int row = view->currentIndex().row();
            if (row >= first.row() && row <= last.row() && roles.contains(Qt::UserRole + 1))
                update();
        });
    }
    connect(stackedWidget, &QStackedWidget::currentChanged, this, [=, this] {
        auto* view = getCurrentModelView();
        if (view && view->model()->rowCount() && !view->currentIndex().isValid())
            view->setCurrentIndex(view->model()->index(0, 0));
        update();
    });
    connect(grid, &QPushButton::clicked, this, update);
    connect(list, &QPushButton::clicked, this, update);
    applyFilter();
}

void RomBrowserWidget::SetupCoverDownloads(QHBoxLayout* heading)
{
    coverStatus = new QLabel(this);
    coverStatus->setObjectName("previewNote");
    heading->addWidget(coverStatus);

    downloadCovers = new QToolButton(this);
    downloadCovers->setText(tr("Download covers"));
    downloadCovers->setPopupMode(QToolButton::MenuButtonPopup);
    auto* menu = new QMenu(downloadCovers);
    automaticCovers = menu->addAction(tr("Download missing covers automatically"));
    automaticCovers->setCheckable(true);
    downloadCovers->setMenu(menu);
    downloadCovers->setEnabled(false);
    heading->addWidget(downloadCovers);
    connect(downloadCovers, &QToolButton::clicked, this, &RomBrowserWidget::DownloadMissingCovers);
    connect(automaticCovers, &QAction::toggled, this, [this](bool enabled) {
        if (!libraryPreferences) return;
        libraryPreferences->setValue("downloadCoversAutomatically", enabled);
        if (enabled && downloadCovers->isEnabled())
            DownloadMissingCovers();
    });
}

void RomBrowserWidget::OfferCoverDownloads()
{
    if (!libraryPreferences || libraryPreferences->contains("downloadCoversAutomatically")) return;
    const auto answer = QMessageBox::question(
        this, tr("Game covers"),
        tr("Download missing covers automatically when you add games? "
           "XRM64 fetches matching images from Libretro or TheGamesDB and saves them for offline use."),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    const bool enabled = answer == QMessageBox::Yes;
    libraryPreferences->setValue("downloadCoversAutomatically", enabled);
    const QSignalBlocker blocker(automaticCovers);
    automaticCovers->setChecked(enabled);
}

void RomBrowserWidget::DownloadMissingCovers()
{
    if (!downloadCovers || !downloadCovers->isEnabled() || coverReply) return;

    coverQueue.clear();
    coversAdded = coversMissing = coversFailed = 0;
    static const QRegularExpression md5Pattern("^[a-fA-F0-9]{32}$");
    for (int row = 0; row < listViewModel->rowCount(); ++row)
    {
        const auto index = listViewModel->index(row, 0);
        const auto data = index.data(Qt::UserRole + 1).value<RomBrowserModelData>();
        if (!data.coverFile.isEmpty() && QFile::exists(data.coverFile)) continue;

        const auto md5 = QString::fromStdString(data.settings.MD5);
        QUrl url;
        if (md5Pattern.match(md5).hasMatch())
        {
            const auto country = static_cast<char>(data.header.CountryCode);
            url = CoverCatalog::Find(QString::fromStdString(data.settings.GoodName), country);
            if (url.isEmpty()) url = CoverCatalog::Find(QFileInfo(data.file).completeBaseName(), country);
        }
        if (url.isEmpty()) ++coversMissing;
        else coverQueue[url.toString()].append(index);
    }
    DownloadNextCover();
}

void RomBrowserWidget::DownloadNextCover()
{
    if (coverQueue.isEmpty())
    {
        QStringList result;
        if (coversAdded) result << tr("%n cover(s) added", nullptr, coversAdded);
        if (coversMissing) result << tr("%n without a match", nullptr, coversMissing);
        if (coversFailed) result << tr("%n download(s) failed", nullptr, coversFailed);
        coverStatus->setText(result.isEmpty() ? tr("Covers are up to date") : result.join(QStringLiteral(" · ")));
        downloadCovers->setEnabled(listViewModel->rowCount() != 0);
        return;
    }

    const auto next = coverQueue.cbegin();
    QNetworkRequest request{QUrl(next.key())};
    const auto games = next.value();
    coverQueue.erase(next);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setMaximumRedirectsAllowed(3);
    request.setTransferTimeout(10000);
    request.setRawHeader("User-Agent", "XRM64 cover downloader");

    if (!coverNetwork) coverNetwork = new QNetworkAccessManager(this);
    downloadCovers->setEnabled(false);
    coverStatus->setText(tr("Downloading covers… %1 added").arg(coversAdded));
    auto* reply = coverNetwork->get(request);
    coverReply = reply;
    constexpr qsizetype maxBytes = 8 * 1024 * 1024;
    reply->setReadBufferSize(maxBytes + 1);
    connect(reply, &QIODevice::readyRead, this, [reply] {
        if (reply->bytesAvailable() > maxBytes)
            reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, games] {
        reply->deleteLater();
        if (coverReply != reply) return;
        coverReply = nullptr;

        const auto error = reply->error();
        if (error == QNetworkReply::NoError && reply->bytesAvailable() <= maxBytes)
        {
            ApplyDownloadedCover(reply->readAll(), games);
        }
        else
        {
            coversFailed += games.size();
            // Avoid timing out serially on every image when no connection is available.
            if (error == QNetworkReply::HostNotFoundError || error == QNetworkReply::TimeoutError ||
                error == QNetworkReply::ConnectionRefusedError || error == QNetworkReply::SslHandshakeFailedError ||
                error == QNetworkReply::TemporaryNetworkFailureError || error == QNetworkReply::NetworkSessionFailedError)
            {
                for (const auto& queuedGames : std::as_const(coverQueue))
                    coversFailed += queuedGames.size();
                coverQueue.clear();
            }
        }
        DownloadNextCover();
    });
}

void RomBrowserWidget::ApplyDownloadedCover(const QByteArray& bytes, const QList<QPersistentModelIndex>& games)
{
    QBuffer buffer;
    buffer.setData(bytes);
    buffer.open(QIODevice::ReadOnly);
    QImageReader reader(&buffer);
    const auto format = reader.format();
    const auto size = reader.size();
    if ((format != "png" && format != "jpeg") || !size.isValid() ||
        size.width() > 4096 || size.height() > 4096)
    {
        coversFailed += games.size();
        return;
    }
    if (size.width() > 768 || size.height() > 768)
        reader.setScaledSize(size.scaled(768, 768, Qt::KeepAspectRatio));
    const QImage image = reader.read();
    const QDir dir(coversDirectory);
    if (image.isNull() || !QDir().mkpath(dir.path()))
    {
        coversFailed += games.size();
        return;
    }

    QSet<QString> savedThisRequest;
    for (const auto& index : games)
    {
        if (!index.isValid()) continue;
        const auto data = index.data(Qt::UserRole + 1).value<RomBrowserModelData>();
        if (!data.coverFile.isEmpty() && QFile::exists(data.coverFile)) continue;
        const auto file = dir.filePath("auto-" + QString::fromStdString(data.settings.MD5) + ".png");
        if (!savedThisRequest.contains(file))
        {
            QSaveFile output(file);
            if (!output.open(QIODevice::WriteOnly) || !image.save(&output, "PNG") || !output.commit())
            {
                ++coversFailed;
                continue;
            }
            savedThisRequest.insert(file);
        }
        updateCoverItems(index.row(), data);
        ++coversAdded;
    }
}

void RomBrowserWidget::CancelCoverDownloads()
{
    coverQueue.clear();
    if (auto* reply = std::exchange(coverReply, nullptr))
        reply->abort();
    if (downloadCovers)
    {
        downloadCovers->setEnabled(false);
        coverStatus->clear();
    }
}


//
// Exported Functions
// 

RomBrowserWidget::RomBrowserWidget(QWidget *parent) : QWidget(parent)
{
    // configure signal types
    qRegisterMetaType<CoreRomType>("CoreRomType");

    // configure stacked widget
    this->stackedWidget = new QStackedWidget(this);

    // configure search widget
    this->searchWidget = new Widget::RomBrowserSearchWidget(this);
    this->searchWidget->setVisible(false);
    connect(this->searchWidget, &RomBrowserSearchWidget::SearchTextChanged, this, &RomBrowserWidget::on_searchWidget_SearchTextChanged);

    // configure layout
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addWidget(this->stackedWidget);
    layout->addWidget(this->searchWidget);
    layout->setContentsMargins(0, 0, 0, 0);
    this->setLayout(layout);

    // configure rom searcher thread
    this->romSearcherThread = new Thread::RomSearcherThread(this);
    connect(this->romSearcherThread, &Thread::RomSearcherThread::RomsFound, this, &RomBrowserWidget::on_RomBrowserThread_RomsFound);
    connect(this->romSearcherThread, &Thread::RomSearcherThread::Finished, this, &RomBrowserWidget::on_RomBrowserThread_Finished);

    // configure empty widget
    this->emptyWidget = new Widget::RomBrowserEmptyWidget(this);
    this->stackedWidget->addWidget(this->emptyWidget);
    connect(this->emptyWidget, &RomBrowserEmptyWidget::SelectRomDirectory, this, &RomBrowserWidget::on_Action_ChangeRomDirectory);
    connect(this->emptyWidget, &RomBrowserEmptyWidget::Refresh, this, &RomBrowserWidget::on_Action_RefreshRomList);
    connect(this->emptyWidget, &RomBrowserEmptyWidget::FileDropped, this, &RomBrowserWidget::FileDropped);

    // configure loading widget
    this->loadingWidget = new Widget::RomBrowserLoadingWidget(this);
    connect(this->stackedWidget, &QStackedWidget::currentChanged, this->loadingWidget, &RomBrowserLoadingWidget::on_RomBrowserWidget_currentChanged);
    connect(this->loadingWidget, &RomBrowserLoadingWidget::FileDropped, this, &RomBrowserWidget::FileDropped);
    this->loadingWidget->SetWidgetIndex(this->stackedWidget->addWidget(this->loadingWidget));

    // configure list view widget
    this->listViewWidget = new Widget::RomBrowserListViewWidget(this);
    this->listViewModel  = new QStandardItemModel(this);
    this->listViewProxyModel = new LibraryFilter(this);
    this->listViewProxyModel->setSourceModel(this->listViewModel);
    this->listViewWidget->setModel(this->listViewProxyModel);
    this->listViewWidget->setFrameStyle(QFrame::NoFrame);
    this->listViewWidget->setItemDelegate(new NoFocusDelegate(this));
    this->listViewWidget->setWordWrap(false);
    this->listViewWidget->setShowGrid(false);
    this->listViewWidget->setSortingEnabled(true);
    this->listViewWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
    this->listViewWidget->setSelectionBehavior(QTableView::SelectRows);
    this->listViewWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    this->listViewWidget->setVerticalScrollMode(QAbstractItemView::ScrollMode::ScrollPerPixel);
    this->listViewWidget->verticalHeader()->hide();
    this->listViewWidget->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    this->listViewWidget->horizontalHeader()->setSectionsMovable(true);
    this->listViewWidget->horizontalHeader()->setFirstSectionMovable(true);
    this->listViewWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    this->listViewWidget->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft);
    this->listViewWidget->horizontalHeader()->setSortIndicatorShown(false);
    this->listViewWidget->horizontalHeader()->setHighlightSections(false);
    this->listViewWidget->horizontalHeader()->setContextMenuPolicy(Qt::ContextMenuPolicy::CustomContextMenu);
    this->stackedWidget->addWidget(this->listViewWidget);
    connect(this->listViewWidget, &QTableView::doubleClicked, this, &RomBrowserWidget::on_DoubleClicked);
    connect(this->listViewWidget->horizontalHeader(), &QHeaderView::sortIndicatorChanged, this, &RomBrowserWidget::on_listViewWidget_sortIndicatorChanged);
    connect(this->listViewWidget->horizontalHeader(), &QHeaderView::sectionResized, this, &RomBrowserWidget::on_listViewWidget_sectionResized);
    connect(this->listViewWidget->horizontalHeader(), &QHeaderView::sectionMoved, this, &RomBrowserWidget::on_listViewWidget_sectionMoved);
    connect(this->listViewWidget->horizontalHeader(), &QHeaderView::customContextMenuRequested, this, &RomBrowserWidget::on_listViewWidget_headerContextMenuRequested);
    connect(this->listViewWidget, &Widget::RomBrowserListViewWidget::ZoomIn, this, &RomBrowserWidget::on_ZoomIn);
    connect(this->listViewWidget, &Widget::RomBrowserListViewWidget::ZoomOut, this, &RomBrowserWidget::on_ZoomOut);
    connect(this->listViewWidget, &Widget::RomBrowserListViewWidget::FileDropped, this, &RomBrowserWidget::FileDropped);

    // set up list view's columns
    QStringList labels;
    labels << "Name";
    labels << "Internal Name";
    labels << "MD5";
    labels << "Format";
    labels << "File Name";
    labels << "File Ext.";
    labels << "File Size";
    labels << "I.D.";
    labels << "Region";
    this->listViewModel->setColumnCount(labels.size());
    this->listViewModel->setHorizontalHeaderLabels(labels);

    // set full names of list view's columns
    this->columnNames << labels.at(0);
    this->columnNames << labels.at(1);
    this->columnNames << labels.at(2);
    this->columnNames << "Game Format";
    this->columnNames << labels.at(4);
    this->columnNames << "File Extension";
    this->columnNames << labels.at(6);
    this->columnNames << "Game I.D.";
    this->columnNames << "Game Region";

    // configure grid view widget
    this->gridViewWidget = new Widget::RomBrowserGridViewWidget(this);
    this->gridViewModel  = new QStandardItemModel(this);
    this->gridViewProxyModel = new LibraryFilter(this);
    this->gridViewProxyModel->setSourceModel(this->gridViewModel);
    this->gridViewWidget->setModel(this->gridViewProxyModel);
    this->gridViewWidget->setFlow(QListView::Flow::LeftToRight);
    this->gridViewWidget->setResizeMode(QListView::Adjust);
    this->gridViewWidget->setUniformItemSizes(CoreSettingsGetBoolValue(SettingsID::RomBrowser_GridViewUniformItemSizes));
    this->gridViewWidget->setSelectionMode(QAbstractItemView::ExtendedSelection);
    this->gridViewWidget->setViewMode(QListView::ViewMode::IconMode);
    this->gridViewWidget->setTextElideMode(Qt::TextElideMode::ElideNone);
    this->gridViewWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
    this->gridViewWidget->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    this->gridViewWidget->verticalScrollBar()->setSingleStep(15);
    this->gridViewWidget->setWordWrap(true);
    this->gridViewWidget->setFrameStyle(QFrame::NoFrame);
    int iconWidth = CoreSettingsGetIntValue(SettingsID::RomBrowser_GridViewIconWidth);
    int iconHeight = CoreSettingsGetIntValue(SettingsID::RomBrowser_GridViewIconHeight);
    this->gridViewWidget->setIconSize(QSize(iconWidth, iconHeight));
    this->stackedWidget->addWidget(this->gridViewWidget);
    connect(this->gridViewWidget, &QListView::doubleClicked, this, &RomBrowserWidget::on_DoubleClicked);
    connect(this->gridViewWidget, &QListView::iconSizeChanged, this, &RomBrowserWidget::on_gridViewWidget_iconSizeChanged);
    connect(this->gridViewWidget, &Widget::RomBrowserGridViewWidget::ZoomIn, this, &RomBrowserWidget::on_ZoomIn);
    connect(this->gridViewWidget, &Widget::RomBrowserGridViewWidget::ZoomOut, this, &RomBrowserWidget::on_ZoomOut);
    connect(this->gridViewWidget, &Widget::RomBrowserGridViewWidget::FileDropped, this, &RomBrowserWidget::FileDropped);

    // configure drag & drop
    this->setAcceptDrops(true);

    // configure context menu policy
    this->setContextMenuPolicy(Qt::ContextMenuPolicy::CustomContextMenu);
    connect(this, &QStackedWidget::customContextMenuRequested, this, &RomBrowserWidget::customContextMenuRequested);

    // define context menu and its contents
    this->contextMenu = new QMenu(this);
    this->action_PlayGame = new QAction(this);
    this->action_PlayGameWith = new QAction(this);
    this->menu_PlayGameWithDisk = new QMenu(this->contextMenu);
    this->menu_PlayGameWithSlot = new QMenu(this->contextMenu);
    this->action_RefreshRomList = new QAction(this);
    this->action_OpenRomDirectory = new QAction(this);
    this->action_ChangeRomDirectory = new QAction(this);
    this->action_RomInformation = new QAction(this);
    this->action_EditGameSettings = new QAction(this);
    this->action_VRSettings = new QAction(tr("VR Settings"),this);
    this->action_VRSettings->setIcon(QIcon::fromTheme("vr-headset-line"));
    connect(this->action_VRSettings,&QAction::triggered,this,[this]{emit EditGameVRSettings(getCurrentRom());});
    this->action_EditGameInputSettings = new QAction(this);
    this->action_EditCheats = new QAction(this);
    this->action_ResetColumnSizes = new QAction(this);
    this->action_SetCoverImage = new QAction(this);
    this->action_RemoveCoverImage = new QAction(this);

    // define columns menu and its contents
    this->menu_Columns = new QMenu(this->contextMenu);
    this->action_ColumnsMenuEntry = new QAction(this);

    // configure context menu contents
    this->action_PlayGame->setText("Play Game");
    this->action_PlayGame->setIcon(QIcon::fromTheme("gamepad-line"));
    this->action_PlayGameWith->setText("Play Game with Disk");
    this->action_PlayGameWith->setIcon(QIcon::fromTheme("hard-drive-line"));
    this->menu_PlayGameWithDisk->menuAction()->setText("Play Game with Disk");
    this->menu_PlayGameWithDisk->menuAction()->setIcon(QIcon::fromTheme("hard-drive-line"));
    this->menu_PlayGameWithSlot->menuAction()->setText("Play Game with State");
    this->menu_PlayGameWithSlot->menuAction()->setIcon(QIcon::fromTheme("save-3-line"));
    this->action_RefreshRomList->setText("Refresh ROM List");
    this->action_RefreshRomList->setIcon(QIcon::fromTheme("refresh-line"));
    this->action_OpenRomDirectory->setText("Open ROM Directory");
    this->action_OpenRomDirectory->setIcon(QIcon::fromTheme("folder-open-line"));
    this->action_ChangeRomDirectory->setText("Change ROM Directory...");
    this->action_ChangeRomDirectory->setIcon(QIcon::fromTheme("pencil-line"));
    this->action_RomInformation->setText("ROM Information");
    this->action_RomInformation->setIcon(QIcon::fromTheme("information-line"));
    this->action_EditGameSettings->setText("Edit Game Settings");
    this->action_EditGameSettings->setIcon(QIcon::fromTheme("settings-3-line"));
    this->action_EditGameInputSettings->setText("Edit Game Input Settings");
    this->action_EditGameInputSettings->setIcon(QIcon::fromTheme("gamepad-line"));
    this->action_EditCheats->setText("Edit Cheats");
    this->action_EditCheats->setIcon(QIcon::fromTheme("code-box-line"));
    this->action_ResetColumnSizes->setText("Reset Column Sizes");
    this->action_ResetColumnSizes->setIcon(QIcon::fromTheme("restart-line"));
    this->menu_Columns->menuAction()->setText("Show/Hide Columns");
    this->menu_Columns->menuAction()->setIcon(QIcon::fromTheme("eye-line"));
    this->action_SetCoverImage->setText("Set Cover Image...");
    this->action_SetCoverImage->setIcon(QIcon::fromTheme("file-line"));
    this->action_RemoveCoverImage->setText("Remove Cover Image");
    this->action_RemoveCoverImage->setIcon(QIcon::fromTheme("delete-bin-line"));
    connect(this->action_PlayGame, &QAction::triggered, this, &RomBrowserWidget::on_Action_PlayGame);
    connect(this->action_PlayGameWith, &QAction::triggered, this, &RomBrowserWidget::on_Action_PlayGameWith);
    connect(this->menu_PlayGameWithDisk, &QMenu::triggered, this, &RomBrowserWidget::on_Menu_PlayGameWithDisk);
    connect(this->action_RefreshRomList, &QAction::triggered, this, &RomBrowserWidget::on_Action_RefreshRomList);
    connect(this->action_OpenRomDirectory, &QAction::triggered, this, &RomBrowserWidget::on_Action_OpenRomDirectory);
    connect(this->action_ChangeRomDirectory, &QAction::triggered, this, &RomBrowserWidget::on_Action_ChangeRomDirectory);
    connect(this->action_RomInformation, &QAction::triggered, this, &RomBrowserWidget::on_Action_RomInformation);
    connect(this->action_EditGameSettings, &QAction::triggered, this, &RomBrowserWidget::on_Action_EditGameSettings);
    connect(this->action_EditGameInputSettings, &QAction::triggered, this, &RomBrowserWidget::on_Action_EditGameInputSettings);
    connect(this->action_EditCheats, &QAction::triggered, this, &RomBrowserWidget::on_Action_EditCheats);
    connect(this->action_ResetColumnSizes, &QAction::triggered, this, &RomBrowserWidget::on_Action_ResetColumnSizes);
    connect(this->action_SetCoverImage, &QAction::triggered, this, &RomBrowserWidget::on_Action_SetCoverImage);
    connect(this->action_RemoveCoverImage, &QAction::triggered, this, &RomBrowserWidget::on_Action_RemoveCoverImage);

    // configure context menu
    this->contextMenu->addAction(this->action_PlayGame);
    this->contextMenu->addAction(this->action_PlayGameWith);
    this->contextMenu->addMenu(this->menu_PlayGameWithDisk);
    this->contextMenu->addMenu(this->menu_PlayGameWithSlot);
    this->contextMenu->addSeparator();
    this->contextMenu->addAction(this->action_RefreshRomList);
    this->contextMenu->addSeparator();
    this->contextMenu->addAction(this->action_OpenRomDirectory);
    this->contextMenu->addAction(this->action_ChangeRomDirectory);
    this->contextMenu->addSeparator();
    this->contextMenu->addAction(this->action_RomInformation);
    this->contextMenu->addSeparator();
    this->contextMenu->addAction(this->action_EditGameSettings);
    this->contextMenu->addAction(this->action_VRSettings);
    this->contextMenu->addAction(this->action_EditGameInputSettings);
    this->contextMenu->addAction(this->action_EditCheats);
    this->contextMenu->addSeparator();
    this->contextMenu->addAction(this->action_ResetColumnSizes);
    this->contextMenu->addMenu(this->menu_Columns);
    this->contextMenu->addAction(this->action_SetCoverImage);
    this->contextMenu->addAction(this->action_RemoveCoverImage);

    // configure current view widget
    int currentView = CoreSettingsGetIntValue(SettingsID::RomBrowser_ViewMode);
    if (currentView == 0)
    {
        this->currentViewWidget = this->listViewWidget;
    }
    else
    {
        this->currentViewWidget = this->gridViewWidget;
    }

    if (InterfacePreview::Enabled()) SetupLibraryPreview(layout);
}

RomBrowserWidget::~RomBrowserWidget()
{
}

void RomBrowserWidget::RefreshRomList(void)
{
    CancelCoverDownloads();
    this->listViewModel->removeRows(0, this->listViewModel->rowCount());
    this->gridViewModel->removeRows(0, this->gridViewModel->rowCount());

    this->menu_PlayGameWithDisk->clear();

    this->coversDirectory = QString::fromStdString(CoreGetUserDataDirectory().string());
    this->coversDirectory += CORE_DIR_SEPERATOR_STR;
    this->coversDirectory += "Covers";

    this->listViewSortSection = CoreSettingsGetIntValue(SettingsID::RomBrowser_ListViewSortSection);
    this->listViewSortOrder   = CoreSettingsGetIntValue(SettingsID::RomBrowser_ListViewSortOrder);

    QString directory = QString::fromStdString(CoreSettingsGetStringValue(SettingsID::RomBrowser_Directory));
    if (directory.isEmpty())
    {
        this->stackedWidget->setCurrentWidget(this->emptyWidget);
        return;
    }

    this->stackedWidget->setCurrentWidget(this->loadingWidget);

    this->showSearchWidget = this->searchWidget->isVisible();
    this->searchWidget->hide();

    this->romSearcherTimer.start();

    this->romSearcherThread->SetMaximumFiles(CoreSettingsGetIntValue(SettingsID::RomBrowser_MaxItems));
    this->romSearcherThread->SetRecursive(CoreSettingsGetBoolValue(SettingsID::RomBrowser_Recursive));
    this->romSearcherThread->SetDirectory(directory);
    this->romSearcherThread->start();
}

bool RomBrowserWidget::IsRefreshingRomList(void)
{
    return this->romSearcherThread->isRunning();
}

void RomBrowserWidget::StopRefreshRomList(void)
{
    return this->romSearcherThread->Stop();
}

void RomBrowserWidget::ShowList(void)
{
    this->currentViewWidget = this->listViewWidget;

    // only change widget now when we're not refreshing
    if (!this->IsRefreshingRomList() &&
        this->stackedWidget->currentWidget() != this->emptyWidget)
    {
        this->stackedWidget->setCurrentWidget(this->listViewWidget);
    }
}

void RomBrowserWidget::ShowGrid(void)
{
    this->currentViewWidget = this->gridViewWidget;

    // only change widget now when we're not refreshing
    if (!this->IsRefreshingRomList() &&
        this->stackedWidget->currentWidget() != this->emptyWidget)
    {
        this->stackedWidget->setCurrentWidget(this->gridViewWidget);
    }
}

void RomBrowserWidget::SetGridViewUniformSizes(bool value)
{
    // refresh ROM list when we're currently in the grid view
    // and we're not refreshing already
    if (this->stackedWidget->currentWidget() == this->gridViewWidget &&
        !this->IsRefreshingRomList())
    {
        if (this->gridViewWidget->uniformItemSizes() != value)
        {
            this->gridViewWidget->setUniformItemSizes(value);
            this->RefreshRomList();
            return;
        }
    }

    this->gridViewWidget->setUniformItemSizes(value);
}

void RomBrowserWidget::SetToggleSearch(void)
{
    if (auto* search = findChild<QLineEdit*>("previewSearch")) {
        search->setFocus();
        search->selectAll();
        return;
    }
    const bool show = !this->searchWidget->isVisible();

    // do nothing when not in a valid view
    QWidget* currentWidget = this->stackedWidget->currentWidget();
    if (currentWidget == this->loadingWidget ||
        currentWidget == this->emptyWidget)
    {
        return;
    }

    this->searchWidget->setVisible(show);

    if (show)
    {
        // set focus when it's being shown
        this->searchWidget->FocusSearchText();
    }
    else
    {
        // reset search when hidden
        this->searchWidget->ClearSearchTerm();
    }
}

QMap<QString, CoreRomSettings> RomBrowserWidget::GetModelData(void)
{
    QMap<QString, CoreRomSettings> data;
    QPair<QStandardItemModel*, QSortFilterProxyModel*> model = this->getCurrentModel();
    RomBrowserModelData modelData;

    if (model.first == nullptr)
    {
        return data;
    }

    for (int i = 0; i < model.first->rowCount(); i++)
    {
        modelData = model.first->item(i)->data().value<RomBrowserModelData>();
        // only add cartridges, 64dd disks aren't supported
        if (modelData.type == CoreRomType::Cartridge)
        {
            data.insert(modelData.file, modelData.settings);
        }
    }

    return data;
}

QPair<QStandardItemModel*, QSortFilterProxyModel*> RomBrowserWidget::getCurrentModel(void)
{
    QWidget* currentWidget = this->stackedWidget->currentWidget();
    if (currentWidget == this->loadingWidget)
    {
        currentWidget = this->currentViewWidget;
    }

    if (currentWidget == this->listViewWidget)
    {
        return qMakePair(this->listViewModel, this->listViewProxyModel);
    }
    else if (currentWidget == this->gridViewWidget)
    {
        return qMakePair(this->gridViewModel, this->gridViewProxyModel);
    }

    return qMakePair(nullptr, nullptr);
}

QAbstractItemView* RomBrowserWidget::getCurrentModelView(void)
{
    QWidget* currentWidget = this->stackedWidget->currentWidget();
    if (currentWidget == this->loadingWidget)
    {
        currentWidget = this->currentViewWidget;
    }

    if (currentWidget == this->listViewWidget)
    {
        return this->listViewWidget;
    }
    else if (currentWidget == this->gridViewWidget)
    {
        return this->gridViewWidget;
    }

    return nullptr;
}

bool RomBrowserWidget::getCurrentData(RomBrowserModelData& data)
{
    QPair<QStandardItemModel*, QSortFilterProxyModel*> model = this->getCurrentModel();
    QAbstractItemView* view = this->getCurrentModelView();

    if (model.first == nullptr || model.second == nullptr || view == nullptr)
    {
        return false;
    }

    QModelIndex    index = model.second->mapToSource(view->currentIndex());
    QStandardItem* item  = model.first->item(index.row(), 0);

    if (item == nullptr)
    {
        return false;
    }

    data = item->data().value<RomBrowserModelData>();
    return true;
}


QString RomBrowserWidget::getCurrentRom(void)
{
    RomBrowserModelData data;

    if (!this->getCurrentData(data))
    {
        return "";
    }

    return data.file;
}

void RomBrowserWidget::addRomData(QString file, CoreRomType type, CoreRomHeader header, CoreRomSettings settings)
{
    QString name;
    QString gameFormat;
    float fileSize;
    QString fileSizeString;
    QString coverFile;
    QIcon   coverIcon;
    QVariant itemData;
    RomBrowserModelData modelData;

    // create item data
    modelData = RomBrowserModelData(file, type, header, settings);

    // generate name to use in UI
    name = QString::fromStdString(settings.GoodName);
    if (name.endsWith("(unknown rom)") ||
        name.endsWith("(unknown disk)"))
    {
        name = QFileInfo(file).fileName();
    }

    // generate game format to use in UI
    if (type == CoreRomType::Disk)
    {
        gameFormat = "Disk";
    }
    else
    {
        gameFormat = "Cartridge";
    }

    // generate file size to use in UI
    fileSize = QFileInfo(file).size()/1048576.0;
    fileSizeString = (QString::number(fileSize, 'f', 2)).append(" MB");
    if (fileSizeString.size() == 7)
    {
        fileSizeString = fileSizeString.prepend("  ");
    }

    // retrieve cover image
    coverIcon = this->getCurrentCover(file, header, settings, coverFile);
    modelData.coverFile = coverFile;

    // create item data
    itemData = QVariant::fromValue<RomBrowserModelData>(modelData);

    QList<QStandardItem*> listViewRow;
    // goodname
    QStandardItem* listViewItem1 = new QStandardItem();
    listViewItem1->setText(name);
    if (InterfacePreview::Enabled()) listViewItem1->setIcon(coverIcon);
    listViewItem1->setData(itemData);
    listViewRow.append(listViewItem1);
    // internal name
    QStandardItem* listViewItem2 = new QStandardItem();
    listViewItem2->setText(QString::fromStdString(header.Name));
    listViewRow.append(listViewItem2);
    // MD5
    QStandardItem* listViewItem3 = new QStandardItem();
    listViewItem3->setText(QString::fromStdString(settings.MD5));
    listViewRow.append(listViewItem3);
    // game format
    QStandardItem* listViewItem4 = new QStandardItem();
    listViewItem4->setText(gameFormat);
    listViewRow.append(listViewItem4);
    // file name
    QStandardItem* listViewItem5 = new QStandardItem();
    listViewItem5->setText(QFileInfo(file).completeBaseName());
    listViewRow.append(listViewItem5);
    // file extension
    QStandardItem* listViewItem6 = new QStandardItem();
    listViewItem6->setText(((QFileInfo(file).suffix()).prepend(".")).toUpper());
    listViewRow.append(listViewItem6);
    // file size
    QStandardItem* listViewItem7 = new QStandardItem();
    listViewItem7->setText(fileSizeString);
    listViewRow.append(listViewItem7);
    // game i.d.
    QStandardItem* listViewItem8 = new QStandardItem();
    listViewItem8->setText(QString::fromStdString(header.GameID));
    listViewRow.append(listViewItem8);
    // region
    QStandardItem* listViewItem9 = new QStandardItem();
    listViewItem9->setText(QString::fromStdString(header.Region));
    listViewRow.append(listViewItem9);
    this->listViewModel->appendRow(listViewRow);

    QStandardItem* gridViewItem = new QStandardItem();
    gridViewItem->setIcon(coverIcon);
    gridViewItem->setText(name);
    gridViewItem->setData(itemData);
    this->gridViewModel->appendRow(gridViewItem);
}

QIcon RomBrowserWidget::getCurrentCover(QString file, CoreRomHeader header, CoreRomSettings settings, QString& coverFileName)
{
    QPixmap pixmap;

    // construct basename of file,
    // by retrieving the last index of '.'
    // and removing all characters from that index
    // until the end of the string
    QString baseName         = QFileInfo(file).fileName();
    qsizetype lastIndexOfDot = baseName.lastIndexOf(".");
    if (lastIndexOfDot != -1)
    { // only remove when index was found
        baseName.remove(lastIndexOfDot, baseName.size() - lastIndexOfDot);
    }

    // try to load cover using
    // 1) basename of file
    // 2) MD5
    // 3) good name
    // 4) internal name
    bool foundCover = false;
    for (QString name : { 
        baseName,
        QString::fromStdString(settings.MD5), 
        QString::fromStdString(settings.GoodName), 
        QString::fromStdString(header.Name),
        "auto-" + QString::fromStdString(settings.MD5) })
    {
        // fixup file name
        QString fixedName = name;
        for (const QChar c : QString(":<>\"/\\|?*"))
        {
            fixedName.replace(c, "_");
        }

        // skip empty names,
        // this can i.e happen
        // when ROMs don't have 
        // an internal ROM name
        if (fixedName.isEmpty())
        {
            continue;
        }

        // we support jpg & png as file extensions
        for (QString ext : { ".png", ".jpg", ".jpeg" })
        {
            QString coverPath = this->coversDirectory;
            coverPath += CORE_DIR_SEPERATOR_STR;
            coverPath += fixedName;
            coverPath += ext;

            if (!QFile::exists(coverPath)) continue;
            QImageReader reader(coverPath);
            const QSize original = reader.size();
            constexpr int thumbnailLimit = 1024;
            if (original.width() > thumbnailLimit || original.height() > thumbnailLimit)
                reader.setScaledSize(original.scaled(thumbnailLimit, thumbnailLimit, Qt::KeepAspectRatio));
            const QImage image = reader.read();
            if (!image.isNull())
            {
                coverFileName = coverPath;
                pixmap = QPixmap::fromImage(image);
                foundCover = true;
                break;
            }
        }

        if (foundCover)
        {
            break;
        }
    }
    // fallback
    if (!foundCover)
    {
        static const QIcon fallback(QPixmap(
            InterfacePreview::Enabled() ? ":Resource/XRM64.png" : ":Resource/CoverFallback.png"));
        return fallback;
    }

    return QIcon(pixmap);
}

void RomBrowserWidget::timerEvent(QTimerEvent* event)
{
    this->killTimer(event->timerId());
    this->stackedWidget->setCurrentWidget(this->currentViewWidget);
    this->searchWidget->setVisible(this->showSearchWidget);
}

void RomBrowserWidget::on_DoubleClicked(const QModelIndex& index)
{
    emit this->PlayGame(this->getCurrentRom());
}

void RomBrowserWidget::customContextMenuRequested(QPoint position)
{
    QAbstractItemView* view = this->getCurrentModelView();
    if (view == nullptr)
    {
        return;
    }

    RomBrowserModelData data;
    bool hasSelection = view->selectionModel()->hasSelection();
    bool showPlayWithDiskMenu;

    if (!this->getCurrentData(data))
    {
        return;
    }

    showPlayWithDiskMenu = data.type == CoreRomType::Cartridge && !this->menu_PlayGameWithDisk->isEmpty();

    this->action_PlayGame->setEnabled(hasSelection);
    this->action_PlayGameWith->setEnabled(hasSelection);
    this->action_PlayGameWith->setVisible(!showPlayWithDiskMenu);
    this->menu_PlayGameWithDisk->menuAction()->setVisible(showPlayWithDiskMenu);
    this->menu_PlayGameWithSlot->menuAction()->setEnabled(hasSelection);
    this->action_RomInformation->setEnabled(hasSelection);
    this->action_EditGameSettings->setEnabled(hasSelection);
    this->action_VRSettings->setEnabled(hasSelection);
    this->action_EditGameInputSettings->setEnabled(hasSelection && CorePluginsHasROMConfig(CorePluginType::Input));
    this->action_EditCheats->setEnabled(hasSelection);
    this->action_ResetColumnSizes->setVisible(view == this->listViewWidget);
    this->menu_Columns->menuAction()->setVisible(view == this->listViewWidget);
    this->action_SetCoverImage->setEnabled(hasSelection);
    this->action_SetCoverImage->setVisible(view == this->gridViewWidget);
    this->action_RemoveCoverImage->setEnabled(hasSelection && !data.coverFile.isEmpty());
    this->action_RemoveCoverImage->setVisible(view == this->gridViewWidget);

    if (hasSelection)
    {
        this->generateStateMenu();
    }

    if (hasSelection && data.type == CoreRomType::Disk)
    { // disk selected
        this->action_PlayGameWith->setText("Play Game with Cartridge...");
    }
    else
    { // cartridge selected
        this->action_PlayGameWith->setText("Play Game with Disk...");
    }

    if (view == this->listViewWidget)
    { // list view
        this->generateColumnsMenu();
    }

    if (view == this->gridViewWidget)
    { // grid view
        if (data.coverFile.isEmpty())
        {
            this->action_SetCoverImage->setText("Set Cover Image...");
        }
        else
        {
            this->action_SetCoverImage->setText("Change Cover Image...");
        }
    }

    this->contextMenu->popup(this->mapToGlobal(position));
}

void RomBrowserWidget::generateColumnsMenu(void)
{
    this->menu_Columns->clear();

    for (int i = 0; i < this->listViewModel->columnCount(); i++)
    {
        int column = this->listViewWidget->horizontalHeader()->logicalIndex(i);

        this->action_ColumnsMenuEntry = menu_Columns->addAction(this->columnNames.at(column));
        this->action_ColumnsMenuEntry->setCheckable(true);
        this->action_ColumnsMenuEntry->setChecked(!this->listViewWidget->horizontalHeader()->isSectionHidden(column));
        connect(this->action_ColumnsMenuEntry, &QAction::toggled, [this, column](bool checked)
        {
            this->listViewWidget->horizontalHeader()->setSectionHidden(column, !checked);
        });
    }
}

void RomBrowserWidget::generatePlayWithDiskMenu(void)
{
    QAction* playGameWithAction;
    QPair<QStandardItemModel*, QSortFilterProxyModel*> model = this->getCurrentModel();
    RomBrowserModelData modelData;
    int count = 0;

    this->menu_PlayGameWithDisk->clear();

    if (model.first == nullptr)
    {
        return;
    }

    for (int i = 0; i < model.first->rowCount(); i++)
    {
        modelData = model.first->item(i)->data().value<RomBrowserModelData>();
        if (modelData.type == CoreRomType::Disk)
        {
            if (count == 0)
            { // only add 'Browse...' action when there are disks
                this->menu_PlayGameWithDisk->addAction("Browse...");
                this->menu_PlayGameWithDisk->addSeparator();
            }

            playGameWithAction = new QAction(this);
            playGameWithAction->setText(model.first->item(i)->text());
            playGameWithAction->setData(model.first->item(i)->data());
            this->menu_PlayGameWithDisk->addAction(playGameWithAction);

            // only add 10 disks to menu,
            // to prevent an overwhelming amount
            // of menu items
            if (count++ >= 10)
            {
                return;
            }
        }
    }
}

void RomBrowserWidget::generateStateMenu(void)
{
    this->menu_PlayGameWithSlot->clear();

    RomBrowserModelData data;

    if (!this->getCurrentData(data))
    {
        return;
    }

    std::filesystem::path saveStatePath;
    QString saveStateSlotText;

    for (int i = 0; i < 10; i++)
    {
        if (!CoreGetSaveStatePath(data.header, data.settings, i, saveStatePath))
        {
            continue;
        }

        QFileInfo saveStateFileInfo(QString::fromStdWString(saveStatePath.wstring()));
        if (!saveStatePath.empty() && saveStateFileInfo.exists())
        {
            saveStateSlotText = "Slot " + QString::number(i) + " - ";
            saveStateSlotText += saveStateFileInfo.lastModified().toString("dd/MM/yyyy hh:mm");

            QAction* slotAction = this->menu_PlayGameWithSlot->addAction(saveStateSlotText);
            connect(slotAction, &QAction::triggered, [this, i]()
            {
                this->on_Action_PlayGameWithSlot(i);
            });
        }
    }

    this->menu_PlayGameWithSlot->setDisabled(this->menu_PlayGameWithSlot->isEmpty());
}

void RomBrowserWidget::on_searchWidget_SearchTextChanged(const QString& text)
{
    // TODO: I should really make a custom data
    // model at this point to save memory & CPU cycles...
    this->listViewProxyModel->setFilterCaseSensitivity(Qt::CaseInsensitive);
    this->listViewProxyModel->setFilterWildcard(text);
    this->listViewProxyModel->setFilterKeyColumn(0);

    this->gridViewProxyModel->setFilterCaseSensitivity(Qt::CaseInsensitive);
    this->gridViewProxyModel->setFilterWildcard(text);
    this->gridViewProxyModel->setFilterKeyColumn(0);
}

void RomBrowserWidget::on_listViewWidget_sortIndicatorChanged(int logicalIndex, Qt::SortOrder sortOrder)
{
    CoreSettingsSetValue(SettingsID::RomBrowser_ListViewSortSection, logicalIndex);
    CoreSettingsSetValue(SettingsID::RomBrowser_ListViewSortOrder, static_cast<int>(sortOrder));
}

void RomBrowserWidget::on_listViewWidget_sectionResized(int logicalIndex, int oldWidth, int newWidth)
{
    std::vector<int> columnSizes = CoreSettingsGetIntListValue(SettingsID::RomBrowser_ColumnSizes);

    // this only happens when the ROM browser is
    // refreshing and the user exits
    if (columnSizes.empty())
    {
        return;
    }

    if (!this->listViewWidget->horizontalHeader()->stretchLastSection())
    {
        columnSizes.at(logicalIndex) = newWidth;
        CoreSettingsSetValue(SettingsID::RomBrowser_ColumnSizes, columnSizes);
    }
    else
    {
        std::vector<int> columnVisibility = CoreSettingsGetIntListValue(SettingsID::RomBrowser_ColumnVisibility);

        if (newWidth == 0)
        {
            columnVisibility.at(logicalIndex) = 0;
            CoreSettingsSetValue(SettingsID::RomBrowser_ColumnVisibility, columnVisibility);
        }
        else
        {
            columnVisibility.at(logicalIndex) = 1;
            CoreSettingsSetValue(SettingsID::RomBrowser_ColumnVisibility, columnVisibility);

            int lastVisibleColumn = -1;
            for (int i = 0; i < this->listViewModel->columnCount(); i++)
            {
                int column = this->listViewWidget->horizontalHeader()->logicalIndex(i);
                if (!this->listViewWidget->horizontalHeader()->isSectionHidden(column))
                {
                    lastVisibleColumn = column;
                }
            }

            if (logicalIndex != lastVisibleColumn)
            {
                columnSizes.at(logicalIndex) = newWidth;
                CoreSettingsSetValue(SettingsID::RomBrowser_ColumnSizes, columnSizes);
            }
        }
    }
}

void RomBrowserWidget::on_listViewWidget_sectionMoved(int logicalIndex, int oldVisualIndex, int newVisualIndex)
{
    std::vector<int> columnOrder = CoreSettingsGetIntListValue(SettingsID::RomBrowser_ColumnOrder);

    for (size_t i = 0; i < columnOrder.size(); i++)
    {
        columnOrder.at(i) = this->listViewWidget->horizontalHeader()->visualIndex(i);
    }

    CoreSettingsSetValue(SettingsID::RomBrowser_ColumnOrder, columnOrder);
}

void RomBrowserWidget::on_listViewWidget_headerContextMenuRequested(QPoint position)
{
    this->generateColumnsMenu();
    this->menu_Columns->popup(this->mapToGlobal(position));
}

void RomBrowserWidget::on_gridViewWidget_iconSizeChanged(const QSize& size)
{
    CoreSettingsSetValue(SettingsID::RomBrowser_GridViewIconWidth, size.width());
    CoreSettingsSetValue(SettingsID::RomBrowser_GridViewIconHeight, size.height());
}

void RomBrowserWidget::on_ZoomIn(void)
{
    QAbstractItemView* view = this->getCurrentModelView();
    if (view == nullptr)
    {
        return;
    }

    view->setIconSize(view->iconSize() + QSize(10, 10));
}

void RomBrowserWidget::on_ZoomOut(void)
{
    QAbstractItemView* view = this->getCurrentModelView();
    if (view == nullptr)
    {
        return;
    }

    view->setIconSize(view->iconSize() - QSize(10, 10));
}

void RomBrowserWidget::on_RomBrowserThread_RomsFound(QList<RomSearcherThreadData> data, int index, int count)
{
    // add every item to our dataset
    for (qsizetype i = 0; i < data.size(); i++)
    {
        this->addRomData(data[i].File, data[i].Type, data[i].Header, data[i].Settings);
    }

    // update loading widget
    this->loadingWidget->SetCurrentRomIndex(index, count);
}

void RomBrowserWidget::on_RomBrowserThread_Finished(bool canceled)
{
    // sort data
    this->listViewProxyModel->sort(this->listViewSortSection, static_cast<Qt::SortOrder>(this->listViewSortOrder));
    this->gridViewProxyModel->sort(0, Qt::SortOrder::AscendingOrder);

    // retrieve column settings
    std::vector<int> columnSizes = CoreSettingsGetIntListValue(SettingsID::RomBrowser_ColumnSizes);
    std::vector<int> columnOrder = CoreSettingsGetIntListValue(SettingsID::RomBrowser_ColumnOrder);
    std::vector<int> columnVisibility = CoreSettingsGetIntListValue(SettingsID::RomBrowser_ColumnVisibility);

    // temporarily disable stretching last column in list view
    this->listViewWidget->horizontalHeader()->setStretchLastSection(false);

    // reset column sizes setting in config file if number of values is incorrect
    if (!columnSizes.empty() && 
        columnSizes.size() != this->listViewModel->columnCount())
    {
        columnSizes.clear();
        columnSizes.resize(this->listViewModel->columnCount(), -1);
        CoreSettingsSetValue(SettingsID::RomBrowser_ColumnSizes, columnSizes);
    }

    // update list view's column sizes when
    // we have any rows in our list view
    if (this->listViewModel->rowCount() != 0)
    {
        for (size_t i = 0; i < columnSizes.size(); i++)
        {
            // set column widths to values specified in config file (or resize to content if not already specified)
            if (columnSizes.at(i) == -1)
            {
                this->listViewWidget->resizeColumnToContents(i);
            }
            else
            {
                this->listViewWidget->setColumnWidth(i, columnSizes.at(i));
            }
        }
    }

    // enable stretching last column in list view
    this->listViewWidget->horizontalHeader()->setStretchLastSection(true);

    // reset column order setting in config file if number of values is incorrect
    if (!columnOrder.empty() &&
        columnOrder.size() != this->listViewModel->columnCount())
    {
        columnOrder.clear();
        for (int i = 0; i < this->listViewModel->columnCount(); i++)
        {
            columnOrder.push_back(i);
        }
        CoreSettingsSetValue(SettingsID::RomBrowser_ColumnOrder, columnOrder);
    }

    // update list view's column order
    for (size_t i = 0; i < columnOrder.size(); i++)
    {
        this->listViewWidget->horizontalHeader()->moveSection(this->listViewWidget->horizontalHeader()->visualIndex(i), columnOrder.at(i));
    }

    // reset column visibility setting in config file if number of values is incorrect
    if (!columnVisibility.empty() &&
        columnVisibility.size() != this->listViewModel->columnCount())
    {
        columnVisibility.clear();
        columnVisibility.resize(this->listViewModel->columnCount(), 0);
        for (int i = 0; i < 3; i++)
        {
            columnVisibility.at(i) = 1;
        }
        CoreSettingsSetValue(SettingsID::RomBrowser_ColumnVisibility, columnVisibility);
    }

    // update list view's column visibilities
    for (size_t i = 0; i < columnVisibility.size(); i++)
    {
        if (columnVisibility.at(i) == 0)
        {
            this->listViewWidget->horizontalHeader()->setSectionHidden(i, true);
        }
    }

    // generate 'Play Game with Disk' menu here
    // instead of when a context menu has been requested,
    // this should save a lot of otherwise wasted CPU cycles
    this->generatePlayWithDiskMenu();

    // when canceled, we shouldn't switch to the grid/list view
    // because that can cause some flicker, so just return here
    // and don't do anything because a refresh will be triggered
    // later on anyways
    if (canceled)
    {
        return;
    }

    if (this->listViewModel->rowCount() == 0)
    {
        this->stackedWidget->setCurrentWidget(this->emptyWidget);
        return;
    }

    if (downloadCovers)
    {
        downloadCovers->setEnabled(true);
        if (automaticCovers->isChecked())
            DownloadMissingCovers();
    }

    // prevent flicker by forcing the loading screen
    // to be shown at least 300ms
    qint64 elapsedTime = this->romSearcherTimer.elapsed();
    if (elapsedTime < 300)
    {
        this->startTimer(300 - elapsedTime);
        return;
    }

    this->stackedWidget->setCurrentWidget(this->currentViewWidget);
    this->searchWidget->setVisible(this->showSearchWidget);
}

void RomBrowserWidget::on_Action_PlayGame(void)
{
    emit this->PlayGame(this->getCurrentRom());
}

void RomBrowserWidget::on_Action_PlayGameWith(void)
{
    RomBrowserModelData data;

    if (!this->getCurrentData(data))
    {
        return;
    }

    emit this->PlayGameWith(data.type, data.file);
}

void RomBrowserWidget::on_Menu_PlayGameWithDisk(QAction* action)
{
    RomBrowserModelData cartridgeData;
    RomBrowserModelData diskData;
    bool hasDiskData = !action->data().isNull();

    if (!this->getCurrentData(cartridgeData))
    {
        return;
    }

    if (hasDiskData)
    {
        diskData = action->data().value<RomBrowserModelData>();
        emit this->PlayGameWithDisk(cartridgeData.file, diskData.file);
    }
    else
    {
        emit this->PlayGameWith(CoreRomType::Cartridge, cartridgeData.file);
    }
}

void RomBrowserWidget::on_Action_PlayGameWithSlot(int slot)
{
    RomBrowserModelData data;

    if (!this->getCurrentData(data))
    {
        return;
    }

    emit this->PlayGameWithSlot(data.file, slot);
}

void RomBrowserWidget::on_Action_RefreshRomList(void)
{
    this->RefreshRomList();
}

void RomBrowserWidget::on_Action_OpenRomDirectory(void)
{
    QString directory = QString::fromStdString(CoreSettingsGetStringValue(SettingsID::RomBrowser_Directory));

    if (directory.isEmpty())
    {
        return;
    }

    QDesktopServices::openUrl(QUrl("file:///" + directory));
}   

void RomBrowserWidget::on_Action_ChangeRomDirectory(void)
{
    emit this->ChangeRomDirectory();
}

void RomBrowserWidget::on_Action_RomInformation(void)
{
    emit this->RomInformation(this->getCurrentRom());
}

void RomBrowserWidget::on_Action_EditGameSettings(void)
{
    emit this->EditGameSettings(this->getCurrentRom());
}

void RomBrowserWidget::on_Action_EditGameInputSettings(void)
{
    emit this->EditGameInputSettings(this->getCurrentRom());
}

void RomBrowserWidget::on_Action_EditCheats(void)
{
    emit this->Cheats(this->getCurrentRom());
}

void RomBrowserWidget::on_Action_ResetColumnSizes(void)
{
    std::vector<int> columnVisibility = CoreSettingsGetIntListValue(SettingsID::RomBrowser_ColumnVisibility);
    this->listViewWidget->horizontalHeader()->setStretchLastSection(false);

    for (int i = 0; i < this->listViewModel->columnCount(); i++)
    {
        this->listViewWidget->horizontalHeader()->setSectionHidden(i, false);
    }

    this->listViewWidget->resizeColumnsToContents();
    this->listViewWidget->horizontalHeader()->setStretchLastSection(true);

    for (size_t i = 0; i < columnVisibility.size(); i++)
    {
        if (columnVisibility.at(i) == 0)
        {
            this->listViewWidget->horizontalHeader()->setSectionHidden(i, true);
        }
    }
}

void RomBrowserWidget::on_Action_SetCoverImage(void)
{
    QString sourceFile;
    QFileInfo sourceFileInfo;

    QPair<QStandardItemModel*, QSortFilterProxyModel*> model = this->getCurrentModel();
    QAbstractItemView* view  = this->getCurrentModelView();
    if (model.first == nullptr || model.second == nullptr || view == nullptr)
    {
        return;
    }

    if (this->coversDirectory.isEmpty())
    {
        return;
    }

    sourceFile = QFileDialog::getOpenFileName(this, tr("Open Cover Image"), "", tr("Cover Image (*.png *.jpeg *.jpg)"));
    if (sourceFile.isEmpty())
    {
        return;
    }

    // retrieve file info
    sourceFileInfo = QFileInfo(sourceFile);

    QModelIndex         index = model.second->mapToSource(view->currentIndex());
    RomBrowserModelData data  = model.first->itemData(index).last().value<RomBrowserModelData>();

    // construct new file name (for the cover)
    QString newFileName = this->coversDirectory;
    newFileName += CORE_DIR_SEPERATOR_STR;
    newFileName += QString::fromStdString(data.settings.MD5);
    newFileName += ".";
    newFileName += sourceFileInfo.suffix();

    // create covers directory when needed
    if (!QDir().exists(this->coversDirectory))
    {
        QDir().mkdir(this->coversDirectory);
    }

    // remove old cover when
    // cover file exists
    // and contains the MD5
    if (!data.coverFile.isEmpty() && 
        QFile::exists(data.coverFile) &&
        data.coverFile.contains(QString::fromStdString(data.settings.MD5)))
    {
        QFile::remove(data.coverFile);
    }

    // copy new one
    QFile::copy(sourceFile, newFileName);

    updateCoverItems(index.row(), data);
}

void RomBrowserWidget::on_Action_RemoveCoverImage(void)
{
    QPair<QStandardItemModel*, QSortFilterProxyModel*> model = this->getCurrentModel();
    QAbstractItemView*  view  = this->getCurrentModelView();
    if (model.first == nullptr || model.second == nullptr || view == nullptr)
    {
        return;
    }

    QModelIndex         index = model.second->mapToSource(view->currentIndex());
    RomBrowserModelData data  = model.first->itemData(index).last().value<RomBrowserModelData>();
    if (!data.coverFile.isEmpty() && QFile::exists(data.coverFile))
    {
        QFile::remove(data.coverFile);
    }

    updateCoverItems(index.row(), data);
}

void RomBrowserWidget::updateCoverItems(int row, RomBrowserModelData data)
{
    data.coverFile.clear();
    const QIcon icon = getCurrentCover(data.file, data.header, data.settings, data.coverFile);
    for (auto* model : {gridViewModel, listViewModel})
    {
        auto* item = model->item(row, 0);
        if (!item) continue;
        if (model == gridViewModel || InterfacePreview::Enabled())
            item->setIcon(icon);
        item->setData(QVariant::fromValue(data));
    }
}
