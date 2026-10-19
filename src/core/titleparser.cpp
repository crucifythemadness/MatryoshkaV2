#include "titleparser.h"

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

} // namespace TitleParser
