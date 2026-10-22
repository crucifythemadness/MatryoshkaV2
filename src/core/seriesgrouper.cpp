#include "seriesgrouper.h"

#include "tmdbmatcher.h"

#include <QHash>
#include <QSet>

#include <algorithm>

namespace SeriesGrouper {

namespace {

int seasonOrder(int season)
{
    return season == 0 ? 100000 : season;   // Specials after all seasons
}

// Year to group by: a yearless episode joins the only year known for its title.
QHash<QString, int> soleYearByTitle(int count, const FileAt &fileAt)
{
    QHash<QString, QSet<int>> years;
    for (int i = 0; i < count; ++i) {
        const MediaFile &f = fileAt(i);
        if (f.isEpisode() && f.showYear > 0)
            years[TmdbMatcher::normalize(f.showTitle)].insert(f.showYear);
    }
    QHash<QString, int> sole;
    for (auto it = years.cbegin(); it != years.cend(); ++it)
        if (it.value().size() == 1)
            sole.insert(it.key(), *it.value().cbegin());
    return sole;
}

bool watchedAt(const QList<EpisodeState> &s, int i)
{
    if (s.at(i).episode <= 0)
        return s.at(i).watched;
    for (const EpisodeState &e : s)
        if (e.season == s.at(i).season && e.episode == s.at(i).episode && e.watched)
            return true;
    return false;
}

int firstUnwatched(const QList<EpisodeState> &s, int from)
{
    for (int i = qMax(0, from); i < s.size(); ++i)
        if (s.at(i).season > 0 && s.at(i).online && !watchedAt(s, i))
            return i;
    return -1;
}

} // namespace

QString titleKey(const QString &title, int year)
{
    return TmdbMatcher::normalize(title) + QLatin1Char('|') + QString::number(year);
}

QList<ShowGroup> group(int count, const FileAt &fileAt)
{
    const QHash<QString, int> soleYear = soleYearByTitle(count, fileAt);
    QHash<QString, int> indexByKey;
    QList<ShowGroup> groups;
    for (int i = 0; i < count; ++i) {
        const MediaFile &f = fileAt(i);
        if (!f.isEpisode())
            continue;
        const int year = f.showYear > 0 ? f.showYear : soleYear.value(TmdbMatcher::normalize(f.showTitle));
        const QString key = f.tmdbShowId > 0 ? QStringLiteral("tv:%1").arg(f.tmdbShowId)
                                             : QStringLiteral("s:") + titleKey(f.showTitle, year);
        auto it = indexByKey.constFind(key);
        if (it == indexByKey.cend()) {
            it = indexByKey.insert(key, int(groups.size()));
            groups.append({key, f.showTitle, year, f.tmdbShowId, {}});
        }
        groups[it.value()].rows.append(i);
    }
    for (ShowGroup &g : groups)
        std::stable_sort(g.rows.begin(), g.rows.end(),
                         [&](int a, int b) { return lessEpisode(fileAt(a), fileAt(b)); });
    return groups;
}

bool lessEpisode(const MediaFile &a, const MediaFile &b)
{
    if (a.season != b.season)
        return seasonOrder(a.season) < seasonOrder(b.season);
    if (a.episode != b.episode)
        return a.episode < b.episode;
    return a.fileName().compare(b.fileName(), Qt::CaseInsensitive) < 0;
}

int propagateShowIds(QList<MediaFile> &files)
{
    QHash<QString, int> idByTitle;
    for (const MediaFile &f : std::as_const(files))
        if (f.isEpisode() && f.tmdbShowId > 0)
            idByTitle.insert(titleKey(f.showTitle, f.showYear), f.tmdbShowId);
    int changed = 0;
    for (MediaFile &f : files) {
        if (!f.isEpisode() || f.tmdbShowId > 0 || f.tmdbManual)
            continue;
        const int id = idByTitle.value(titleKey(f.showTitle, f.showYear));
        if (id > 0) {
            f.tmdbShowId = id;
            ++changed;
        }
    }
    return changed;
}

int nextUp(const QList<EpisodeState> &sorted)
{
    int lastWatched = -1;
    for (int i = 0; i < sorted.size(); ++i)
        if (sorted.at(i).season > 0 && sorted.at(i).watched)
            lastWatched = i;
    const int next = firstUnwatched(sorted, lastWatched + 1);
    return next >= 0 ? next : firstUnwatched(sorted, 0);
}

} // namespace SeriesGrouper
