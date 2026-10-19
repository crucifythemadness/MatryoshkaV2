#include "searchquery.h"

#include "languages.h"

#include <QHash>
#include <QRegularExpression>

namespace {

// search word -> canonical badge label (BadgeClassifier)
const QHash<QString, QString> &resolutionAliases()
{
    static const QHash<QString, QString> map{
        {"4k", "4K"}, {"2160p", "4K"}, {"uhd", "4K"}, {"1080p", "1080p"}, {"fullhd", "1080p"},
        {"720p", "720p"}, {"sd", "SD"}};
    return map;
}

const QHash<QString, QString> &codecAliases()
{
    static const QHash<QString, QString> map{
        {"hevc", "HEVC"}, {"h265", "HEVC"}, {"h.265", "HEVC"}, {"x265", "HEVC"},
        {"h264", "H.264"}, {"h.264", "H.264"}, {"avc", "H.264"}, {"x264", "H.264"},
        {"av1", "AV1"}, {"vp9", "VP9"}, {"mpeg2", "MPEG-2"}, {"vc1", "VC-1"}};
    return map;
}

// "ger" / "de" -> "de"; a partial name ("germ") is kept for prefix matching.
QString languageTerm(const QString &raw)
{
    const QString code = Languages::normalize(raw);
    return code.isEmpty() ? raw : code;
}

bool languageMatches(const QStringList &languages, const QString &wanted)
{
    for (const QString &lang : languages) {
        if (lang == wanted)
            return true;
        if (Languages::displayName(lang).startsWith(wanted, Qt::CaseInsensitive))
            return true;
    }
    return false;
}

} // namespace

SearchQuery::SearchQuery(const QString &text)
{
    for (const QString &token : tokenize(text))
        m_terms.append(classify(token));
}

QStringList SearchQuery::tokenize(const QString &text)
{
    static const QRegularExpression re(QStringLiteral("\"([^\"]*)\"|(\\S+)"));
    QStringList tokens;
    auto it = re.globalMatch(text);
    while (it.hasNext()) {
        const auto m = it.next();
        const QString quoted = m.captured(1);
        // Quoted text is marked with a leading '"' so classify() keeps it literal.
        tokens.append(m.capturedStart(1) >= 0 ? QLatin1Char('"') + quoted.toLower() : m.captured(2).toLower());
    }
    return tokens;
}

SearchQuery::Term SearchQuery::classify(const QString &token)
{
    if (token.startsWith(QLatin1Char('"')))
        return {Kind::Text, token.mid(1)};
    if (resolutionAliases().contains(token))
        return {Kind::Resolution, resolutionAliases().value(token)};
    if (codecAliases().contains(token))
        return {Kind::Codec, codecAliases().value(token)};
    if (token == QLatin1String("hdr"))
        return {Kind::Hdr, {}};
    if (token == QLatin1String("dv"))
        return {Kind::DolbyVision, {}};
    if (token == QLatin1String("online"))
        return {Kind::Online, {}};
    if (token == QLatin1String("offline"))
        return {Kind::Offline, {}};
    if (token == QLatin1String("dup") || token == QLatin1String("duplicates"))
        return {Kind::Duplicate, {}};
    if (token.startsWith(QLatin1String("audio:")) && token.size() > 6)
        return {Kind::Audio, languageTerm(token.mid(6))};
    if (token.startsWith(QLatin1String("sub:")) && token.size() > 4)
        return {Kind::Subtitle, languageTerm(token.mid(4))};
    static const QRegularExpression yearRe(QStringLiteral("^(?:year:)?((?:19|20)\\d{2})$"));
    const auto m = yearRe.match(token);
    if (m.hasMatch())
        return {Kind::Year, {}, m.captured(1).toInt()};
    return {Kind::Text, token};
}

bool SearchQuery::matches(const LibraryEntry &entry, bool online) const
{
    for (const Term &term : m_terms)
        if (!termMatches(term, entry, online))
            return false;
    return true;
}

bool SearchQuery::termMatches(const Term &term, const LibraryEntry &e, bool online) const
{
    switch (term.kind) {
    case Kind::Text: return e.searchKey.contains(term.value);
    case Kind::Resolution: return e.resolution == term.value;
    case Kind::Codec: return e.codec == term.value;
    case Kind::Hdr: return !e.hdr.isEmpty();
    case Kind::DolbyVision: return e.hdr == QLatin1String("DV");
    case Kind::Audio: return languageMatches(e.audioLanguages, term.value);
    case Kind::Subtitle: return languageMatches(e.subtitleLanguages, term.value);
    case Kind::Online: return online;
    case Kind::Offline: return !online;
    case Kind::Duplicate: return e.duplicateGroup > 0;
    case Kind::Year: return e.displayYear == term.year;
    }
    return true;
}
