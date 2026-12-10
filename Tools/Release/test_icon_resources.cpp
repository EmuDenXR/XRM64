// Render the real application icon themes through the packaged Qt plugins.
#include <QCoreApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QImage>
#include <QResource>
#include <QDir>
#include <QFileInfo>
#include <cstdio>

int main(int argc, char** argv) {
    if (argc != 3) return 2;
    const QString resources=QString::fromLocal8Bit(argv[1]);
    QCoreApplication::setLibraryPaths({QString::fromLocal8Bit(argv[2])});
    QGuiApplication app(argc, argv);
    if (!QResource::registerResource(resources)) return 3;
    QIcon::setThemeSearchPaths({":/icons"});
    int checked=0, failed=0;
    for (const auto& theme : {QStringLiteral("black"), QStringLiteral("white")}) {
        QIcon::setThemeName(theme);
        const QDir directory(":/icons/"+theme+"/svg");
        for (const auto& file : directory.entryList({"*.svg"}, QDir::Files)) {
            const auto name=QFileInfo(file).completeBaseName();
            const auto image=QIcon::fromTheme(name).pixmap(32,32).toImage();
            bool painted=false;
            for (int y=0; y<image.height() && !painted; ++y)
                for (int x=0; x<image.width(); ++x)
                    if (qAlpha(image.pixel(x,y))>0) {painted=true;break;}
            ++checked;
            if (!painted) {std::fprintf(stderr,"Missing icon: %s/%s\n",qPrintable(theme),qPrintable(name));++failed;}
        }
    }
    std::printf("Icon resource rendering: %d checked, %d missing\n",checked,failed);
    return checked>0 && failed==0 ? 0 : 1;
}
