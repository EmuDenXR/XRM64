// Windows fixture for the release selector and the production install path.
#include "../../Source/RMG/UserInterface/PortableUpdate.cpp"
#include <cassert>
#include <QJsonArray>
#include <QApplication>
#include <QKeyEvent>
#include <QNetworkProxy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>

using namespace PortableUpdate;

static QJsonObject ReleaseFixture(QString version, bool draft = false, QString digest = QString(64, 'a'))
{
    const auto name = "XRM64-" + version + "-Windows-x64-Portable.zip";
    const QJsonObject asset{
        {"name", name}, {"state", "uploaded"}, {"digest", "sha256:" + digest}, {"size", 100},
        {"browser_download_url", "https://github.com/EmuDenXR/XRM64/releases/download/v" + version + '/' + name}
    };
    return {{"tag_name", "v" + version}, {"draft", draft}, {"assets", QJsonArray{asset}}};
}

static void Write(const QDir& dir, const QString& path, const QByteArray& data)
{
    const auto target = dir.filePath(path);
    assert(QDir().mkpath(QFileInfo(target).absolutePath()));
    QFile file(target);
    assert(file.open(QIODevice::WriteOnly));
    assert(file.write(data) == data.size());
}

static QByteArray Read(const QDir& dir, const QString& path)
{
    QFile file(dir.filePath(path));
    assert(file.open(QIODevice::ReadOnly));
    return file.readAll();
}

static void TestConsent()
{
    // Observe the actual download gate on loopback. No GitHub request or
    // working update package is involved, even on the affirmative path.
    QNetworkProxy::setApplicationProxy(QNetworkProxy::NoProxy);
    QTcpServer server;
    assert(server.listen(QHostAddress::LocalHost));
    Release release{"9.9.9", "fixture.zip",
        QUrl(QString("http://127.0.0.1:%1/fixture.zip").arg(server.serverPort())),
        QByteArray(64, 'a'), 42000000};
    int requests = 0;
    bool approved = false;
    QObject::connect(&server, &QTcpServer::newConnection, &server, [&] {
        assert(approved);
        auto* socket = server.nextPendingConnection();
        QObject::connect(socket, &QTcpSocket::readyRead, socket, [&, socket] {
            assert(socket->readAll().startsWith("GET /fixture.zip "));
            ++requests;
            socket->write("HTTP/1.1 200 OK\r\nContent-Length: 3\r\nConnection: close\r\n\r\nbad");
            socket->disconnectFromHost();
        });
    });
    const auto folders = [] {
        return QDir(QCoreApplication::applicationDirPath()).entryList(
            {".xrm64-update-*"}, QDir::Dirs | QDir::Hidden | QDir::NoDotAndDotDot);
    };
    const auto before = folders();
    for (int action = 0; action < 5; ++action) {
        bool asked = false, invalidRejected = false;
        QTimer driver;
        QObject::connect(&driver, &QTimer::timeout, &driver, [&] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box) return;
            if (box->objectName() != "xrm64UpdateConsent") {
                assert(approved && requests == 1 && box->text().contains("could not be verified"));
                invalidRejected = true;
                box->accept();
                return;
            }
            assert(!asked && !requests && folders() == before);
            asked = true;
            assert(box->text().contains(release.version));
            assert(box->informativeText().contains(QString::fromStdString(CoreGetVersion())));
            assert(box->informativeText().contains("42.0 MB"));
            assert(box->defaultButton() && box->defaultButton()->text() == "Later");
            assert(box->escapeButton() == box->defaultButton());
            if (action == 0) box->defaultButton()->click();
            else if (action == 1) box->close();
            else if (action == 2 || action == 3) {
                QKeyEvent key(QEvent::KeyPress, action == 2 ? Qt::Key_Escape : Qt::Key_Return, Qt::NoModifier);
                QApplication::sendEvent(box, &key);
            } else {
                for (auto* button : box->buttons()) {
                    if (box->buttonRole(button) != QMessageBox::AcceptRole) continue;
                    assert(button->text() == "Download and install");
                    approved = true;
                    button->click();
                    return;
                }
                assert(false);
            }
        });
        driver.start(5);
        assert(!DownloadAndSchedule(nullptr, release));
        driver.stop();
        assert(asked && folders() == before);
        assert(approved == (action == 4) && requests == int(approved) && invalidRejected == approved);
    }
}

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    TestConsent();
    const QJsonArray releases{ReleaseFixture("0.1.0-preview.2"), ReleaseFixture("0.1.0-preview.10"),
                              ReleaseFixture("0.1.0-preview.9"), ReleaseFixture("2.0.0", true),
                              ReleaseFixture("3.0.0", false, "bad")};
    assert(NewestRelease(releases, "0.1.0-preview.2")->version == "0.1.0-preview.10");
    assert(!NewestRelease(releases, "0.1.0-preview.10"));
    assert(!NewestRelease(releases, "0.1.0"));
    assert(!NewestRelease(releases, "commit-hash"));
    assert(NewestRelease({ReleaseFixture("0.1.0")}, "0.1.0-preview.10")->version == "0.1.0");
    assert(!NewestRelease({ReleaseFixture("2.0.0", false, "bad")}, "0.1.0"));
    assert(NewestRelease({ReleaseFixture("0.1.1")}, "0.1")->version == "0.1.1");
    assert(NewestRelease({ReleaseFixture("0.1")}, "0.1.0-preview.2")->version == "0.1");
    assert(!NewestRelease({ReleaseFixture("0.1")}, "0.1.0"));
    assert(!NewestRelease({ReleaseFixture("0.1.1")}, "0.1.1"));
    assert(NewestRelease({ReleaseFixture("0.1.1"), ReleaseFixture("0.1.2")}, "0.1.1")->version == "0.1.2");
    assert(!NewestRelease({ReleaseFixture("0.1.2")}, "0.1.2"));
    assert(NewestRelease({ReleaseFixture("0.1.2"), ReleaseFixture("0.2.0")}, "0.1.2")->version == "0.2.0");
    assert(!NewestRelease({ReleaseFixture("0.2.0", true)}, "0.1.2"));
    assert(!NewestRelease({ReleaseFixture("0.1.2"), ReleaseFixture("0.2.0")}, "0.2.0"));
    assert(NewestRelease({ReleaseFixture("0.2.0"), ReleaseFixture("0.2.1")}, "0.2.0")->version == "0.2.1");
    assert(!NewestRelease({ReleaseFixture("0.2.1", true)}, "0.2.0"));
    assert(!NewestRelease({ReleaseFixture("0.2.1")}, "0.2.1"));
    const QJsonArray patchReleases{ReleaseFixture("0.2.1"), ReleaseFixture("0.2.2")};
    const auto patch = NewestRelease(patchReleases, "0.2.1");
    assert(patch && patch->version == "0.2.2");
    assert(!NewestRelease(patchReleases, "0.2.2"));
    assert(!NewestRelease({ReleaseFixture("0.2.2", true)}, "0.2.1"));
    assert(!NewestRelease({ReleaseFixture("0.2.2", false, "bad")}, "0.2.1"));

    const QJsonArray worldReleases{ReleaseFixture("0.2.3"), ReleaseFixture("0.2.2")};
    const auto world = NewestRelease(worldReleases, "0.2.2");
    assert(world && world->version == "0.2.3");
    assert(world->fileName == "XRM64-0.2.3-Windows-x64-Portable.zip");
    assert(!NewestRelease(worldReleases, "0.2.3"));
    assert(!NewestRelease({ReleaseFixture("0.2.3", true)}, "0.2.2"));
    assert(!NewestRelease({ReleaseFixture("0.2.3", false, "bad")}, "0.2.2"));

    const QJsonArray pacingReleases{ReleaseFixture("0.2.4"), ReleaseFixture("0.2.3")};
    const auto pacing = NewestRelease(pacingReleases, "0.2.3");
    assert(pacing && pacing->version == "0.2.4");
    assert(pacing->fileName == "XRM64-0.2.4-Windows-x64-Portable.zip");
    assert(!NewestRelease(pacingReleases, "0.2.4"));
    assert(!NewestRelease({ReleaseFixture("0.2.4", true)}, "0.2.3"));
    assert(!NewestRelease({ReleaseFixture("0.2.4", false, "bad")}, "0.2.3"));

    const QJsonArray consentReleases{ReleaseFixture("0.2.5"), ReleaseFixture("0.2.4")};
    const auto upgrade = NewestRelease(consentReleases, "0.2.4");
    assert(upgrade && upgrade->fileName == "XRM64-0.2.5-Windows-x64-Portable.zip");
    assert(!NewestRelease(consentReleases, "0.2.5"));
    auto legacy = ReleaseFixture("0.2.5");
    auto asset = legacy["assets"].toArray().first().toObject();
    asset["name"] = "XRM64-0.2.5-Windows-x64.zip";
    asset["browser_download_url"] = upgrade->url.toString().replace("-Portable.zip", ".zip");
    legacy["assets"] = QJsonArray{asset};
    assert(!NewestRelease({legacy}, "0.2.4"));
    assert(NewestRelease({ReleaseFixture("0.2.6")}, "0.2.5")->version == "0.2.6");

    QTemporaryDir directory;
    assert(directory.isValid());
    const QDir install(directory.filePath("with spaces & unicode"));
    const QDir payload(directory.filePath("payload"));
    const QStringList shipped = {"XRM64.exe", "libRMG-Core.dll", "Core/mupen64plus.dll", "portable.txt"};
    for (const auto& file : shipped) {
        Write(install, file, "old");
        Write(payload, file, "new");
    }
    const QString profile = "Data/RMG-XR/HunterProfiles/GAME.rmgxr-hunter.csv";
    Write(payload, profile, "new rule");
    Write(install, profile, "my rule");
    Write(install, "Config/mupen64plus.cfg", "my settings");
    Write(install, "Save/Game/test.eep", "my save");
    Write(install, "Save/State/test.st0", "my state");
    Write(install, "Data/Textures/fixture/texture.png", "custom texture");

    const QDir rejectedBackup(directory.filePath("rejected-backup"));
    Write(payload, "Config/mupen64plus.cfg", "package settings");
    assert(Install(install, payload, rejectedBackup) == InstallResult::Unchanged);
    assert(Read(install, "XRM64.exe") == "old");
    assert(QFile::remove(payload.filePath("Config/mupen64plus.cfg")));

    const auto core = QDir::toNativeSeparators(install.filePath("Core/mupen64plus.dll"));
    const auto held = CreateFileW(reinterpret_cast<LPCWSTR>(core.utf16()), GENERIC_READ, FILE_SHARE_READ,
                                  nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    assert(held != INVALID_HANDLE_VALUE);
    assert(Install(install, payload, rejectedBackup) == InstallResult::Unchanged);
    CloseHandle(held);
    for (const auto& file : shipped) assert(Read(install, file) == "old");

    const QDir backup(directory.filePath("backup"));
    assert(Install(install, payload, backup) == InstallResult::Applied);
    for (const auto& file : shipped) {
        assert(Read(install, file) == "new");
        assert(Read(backup, file) == "old");
    }
    assert(Read(install, profile) == "my rule");
    assert(Read(install, "Config/mupen64plus.cfg") == "my settings");
    assert(Read(install, "Save/Game/test.eep") == "my save");
    assert(Read(install, "Save/State/test.st0") == "my state");
    assert(Read(install, "Data/Textures/fixture/texture.png") == "custom texture");

    if (app.arguments().size() == 3) {
        const auto packagePath = app.arguments()[1];
        const auto invalidPath = app.arguments()[2];
        const QDir extracted(directory.filePath("extracted"));
        assert(QDir().mkpath(extracted.absolutePath()));
        assert(!CoreUnzip(invalidPath.toStdU32String(), extracted.absolutePath().toStdU32String()));
        assert(!QFileInfo::exists(directory.filePath("outside.txt")));
        assert(CoreUnzip(packagePath.toStdU32String(), extracted.absolutePath().toStdU32String()));
        const QDir realPayload(extracted.filePath(QFileInfo(packagePath).completeBaseName()));
        assert(Install(install, realPayload, QDir(directory.filePath("real-backup"))) == InstallResult::Applied);
        assert(Read(install, "XRM64.exe").startsWith("MZ"));
        assert(Read(install, profile) == "my rule");
        assert(Read(install, "Config/mupen64plus.cfg") == "my settings");
        assert(Read(install, "Save/Game/test.eep") == "my save");
        assert(Read(install, "Save/State/test.st0") == "my state");
        assert(Read(install, "Data/Textures/fixture/texture.png") == "custom texture");
    }
    return 0;
}
