// One-time migration for the official Windows 0.2.4 portable release.
// Run beside the closed XRM64.exe. Uses its Qt and RMG-Core DLLs.
#include <RMG/UserInterface/PortableUpdate.hpp>
#include <RMG-Core/Version.hpp>
#include <QApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QProgressDialog>
#include <string_view>

static int Fail(const QString& reason)
{
    QMessageBox::warning(nullptr, "XRM64 upgrade", reason);
    return 1;
}

int main(int argc, char** argv)
{
    // DownloadAndSchedule starts a copy outside the live DLLs, without Qt GUI plugins.
    if (argc == 4 && std::string_view(argv[1]) == "--xrm64-apply-update") {
        QCoreApplication helper(argc, argv);
        if (helper.arguments().last() != "XRM64-0.2.5-Windows-x64") return 1;
        return PortableUpdate::HandleStartup(helper.arguments()).value_or(1);
    }
    if (argc != 1) return 1;
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    const QDir install(app.applicationDirPath());
    QFile program(install.filePath("XRM64.exe"));
    if (CoreGetVersion() != "0.2.4" || !install.exists("portable.txt") ||
        !install.exists("Core/mupen64plus.dll") ||
        !program.open(QIODevice::ReadWrite | QIODevice::ExistingOnly) ||
        QCryptographicHash::hash(program.readAll(), QCryptographicHash::Sha256).toHex() !=
            "e41a4fbdc21a5bc028bff240d7b05616385197e1b5ec292c0bd71d25c4e6f56d")
        return Fail("Close XRM64 and run this tool inside the official XRM64 0.2.4 portable folder. "
                    "The folder and XRM64.exe must be writable.");
    program.close();

    // Fetch only the public release metadata. DownloadAndSchedule owns the consent
    // prompt and performs the first request for the ZIP only after approval.
    QNetworkAccessManager manager;
    manager.setTransferTimeout(15000);
    QNetworkRequest request(QUrl("https://api.github.com/repos/EmuDenXR/XRM64/releases/tags/v0.2.5"));
    request.setRawHeader("User-Agent", "XRM64 Windows updater");
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::SameOriginRedirectPolicy);
    auto* reply = manager.get(request);
    QProgressDialog progress("Checking XRM64 0.2.5 release details...", "Cancel", 0, 0);
    progress.setWindowTitle("XRM64 upgrade");
    progress.setMinimumDuration(0);
    QEventLoop loop;
    QObject::connect(&progress, &QProgressDialog::canceled, reply, &QNetworkReply::abort);
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    progress.show();
    if (!reply->isFinished()) loop.exec();
    progress.hide();
    if (progress.wasCanceled()) return 0;
    if (reply->error() != QNetworkReply::NoError)
        return Fail("Could not check the release on GitHub. Please try again later.");
    const auto entry = QJsonDocument::fromJson(reply->readAll()).object();
    const auto release = PortableUpdate::NewestRelease({entry}, "0.2.4");
    if (entry.value("tag_name") != "v0.2.5" || entry.value("prerelease").toBool() ||
        !release || release->version != "0.2.5" ||
        release->fileName != "XRM64-0.2.5-Windows-x64-Portable.zip")
        return Fail("The official XRM64 0.2.5 Windows package is not available. Please try again later.");
    PortableUpdate::DownloadAndSchedule(nullptr, *release);
    return 0;
}
