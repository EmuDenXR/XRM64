#include "PortableUpdate.hpp"
#include <RMG-Core/Archive.hpp>
#include <RMG-Core/Version.hpp>

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonObject>
#include <QLockFile>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QProgressDialog>
#include <QPushButton>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QVersionNumber>
#include <Windows.h>
#include <algorithm>
#include <climits>

namespace PortableUpdate {
namespace {

struct Version {
    QVersionNumber number;
    int preview;
};

std::optional<Version> ParseVersion(const QString& value)
{
    static const QRegularExpression pattern(R"(\Av?(\d{1,8}\.\d{1,8}(?:\.\d{1,8})?)(?:-preview\.(\d{1,8}))?\z)");
    const auto match = pattern.match(value);
    if (!match.hasMatch()) return std::nullopt;
    auto version = QVersionNumber::fromString(match.captured(1));
    if (version.segmentCount() == 2)
        version = QVersionNumber(version.majorVersion(), version.minorVersion(), 0);
    return Version{version,
                   match.captured(2).isEmpty() ? INT_MAX : match.captured(2).toInt()};
}

bool Newer(const Version& a, const Version& b)
{
    const auto result = QVersionNumber::compare(a.number, b.number);
    return result ? result > 0 : a.preview > b.preview;
}

QString Program() { return "XRM64.exe"; }

QString AssetOrigin()
{
#ifdef XRM64_UPDATER_REHEARSAL
    bool valid = false;
    const auto port = qEnvironmentVariableIntValue("XRM64_REHEARSAL_PORT", &valid);
    if (!valid || port < 1024 || port > 65535) return {};
    return "http://127.0.0.1:" + QString::number(port);
#else
    return "https://github.com";
#endif
}

bool IsUpdateFolder(const QDir& install, const QString& name)
{
    static const QRegularExpression pattern(R"(\A\.xrm64-update-[A-Za-z0-9]{6}\z)");
    return pattern.match(name).hasMatch() &&
           QFileInfo(install.filePath(name)).canonicalFilePath() == install.filePath(name);
}

bool IsBundledFile(const QString& path)
{
    if (path.startsWith("Data/RMG-XR/HunterProfiles/"))
        return path.count('/') == 3 && path.endsWith(".rmgxr-hunter.csv");
    if (path.startsWith("Data/Cheats/"))
        return path.count('/') == 2 && path.endsWith(".cht");
    if (path.startsWith("Core/") || path.startsWith("Plugin/") || path.startsWith("plugins/"))
        return path.endsWith(".dll", Qt::CaseInsensitive);
    if (path.startsWith("licenses/")) return true;
    if (!path.contains('/') && path.endsWith(".dll", Qt::CaseInsensitive)) return true;
    static const QStringList shipped = {
        Program(), "portable.txt", "interface-preview.txt", "qt.conf", "START-HERE.txt",
        "SOURCE.txt", "QUICK-START.md", "COMPATIBILITY.md", "RELEASE-NOTES.md",
        "Data/font-LICENSE.txt", "Data/font.ttf", "Data/gamecontrollerdb.txt",
        "Data/GLideN64.custom.ini", "Data/InputProfileDB.json", "Data/mupen64plus.ini"
    };
    return shipped.contains(path);
}

bool SafeDestination(const QDir& root, const QString& relative)
{
    QString path = root.absolutePath();
    for (const auto& part : relative.split('/')) {
        path += '/' + part;
        const auto attributes = GetFileAttributesW(reinterpret_cast<LPCWSTR>(QDir::toNativeSeparators(path).utf16()));
        if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_REPARSE_POINT))
            return false;
    }
    return true;
}

enum class InstallResult { Applied, Unchanged, RecoveryNeeded };

// Back up the previous files before publishing the new executable.
InstallResult Install(const QDir& install, const QDir& payload, const QDir& backup)
{
    if (!payload.exists(Program()) || !payload.exists("libRMG-Core.dll") ||
        !payload.exists("Core/mupen64plus.dll") || !payload.exists("portable.txt"))
        return InstallResult::Unchanged;
    struct Change { QString path; bool backedUp = false; bool installed = false; };
    QList<Change> changes;
    QDirIterator it(payload.absolutePath(), QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const auto path = payload.relativeFilePath(it.next());
        if (!IsBundledFile(path) || !SafeDestination(install, path)) return InstallResult::Unchanged;
        if (QFileInfo(install.filePath(path)).isDir()) return InstallResult::Unchanged;
        if (path.startsWith("Data/RMG-XR/HunterProfiles/") && install.exists(path)) continue;
        changes.append({path});
    }
    // The executable is usually the first file locked by a second instance.
    std::stable_sort(changes.begin(), changes.end(),
                     [](const Change& a, const Change& b) { return a.path == Program() && b.path != Program(); });
    const auto backupFile = [&](Change& change) {
        const auto dest = install.filePath(change.path);
        const auto previous = backup.filePath(change.path);
        if (!QDir().mkpath(QFileInfo(dest).absolutePath()) ||
            !QDir().mkpath(QFileInfo(previous).absolutePath())) return false;
        if (QFileInfo::exists(dest)) {
            if (!QFile::rename(dest, previous)) return false;
            change.backedUp = true;
        }
        return true;
    };
    const auto installFile = [&](Change& change) {
        change.installed = QFile::rename(payload.filePath(change.path), install.filePath(change.path));
        return change.installed;
    };
    if (std::all_of(changes.begin(), changes.end(), backupFile) &&
        std::all_of(changes.rbegin(), changes.rend(), installFile))
        return InstallResult::Applied;
    bool restored = true;
    for (auto it = changes.crbegin(); it != changes.crend(); ++it) {
        if (it->installed && !QFile::remove(install.filePath(it->path))) restored = false;
        if (it->backedUp && !QFile::rename(backup.filePath(it->path), install.filePath(it->path))) restored = false;
    }
    return restored ? InstallResult::Unchanged : InstallResult::RecoveryNeeded;
}

bool WaitForParent(const QString& pidText)
{
    bool valid = false;
    const auto pid = pidText.toUInt(&valid);
    if (!valid || !pid) return false;
    const auto process = OpenProcess(SYNCHRONIZE, FALSE, pid);
    if (!process) return GetLastError() == ERROR_INVALID_PARAMETER;
    const auto result = WaitForSingleObject(process, 120000);
    CloseHandle(process);
    return result == WAIT_OBJECT_0;
}

}

QUrl ReleaseFeed()
{
#ifdef XRM64_UPDATER_REHEARSAL
    const auto origin = AssetOrigin();
    return origin.isEmpty() ? QUrl{} : QUrl(origin + "/releases");
#else
    return QUrl("https://api.github.com/repos/EmuDenXR/XRM64/releases?per_page=30");
#endif
}

std::optional<Release> NewestRelease(const QJsonArray& releases, const QString& currentVersion)
{
    auto best = ParseVersion(currentVersion);
    const auto origin = AssetOrigin();
    if (!best || origin.isEmpty()) return std::nullopt;
    std::optional<Release> selected;
    static const QRegularExpression digestPattern(R"(\Asha256:([a-fA-F0-9]{64})\z)");
    for (const auto& entry : releases) {
        const auto object = entry.toObject();
        const auto tag = object.value("tag_name").toString();
        const auto version = ParseVersion(tag);
        if (object.value("draft").toBool() || !version || !Newer(*version, *best)) continue;
        const auto number = tag.startsWith('v') ? tag.mid(1) : tag;
        // Pre-consent clients only match the legacy name. Never publish that alias.
        const auto name = "XRM64-" + number + "-Windows-x64-Portable.zip";
        const auto expectedUrl = origin + "/EmuDenXR/XRM64/releases/download/" + tag + '/' + name;
        for (const auto& item : object.value("assets").toArray()) {
            const auto asset = item.toObject();
            const auto digest = digestPattern.match(asset.value("digest").toString());
            const auto size = asset.value("size").toInteger();
            if (asset.value("name").toString() != name ||
                asset.value("browser_download_url").toString() != expectedUrl ||
                asset.value("state").toString() != "uploaded" || !digest.hasMatch() ||
                size <= 0 || size > 512 * 1024 * 1024) continue;
            best = version;
            selected = Release{number, name, QUrl(expectedUrl), digest.captured(1).toLower().toLatin1(), size};
            break;
        }
    }
    return selected;
}

bool DownloadAndSchedule(QWidget* parent, const Release& release)
{
    // Both startup and Help use this gate. Do not create a staging folder
    // or contact the asset URL until the user accepts this exact release.
    QMessageBox prompt(parent);
    prompt.setObjectName("xrm64UpdateConsent");
    prompt.setWindowTitle("XRM64 update available");
    prompt.setTextFormat(Qt::PlainText);
    prompt.setIcon(QMessageBox::Question);
    prompt.setText("Update XRM64 to " + release.version + "?");
    prompt.setInformativeText(
        QString("You're running XRM64 %1. The download is %2 MB.\n\n"
                "XRM64 will restart to install the update. Your settings, saves and game profiles will be kept.")
            .arg(QString::fromStdString(CoreGetVersion()))
            .arg(release.size / 1000000.0, 0, 'f', 1));
    auto* download = prompt.addButton("Download and install", QMessageBox::AcceptRole);
    auto* later = prompt.addButton("Later", QMessageBox::RejectRole);
    prompt.setDefaultButton(later);
    prompt.setEscapeButton(later);
    prompt.exec();
    if (prompt.clickedButton() != download) return false;

    const QDir install(QCoreApplication::applicationDirPath());
    QTemporaryDir work(install.filePath(".xrm64-update-XXXXXX"));
    auto error = [&](const QString& message) {
        QMessageBox::warning(parent, "XRM64 update", message);
        return false;
    };
    if (!work.isValid()) return error("Could not prepare the update folder. Check that the XRM64 folder is writable.");
    const auto archivePath = work.filePath(release.fileName);
    QFile file(archivePath);
    if (!file.open(QIODevice::WriteOnly)) return error(file.errorString());
    QNetworkAccessManager manager;
    manager.setTransferTimeout(30000);
    QNetworkRequest request(release.url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    auto* reply = manager.get(request);
    QProgressDialog progress("Downloading XRM64 " + release.version + "…", "Cancel", 0, 100, parent);
    progress.setWindowTitle("XRM64 update");
    progress.setWindowModality(Qt::ApplicationModal);
    progress.setMinimumDuration(0);
    progress.setAutoClose(false);
    progress.setAutoReset(false);
    progress.setValue(0);
    QEventLoop loop;
    QCryptographicHash hash(QCryptographicHash::Sha256);
    bool writeFailed = false;
    const auto read = [&] {
        const auto bytes = reply->readAll();
        if (file.size() + bytes.size() > release.size || file.write(bytes) != bytes.size()) {
            writeFailed = true;
            reply->abort();
        } else {
            hash.addData(bytes);
        }
    };
    QObject::connect(reply, &QNetworkReply::readyRead, &loop, read);
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QObject::connect(&progress, &QProgressDialog::canceled, reply, &QNetworkReply::abort);
    QObject::connect(reply, &QNetworkReply::downloadProgress, &progress,
                     [&](qint64 received) { progress.setValue(int(100 * received / release.size)); });
    if (!reply->isFinished()) loop.exec();
    if (!writeFailed && reply->error() == QNetworkReply::NoError) read();
    progress.hide();
    if (progress.wasCanceled()) return false;
    if (writeFailed || reply->error() != QNetworkReply::NoError)
        return error("Download failed. " + reply->errorString());
    if (file.size() != release.size || hash.result().toHex() != release.sha256 || !file.flush())
        return error("The downloaded file could not be verified.");
    file.close();
    const auto unpacked = work.filePath("payload");
    if (!QDir().mkpath(unpacked) || !CoreUnzip(archivePath.toStdU32String(), unpacked.toStdU32String()))
        return error("Could not unpack the update.");
    const auto payload = QDir(unpacked).filePath("XRM64-" + release.version + "-Windows-x64");
    if (!QFileInfo::exists(QDir(payload).filePath(Program())))
        return error("The release ZIP has an unexpected folder layout.");

    // Run a copy of the existing updater from outside the live binaries.
    const auto helper = work.filePath(Program());
    if (!QFile::copy(QCoreApplication::applicationFilePath(), helper))
        return error("Could not prepare the update helper.");
    for (const auto& dll : install.entryList({"*.dll"}, QDir::Files))
        if (!QFile::copy(install.filePath(dll), work.filePath(dll)))
            return error("Could not prepare the update helper libraries.");
    const QStringList arguments = {"--xrm64-apply-update", QString::number(QCoreApplication::applicationPid()),
                                   QFileInfo(payload).fileName()};
    if (!QProcess::startDetached(helper, arguments, work.path()))
        return error("Could not start the update helper.");
    work.setAutoRemove(false);
    return true;
}

std::optional<int> HandleStartup(const QStringList& arguments)
{
    if (arguments.size() != 4 || arguments[1] != "--xrm64-apply-update")
        return std::nullopt;
    const QDir work(QCoreApplication::applicationDirPath());
    QDir install(work);
    if (!install.cdUp() || !IsUpdateFolder(install, work.dirName()) ||
        !install.exists(Program()) || !install.exists("portable.txt"))
        return 1;
    static const QRegularExpression folderPattern(R"(\AXRM64-[0-9.]+(?:-preview\.[0-9]+)?-Windows-x64\z)");
    if (!folderPattern.match(arguments[3]).hasMatch() || !WaitForParent(arguments[2])) return 1;
    QLockFile lock(install.filePath(".xrm64-update.lock"));
    if (!lock.tryLock()) return 1;
    const auto result = Install(install, QDir(work.filePath("payload/" + arguments[3])),
                                QDir(work.filePath("backup")));
    if (result != InstallResult::Applied) {
        const auto message = "XRM64 could not install the update. Recovery files are in:\n" + work.absolutePath();
        MessageBoxW(nullptr, reinterpret_cast<LPCWSTR>(message.utf16()), L"XRM64 update", MB_OK | MB_ICONWARNING);
    } else {
        // The helper is still running from this directory. The restarted
        // application will remove it after the helper exits.
        const auto marker = install.filePath(".xrm64-update-cleanup");
        QFile cleanup(marker);
        if (cleanup.open(QIODevice::WriteOnly | QIODevice::Truncate))
            cleanup.write(work.dirName().toUtf8());
    }
    lock.unlock();
    if (result != InstallResult::RecoveryNeeded)
        QProcess::startDetached(install.filePath(Program()), {}, install.absolutePath());
    return result == InstallResult::Applied ? 0 : 1;
}

void CleanupCompletedUpdate()
{
    const QDir install(QCoreApplication::applicationDirPath());
    QFile cleanup(install.filePath(".xrm64-update-cleanup"));
    if (!cleanup.open(QIODevice::ReadOnly)) return;
    const auto name = QString::fromUtf8(cleanup.read(100));
    cleanup.close();
    if (IsUpdateFolder(install, name) && QDir(install.filePath(name)).removeRecursively())
        cleanup.remove();
}

}
