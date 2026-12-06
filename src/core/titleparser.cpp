#include "titleparser.h"

#include "mediafile.h"

#include <QList>
#include <QRegularExpression>
#include <QStringList>

namespace TitleParser {

namespace {

// Release tags that end the title part of a scene-style file name.
const QStringList &releaseTags()
{
    static const QStringList tags{
        "2160p", "1080p", "1080i", "720p", "576p", "480p", "4k", "uhd", "x264", "x265", "h264",
        "h265", "h.264", "h.265", "hevc", "avc", "av1", "bluray", "blu-ray", "bdrip", "brrip",
        "remux", "web", "webrip", "web-dl", "webdl", "hdtv", "dvdrip", "hdr", "hdr10", "dv",
        "german", "english", "dl", "multi", "dubbed", "ac3", "dts", "aac", "eac3", "atmos",
        "proper", "repack", "extended", "uncut", "unrated", "remastered", "internal"};
    return tags;
}

QString cleanSpaces(QString s)
{
    s.replace(QLatin1Char('.'), QLatin1Char(' '));
    s.replace(QLatin1Char('_'), QLatin1Char(' '));
    return s.simplified();
}

bool isYear(const QString &word, int *year)
{
    static const QRegularExpression re(QStringLiteral("^\\(?((?:19|20)\\d{2})\\)?$"));
    const auto m = re.match(word);
    if (!m.hasMatch())
        return false;
    *year = m.captured(1).toInt();
    return true;
}

} // namespace

ParsedTitle fromFolder(const QString &folderName)
{
    static const QRegularExpression re(QStringLiteral("^(.+?)\\s*\\(((?:19|20)\\d{2})\\)"));
    const auto m = re.match(folderName.trimmed());
    if (!m.hasMatch())
        return {};
    return {cleanSpaces(m.captured(1)), m.captured(2).toInt()};
}

ParsedTitle fromFileName(const QString &fileName)
{
    QString base = fileName;
    const int dot = base.lastIndexOf(QLatin1Char('.'));
    if (dot > 0)
        base.truncate(dot);
    const QStringList words = cleanSpaces(base).split(QLatin1Char(' '), Qt::SkipEmptyParts);

    ParsedTitle result;
    QStringList titleWords;
    for (int i = 0; i < words.size(); ++i) {
        int year = 0;
        if (i > 0 && isYear(words.at(i), &year)) {
            result.year = year;
            break;
        }
        if (i > 0 && releaseTags().contains(words.at(i).toLower()))
            break;
        titleWords.append(words.at(i));
    }
    result.title = titleWords.join(QLatin1Char(' '));
    if (result.title.endsWith(QLatin1Char('-')))
        result.title.chop(1);
    result.title = result.title.trimmed();
    if (result.title.isEmpty())
        result.title = base;
    return result;
}

ParsedTitle parse(const QString &folderName, const QString &fileName)
{
    const ParsedTitle folder = fromFolder(folderName);
    if (!folder.title.isEmpty())
        return folder;
    return fromFileName(fileName);
}

// ── Episodes ─────────────────────────────────────────────────────────────

namespace {

QString baseName(const QString &fileName)
{
    const int dot = fileName.lastIndexOf(QLatin1Char('.'));
    return dot > 0 ? fileName.left(dot) : fileName;
}

QString trimDashes(QString s)
{
    while (s.startsWith(QLatin1Char('-')) || s.endsWith(QLatin1Char('-'))) {
        s = s.startsWith(QLatin1Char('-')) ? s.mid(1) : s.chopped(1);
        s = s.trimmed();
    }
    return s;
}

// The episode title follows the marker and ends at the first release tag,
// resolution ("1920x1080") or year.
QString titleFrom(const QString &rest)
{
    static const QRegularExpression resolution(QStringLiteral("^\\d{3,4}x\\d{3,4}$"));
    const QStringList words = cleanSpaces(rest).split(QLatin1Char(' '), Qt::SkipEmptyParts);
    QStringList titleWords;
    for (const QString &w : words) {
        int year = 0;
        if (isYear(w, &year) || releaseTags().contains(w.toLower()) || resolution.match(w).hasMatch())
            break;
        titleWords.append(w);
    }
    return trimDashes(titleWords.join(QLatin1Char(' ')));
}

// "Show (2019)" or a plain/scene name; a trailing year word becomes the show year.
ParsedTitle showFrom(const QString &text)
{
    const ParsedTitle folder = fromFolder(text);
    if (!folder.title.isEmpty())
        return folder;
    QStringList words = trimDashes(cleanSpaces(text)).split(QLatin1Char(' '), Qt::SkipEmptyParts);
    ParsedTitle t;
    if (words.size() > 1 && isYear(words.last(), &t.year))
        words.removeLast();
    t.title = trimDashes(words.join(QLatin1Char(' ')));
    return t;
}

struct Marker
{
    int start = -1;          // where the show part of the file name ends
    int end = -1;            // where the episode title starts
    int season = 0;
    int episode = 0;
    int episodeEnd = 0;
};

// "S01E02", "s1e2", "S01.E02", "S01E01E02", "S01E01-E02", "S01E01-02" or "1x02".
// Separators around the marker keep "1920x1080" and "x264" out.
std::optional<Marker> findMarker(const QString &base)
{
    static const QRegularExpression sxe(
        QStringLiteral("(?:^|[\\s._\\-\\[(])s(\\d{1,2})[\\s._-]?e(\\d{1,3})"
                       "(?:[._-]?e(\\d{1,3})|-(\\d{1,3}))?(?=$|[\\s._\\-\\])])"),
        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression nxn(
        QStringLiteral("(?:^|[\\s._\\-\\[(])(\\d{1,2})x(\\d{2,3})(?=$|[\\s._\\-\\])])"),
        QRegularExpression::CaseInsensitiveOption);
    auto m = sxe.match(base);
    if (!m.hasMatch())
        m = nxn.match(base);
    if (!m.hasMatch())
        return std::nullopt;
    Marker marker;
    marker.start = m.capturedStart(0);
    marker.end = m.capturedEnd(0);
    marker.season = m.captured(1).toInt();
    marker.episode = m.captured(2).toInt();
    const QString end = m.captured(3).isEmpty() ? m.captured(4) : m.captured(3);
    marker.episodeEnd = end.toInt() > marker.episode ? end.toInt() : 0;
    return marker;
}

// Inside a season folder a bare number is enough: "E05", "Ep 05", "Folge 05",
// "05 - Title" or "Title - 05".
void episodeInSeasonFolder(const QString &base, ParsedEpisode *p)
{
    static const QList<QRegularExpression> patterns{
        QRegularExpression(QStringLiteral("(?:^|[\\s._-])(?:e|ep|episode|folge)[\\s._-]*(\\d{1,3})(?=$|[\\s._-])"),
                           QRegularExpression::CaseInsensitiveOption),
        QRegularExpression(QStringLiteral("^(\\d{1,3})(?=[\\s._-])")),
        QRegularExpression(QStringLiteral("\\s-\\s(\\d{1,3})(?=$|[\\s._])"))};
    for (const QRegularExpression &re : patterns) {
        const auto m = re.match(base);
        if (!m.hasMatch())
            continue;
        p->episode = m.captured(1).toInt();
        p->episodeTitle = titleFrom(base.mid(m.capturedEnd(0)));
        return;
    }
    p->episodeTitle = titleFrom(base);
}

} // namespace

int seasonFromFolder(const QString &folderName)
{
    static const QRegularExpression season(
        QStringLiteral("^(?:season|staffel|saison|series|serie)[\\s._-]*(\\d{1,3})$"),
        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression specials(QStringLiteral("^specials?$"),
                                             QRegularExpression::CaseInsensitiveOption);
    const QString name = folderName.trimmed();
    const auto m = season.match(name);
    if (m.hasMatch())
        return m.captured(1).toInt();
    return specials.match(name).hasMatch() ? 0 : -1;
}

std::optional<ParsedEpisode> parseEpisode(const QString &grandParentFolder, const QString &folderName,
                                          const QString &fileName)
{
    const QString base = baseName(fileName);
    const int folderSeason = seasonFromFolder(folderName);
    const std::optional<Marker> marker = findMarker(base);
    if (folderSeason < 0 && !marker)
        return std::nullopt;

    ParsedEpisode p;
    if (marker) {
        p.season = marker->season;
        p.episode = marker->episode;
        p.episodeEnd = marker->episodeEnd;
        p.episodeTitle = titleFrom(base.mid(marker->end));
    } else {
        p.season = folderSeason;
        episodeInSeasonFolder(base, &p);
    }

    // A release folder per episode ("Show.S01E02.Title.1080p-GRP") often holds a
    // file with a scene name ("grp-show.s01e02-1080p.mkv"); the folder's name
    // is the readable one, so it wins over the file name.
    std::optional<Marker> folderMarker;
    if (marker && folderSeason < 0) {
        folderMarker = findMarker(folderName);
        if (folderMarker && (folderMarker->season != p.season || folderMarker->episode != p.episode))
            folderMarker.reset();
    }
    if (folderMarker) {
        const QString folderTitle = titleFrom(folderName.mid(folderMarker->end));
        if (!folderTitle.isEmpty())
            p.episodeTitle = folderTitle;
    }

    // Show name: the folder above "Season 01" or above an episode's release
    // folder, a "Show (Year)" folder, the release folder or the file name
    // before the marker, or else the parent folder ("Show/S01E02.mkv").
    QStringList candidates;
    if (folderSeason >= 0)
        candidates << grandParentFolder;
    else if (!fromFolder(folderName).title.isEmpty())
        candidates << folderName;
    if (folderMarker) {
        if (!fromFolder(grandParentFolder).title.isEmpty())
            candidates << grandParentFolder;
        candidates << folderName.left(folderMarker->start);
    }
    if (marker)
        candidates << base.left(marker->start);
    if (folderSeason < 0)
        candidates << folderName;
    for (const QString &c : std::as_const(candidates)) {
        const ParsedTitle show = showFrom(c);
        if (!show.title.isEmpty()) {
            p.show = show.title;
            p.showYear = show.year;
            break;
        }
    }
    return p;
}

void applyTo(MediaFile &f)
{
    const std::optional<ParsedEpisode> ep = parseEpisode(f.grandParentFolderName(), f.folderName(), f.fileName());
    const bool isEpisode = f.mediaTypeManual ? f.isEpisode() : ep.has_value();
    if (!isEpisode) {
        const ParsedTitle t = parse(f.folderName(), f.fileName());
        f.mediaType = QStringLiteral("movie");
        f.title = t.title;
        f.year = t.year;
        f.showTitle.clear();
        f.showYear = f.season = f.episode = f.episodeEnd = 0;
        f.episodeTitle.clear();
        return;
    }
    f.mediaType = QStringLiteral("episode");
    if (ep) {
        f.showTitle = ep->show;
        f.showYear = ep->showYear;
        f.season = ep->season;
        f.episode = ep->episode;
        f.episodeEnd = ep->episodeEnd;
        f.episodeTitle = ep->episodeTitle;
    }
    if (f.showTitle.isEmpty()) {   // forced episode without any marker
        const ParsedTitle t = parse(f.folderName(), f.fileName());
        f.showTitle = t.title;
        f.showYear = t.year;
    }
    f.title = f.showTitle;
    f.year = f.showYear;
}

} // namespace TitleParser
