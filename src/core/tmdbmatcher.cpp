#include "tmdbmatcher.h"

#include <QJsonObject>
#include <QList>
#include <algorithm>

QList<TmdbSearchResult> TmdbSearchResult::fromSearchJson(const QJsonArray &results)
{
    QList<TmdbSearchResult> list;
    for (const QJsonValue &v : results) {
        const QJsonObject o = v.toObject();
        // TV results (search/tv) name the same things differently.
        const bool tv = !o.contains(QLatin1String("title")) && o.contains(QLatin1String("name"));
        list.append({o.value("id").toInt(), o.value(tv ? "name" : "title").toString(),
                     o.value(tv ? "original_name" : "original_title").toString(),
                     o.value(tv ? "first_air_date" : "release_date").toString(), o.value("overview").toString(),
                     o.value("poster_path").toString(), o.value("popularity").toDouble()});
    }
    return list;
}

namespace TmdbMatcher {

namespace {
constexpr double kMinSimilarity = 0.8;

int levenshtein(const QString &a, const QString &b)
{
    QList<int> prev(b.size() + 1), cur(b.size() + 1);
    for (int j = 0; j <= b.size(); ++j)
        prev[j] = j;
    for (int i = 1; i <= a.size(); ++i) {
        cur[0] = i;
        for (int j = 1; j <= b.size(); ++j) {
            const int cost = a.at(i - 1) == b.at(j - 1) ? 0 : 1;
            cur[j] = std::min({prev[j] + 1, cur[j - 1] + 1, prev[j - 1] + cost});
        }
        std::swap(prev, cur);
    }
    return prev[b.size()];
}
} // namespace

QString normalize(const QString &title)
{
    QString s = title.toLower();
    s.replace(QStringLiteral("ä"), QStringLiteral("ae"));
    s.replace(QStringLiteral("ö"), QStringLiteral("oe"));
    s.replace(QStringLiteral("ü"), QStringLiteral("ue"));
    s.replace(QStringLiteral("ß"), QStringLiteral("ss"));
    s.replace(QLatin1Char('&'), QStringLiteral(" and "));
    QString out;
    for (const QChar c : s.normalized(QString::NormalizationForm_D)) {
        if (c.category() == QChar::Mark_NonSpacing)
            continue; // accents: "é" -> "e"
        out += c.isLetterOrNumber() ? c : QChar(u' ');
    }
    return out.simplified();
}

double similarity(const QString &a, const QString &b)
{
    const QString na = normalize(a);
    const QString nb = normalize(b);
    if (na.isEmpty() || nb.isEmpty())
        return 0;
    if (na == nb)
        return 1;
    return 1.0 - double(levenshtein(na, nb)) / double(std::max(na.size(), nb.size()));
}

double score(const TmdbSearchResult &c, const QString &title, int year)
{
    const double sim = std::max(similarity(title, c.title), similarity(title, c.originalTitle));
    const int dy = (year > 0 && c.year() > 0) ? std::abs(c.year() - year) : -1;
    // A known year must fit (±1: festival vs. cinema release); otherwise a
    // remake with the same title would be picked.
    const bool yearOk = dy == -1 || dy <= 1;
    if (sim < kMinSimilarity || !yearOk)
        return 0;
    double yearBonus = 0;
    if (dy == 0)
        yearBonus = 0.2;
    else if (dy == 1)
        yearBonus = 0.1;
    return std::min(1.0, sim * 0.8 + yearBonus);
}

int bestMatch(const QList<TmdbSearchResult> &candidates, const QString &title, int year)
{
    int best = -1;
    double bestScore = 0;
    for (int i = 0; i < candidates.size(); ++i) {
        const double s = score(candidates.at(i), title, year);
        // Ties: TMDB orders by relevance, so the earlier candidate wins.
        if (s > bestScore + 1e-9) {
            bestScore = s;
            best = i;
        }
    }
    return best;
}

} // namespace TmdbMatcher
