#include "seriesmodel.h"

#include "libraryfilterproxy.h"
#include "seriesgrouper.h"

#include <QSet>

SeriesModel::SeriesModel(QObject *parent)
    : QAbstractListModel(parent)
{
    // Play/watched/online changes arrive as bursts of statsChanged: recompute once.
    m_refreshTimer.setSingleShot(true);
    m_refreshTimer.setInterval(0);
    connect(&m_refreshTimer, &QTimer::timeout, this, &SeriesModel::refresh);
}

int SeriesModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_shows.size());
}

QHash<int, QByteArray> SeriesModel::roleNames() const
{
    return {{KeyRole, "showKey"}, {TitleRole, "title"}, {YearRole, "year"}, {PosterRole, "posterUrl"},
            {OnlineRole, "online"}, {SeasonCountRole, "seasonCount"}, {EpisodeCountRole, "episodeCount"},
            {UnwatchedCountRole, "unwatchedCount"}, {NextLabelRole, "nextLabel"}, {AddedRole, "addedAt"},
            {LastPlayedRole, "lastPlayed"}};
}

QVariant SeriesModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_shows.size())
        return {};
    const Show &s = m_shows.at(index.row());
    switch (role) {
    case KeyRole: return s.key;
    case TitleRole: return s.title;
    case YearRole: return s.year;
    case PosterRole: return m_library->showPosterUrl(s.tmdbShowId);
    case OnlineRole: return s.online;
    case SeasonCountRole: return s.seasonCount;
    case EpisodeCountRole: return s.episodeCount;
    case UnwatchedCountRole: return s.unwatchedCount;
    case NextLabelRole: return s.nextRow >= 0 ? m_library->entry(s.nextRow).episodeLabel : QString();
    case AddedRole: return s.added.toLocalTime();
    case LastPlayedRole: return s.lastPlayed.toLocalTime();
    default: return {};
    }
}

void SeriesModel::setLibrary(LibraryModel *library)
{
    if (m_library == library)
        return;
    if (m_library)
        disconnect(m_library, nullptr, this, nullptr);
    m_library = library;
    if (m_library) {
        connect(m_library, &QAbstractItemModel::modelReset, this, &SeriesModel::rebuild);
        connect(m_library, &LibraryModel::statsChanged, &m_refreshTimer, qOverload<>(&QTimer::start));
    }
    rebuild();
    emit libraryChanged();
}

// ── Building ─────────────────────────────────────────────────────────────

QList<SeriesModel::Show> SeriesModel::compute() const
{
    QList<Show> shows;
    if (!m_library)
        return shows;
    const auto groups = SeriesGrouper::group(m_library->rowCount(),
                                             [this](int row) -> const MediaFile & { return m_library->entry(row).file; });
    shows.reserve(groups.size());
    for (const SeriesGrouper::ShowGroup &g : groups) {
        Show s;
        s.key = g.key;
        s.title = m_library->entry(g.rows.first()).displayTitle;   // TMDB name once matched
        s.year = g.year;
        s.tmdbShowId = g.tmdbShowId;
        s.rows = g.rows;
        summarise(s);
        shows.append(std::move(s));
    }
    return shows;
}

// Counts, online state, dates and the episode to continue with.
void SeriesModel::summarise(Show &s) const
{
    QSet<int> seasons;
    QHash<QString, bool> watchedByEpisode;   // several files of one episode count once
    QList<SeriesGrouper::EpisodeState> states;
    for (const int row : std::as_const(s.rows)) {
        const MediaFile &f = m_library->entry(row).file;
        const bool watched = f.playCount > 0;
        const bool online = m_library->isOnline(row);
        seasons.insert(f.season);
        const QString key = f.episode > 0 ? QStringLiteral("%1-%2").arg(f.season).arg(f.episode) : f.id;
        watchedByEpisode[key] = watchedByEpisode.value(key) || watched;
        states.append({f.season, f.episode, watched, online});
        s.online = s.online || online;
        if (!s.added.isValid() || f.addedAt > s.added)
            s.added = f.addedAt;
        if (f.lastPlayedAt.isValid() && (!s.lastPlayed.isValid() || f.lastPlayedAt > s.lastPlayed))
            s.lastPlayed = f.lastPlayedAt;
    }
    s.seasonCount = int(seasons.size());
    s.episodeCount = int(watchedByEpisode.size());
    s.unwatchedCount = int(std::count(watchedByEpisode.cbegin(), watchedByEpisode.cend(), false));
    const int next = SeriesGrouper::nextUp(states);
    s.nextRow = next >= 0 ? s.rows.at(next) : -1;
}

void SeriesModel::rebuild()
{
    m_refreshTimer.stop();
    beginResetModel();
    m_shows = compute();
    endResetModel();
    ++m_revision;
    emit revisionChanged();
}

void SeriesModel::refresh()
{
    QList<Show> shows = compute();
    bool sameShows = shows.size() == m_shows.size();
    for (int i = 0; sameShows && i < shows.size(); ++i)
        sameShows = shows.at(i).key == m_shows.at(i).key;
    if (!sameShows) {
        beginResetModel();
        m_shows = std::move(shows);
        endResetModel();
    } else {
        m_shows = std::move(shows);
        if (!m_shows.isEmpty())
            emit dataChanged(index(0), index(int(m_shows.size()) - 1));
    }
    ++m_revision;
    emit revisionChanged();
}

// ── QML API ──────────────────────────────────────────────────────────────

QVariantMap SeriesModel::episodeMap(int row) const
{
    const LibraryEntry &e = m_library->entry(row);
    const std::optional<TmdbShow> show = m_library->tmdbShow(e.file.tmdbShowId);
    const TmdbEpisode *ep = show ? show->episode(e.file.season, e.file.episode) : nullptr;
    return {{"fileId", e.file.id}, {"label", e.episodeLabel}, {"title", e.episodeTitle},
            {"overview", ep ? ep->overview : QString()}, {"fileName", e.file.fileName()},
            {"season", e.file.season}, {"episode", e.file.episode},
            {"durationMs", double(e.file.durationMs)}, {"watched", e.file.playCount > 0},
            {"online", m_library->isOnline(row)}, {"resolution", e.resolution},
            {"resumeMs", double(e.file.resumeMs)},
            {"progress", e.file.durationMs > 0 ? qBound(0.0, double(e.file.resumeMs) / double(e.file.durationMs), 1.0) : 0.0}};
}

QVariantList SeriesModel::seasonList(const Show &s) const
{
    QVariantList seasons;
    QVariantList episodes;
    QStringList fileIds;
    bool watchedAll = true;
    for (int i = 0; i < s.rows.size(); ++i) {
        const int row = s.rows.at(i);
        const MediaFile &f = m_library->entry(row).file;
        episodes.append(episodeMap(row));
        fileIds.append(f.id);
        watchedAll = watchedAll && f.playCount > 0;
        const bool last = i + 1 == s.rows.size() || m_library->entry(s.rows.at(i + 1)).file.season != f.season;
        if (!last)
            continue;
        seasons.append(QVariantMap{{"number", f.season},
                                   {"label", f.season == 0 ? tr("Specials") : tr("Season %1").arg(f.season)},
                                   {"fileIds", fileIds}, {"watchedAll", watchedAll}, {"episodes", episodes}});
        episodes.clear();
        fileIds.clear();
        watchedAll = true;
    }
    return seasons;
}

QVariantMap SeriesModel::details(const QString &key) const
{
    for (const Show &s : m_shows) {
        if (s.key != key)
            continue;
        const std::optional<TmdbShow> tmdb = m_library->tmdbShow(s.tmdbShowId);
        return {{"key", s.key}, {"title", s.title}, {"year", tmdb && tmdb->year() > 0 ? tmdb->year() : s.year},
                {"posterUrl", m_library->showPosterUrl(s.tmdbShowId)},
                {"backdropUrl", m_library->showBackdropUrl(s.tmdbShowId)},
                {"overview", tmdb ? tmdb->overview : QString()}, {"genres", tmdb ? tmdb->genres : QStringList()},
                {"rating", tmdb ? tmdb->voteAverage : 0.0},
                {"seasonCount", s.seasonCount}, {"episodeCount", s.episodeCount},
                {"unwatchedCount", s.unwatchedCount}, {"seasons", seasonList(s)},
                {"next", s.nextRow >= 0 ? episodeMap(s.nextRow) : QVariantMap()}};
    }
    return {};
}

QStringList SeriesModel::initials(bool onlineOnly) const
{
    QSet<QString> set;
    for (const Show &s : m_shows)
        if (!onlineOnly || s.online)
            set.insert(LibraryFilterProxy::initialOf(s.title));
    return QStringList(set.cbegin(), set.cend());
}

QString SeriesModel::keyOfFile(const QString &fileId) const
{
    for (const Show &s : m_shows)
        for (const int row : s.rows)
            if (m_library->entry(row).file.id == fileId)
                return s.key;
    return {};
}
