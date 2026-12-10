#include "CoverCatalog.hpp"

#include <QFile>
#include <QHash>
#include <QRegularExpression>
#include <QStringList>

namespace
{
QString titleKey(QString name)
{
    static const QRegularExpression tags(R"(\s*[\[(].*$)");
    static const QRegularExpression suffixArticle(R"(,\s*(The|A|An)$)", QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression prefixArticle(R"(^(The|An|A|N64)\s+)", QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression punctuation("[^a-z0-9]");
    return name.remove(tags).trimmed().remove(suffixArticle).remove(prefixArticle)
        .normalized(QString::NormalizationForm_KD).toLower().remove(punctuation);
}

QStringList regions(char country)
{
    switch (country)
    {
        case 'E': case 'N': return {"USA", "Canada"};
        case 'J': return {"Japan"};
        case 'D': return {"Germany", "Europe"};
        case 'F': return {"France", "Europe"};
        case 'H': return {"Netherlands", "Europe"};
        case 'I': return {"Italy", "Europe"};
        case 'S': return {"Spain", "Europe"};
        case 'U': return {"Australia", "Europe"};
        case 'P': case 'X': case 'Y': case 'Z': case 'W': return {"Europe", "Australia"};
        case 'B': return {"Brazil"};
        case 'C': return {"China"};
        case 'K': return {"Korea"};
        default: return {"USA"};
    }
}

const QHash<QString, QStringList>& catalog()
{
    static const auto index = [] {
        QHash<QString, QStringList> result;
        QFile file(":/Resource/N64-Cover-Index.txt");
        if (!file.open(QIODevice::ReadOnly)) return result;
        static const QRegularExpression nonRetail(
            R"(\((Beta|Proto|Demo|Pirate|Sample|Debug|Aftermarket)\b)", QRegularExpression::CaseInsensitiveOption);
        while (!file.atEnd())
        {
            const QString name = QString::fromUtf8(file.readLine()).trimmed();
            if (name.endsWith(".png") && !name.startsWith('#') && !name.contains(nonRetail))
                result[titleKey(name.chopped(4))].append(name);
        }
        return result;
    }();
    return index;
}
}

QUrl CoverCatalog::Find(const QString& title, char country)
{
    static const QHash<QString, QString> aliases = {
        {"worldisnotenough", "007theworldisnotenough"},
        {"commandandconquer3d", "commandconquer"},
        {"disneysdonaldduckgoinquackers", "donaldduckgoinquackers"},
        {"disneystarzan", "tarzan"},
        {"elmosletteradventure", "sesamestreetelmosletteradventure"},
        {"elmosnumberjourney", "sesamestreetelmosnumberjourney"},
        {"f1worldgrandprix2", "f1worldgrandprixii"},
        {"fightersdestiny2", "fighterdestiny2"},
        {"internationaltrackandfield2000", "internationaltrackfield2000"},
        {"kobebryantsnbacourtside", "kobebryantinnbacourtside"},
        {"madden2000", "maddennfl2000"},
        {"naganoolympichockey98", "naganowinterolympics98"},
        {"olympichockeynagano98", "naganowinterolympics98"},
        {"007goldeneye", "goldeneye007"},
        {"quake2", "quakeii"},
        {"quake64", "quake"},
        {"starwarsepisode1racer", "starwarsepisodeiracer"},
        {"superbowling64", "superbowling"},
        {"legendofzeldaocarinaoftimemasterquest", "legendofzeldatheocarinaoftimemasterquest"},
        {"toystory2", "toystory2buzzlightyeartotherescue"},
        {"transformersbeastwarstransmetal", "transformersbeastwarstransmetals"},
        {"waverace64", "waverace64kawasakijetski"},
        {"xenawarriorprincesstalismanoffate", "xenawarriorprincessthetalismanoffate"},
    };

    const QString key = titleKey(title);
    if (key == "nflquarterbackclub2001" || key == "nflqbclub2001")
        return QUrl("https://cdn.thegamesdb.net/images/original/boxart/front/1168-1.jpg");

    const auto& entries = catalog();
    const auto match = entries.constFind(aliases.value(key, key));
    if (match == entries.cend()) return {};

    const auto preferred = regions(country);
    QString best;
    int bestRank = -1;
    for (const QString& name : *match)
    {
        const QString edition = name.section('(', 1, 1).section(')', 0, 0);
        int rank = edition.contains("USA") ? 1 : 0;
        for (qsizetype i = 0; i < preferred.size(); ++i)
        {
            if (edition.contains(preferred[i]))
            {
                rank = 10 - int(i);
                break;
            }
        }
        if (rank > bestRank || (rank == bestRank && name.size() < best.size()))
        {
            best = name;
            bestRank = rank;
        }
    }

    QUrl url("https://raw.githubusercontent.com/libretro-thumbnails/Nintendo_-_Nintendo_64/master/Named_Boxarts/");
    url.setPath(url.path() + best);
    return url;
}
