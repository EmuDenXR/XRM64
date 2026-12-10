#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <optional>

class QWidget;
class QJsonArray;

namespace PortableUpdate {

struct Release {
    QString version;
    QString fileName;
    QUrl url;
    QByteArray sha256;
    qint64 size;
};

std::optional<Release> NewestRelease(const QJsonArray& releases, const QString& currentVersion);
QUrl ReleaseFeed();
bool DownloadAndSchedule(QWidget* parent, const Release& release);
std::optional<int> HandleStartup(const QStringList& arguments);
void CleanupCompletedUpdate();

}
