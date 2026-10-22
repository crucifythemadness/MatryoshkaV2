// LibraryModel: TMDB TV shows. A show is matched as a whole, so these work on
// all episode files of a show (SeriesGrouper) rather than on single files.
#include "librarymodel.h"

#include "seriesgrouper.h"
#include "titleparser.h"

#include <QSet>
#include <QUrl>

void LibraryModel::setTmdbShowCache(const TmdbShowCache *cache)
{
    m_tmdbShows = cache;
    rebuild(files()); // show names, episode titles and posters now come from TMDB
}

std::optional<TmdbShow> LibraryModel::tmdbShow(int tvId) const
{
    if (!m_tmdbShows || tvId <= 0)
        return std::nullopt;
    std::optional<TmdbShow> show = m_tmdbShows->show(tvId);
    if (show && TmdbShowCache::isExpired(*show)) // TMDB terms: never show data older than 6 months
        return std::nullopt;
    return show;
}

std::optional<TmdbShow> LibraryModel::showFor(const MediaFile &file) const
{
    return file.isEpisode() ? tmdbShow(file.tmdbShowId) : std::nullopt;
}

QString LibraryModel::showPosterUrl(int tvId) const
{
    if (!tmdbShow(tvId))
        return QString();
    const QString path = m_tmdbShows->posterFile(tvId);
    return path.isEmpty() ? QString() : QUrl::fromLocalFile(path).toString();
}

QString LibraryModel::showBackdropUrl(int tvId) const
{
    if (!tmdbShow(tvId))
        return QString();
    const QString path = m_tmdbShows->backdropFile(tvId);
    return path.isEmpty() ? QString() : QUrl::fromLocalFile(path).toString();
}

// One request per show that has neither a match nor a "not on TMDB" mark.
// Without includeChecked, shows whose files were all tried already are skipped
// (a newly scanned episode of such a show makes it a candidate again).
QList<TmdbShowMatchRequest> LibraryModel::tmdbShowCandidates(bool includeChecked) const
{
    QList<TmdbShowMatchRequest> requests;
    const auto groups = SeriesGrouper::group(rowCount(), [this](int row) -> const MediaFile & { return entry(row).file; });
    for (const SeriesGrouper::ShowGroup &g : groups) {
        TmdbShowMatchRequest r{{}, g.title, g.year, {}};
        bool manual = false;
        bool allChecked = true;
        QSet<int> seasons;
        for (const int row : g.rows) {
            const MediaFile &f = entry(row).file;
            manual = manual || f.tmdbManual;
            allChecked = allChecked && f.tmdbCheckedAt.isValid();
            seasons.insert(f.season);
            r.fileIds << f.id;
        }
        if (manual || g.title.isEmpty() || (!includeChecked && (g.tmdbShowId > 0 || allChecked)))
            continue;
        r.seasons = QList<int>(seasons.cbegin(), seasons.cend());
        requests.append(r);
    }
    return requests;
}

QHash<int, QList<int>> LibraryModel::tmdbShowSeasons(bool onlyMissing) const
{
    QHash<int, QSet<int>> inUse;
    for (const LibraryEntry &e : m_entries)
        if (e.file.isEpisode() && e.file.tmdbShowId > 0)
            inUse[e.file.tmdbShowId].insert(e.file.season);
    QHash<int, QList<int>> result;
    for (auto it = inUse.cbegin(); it != inUse.cend(); ++it) {
        const std::optional<TmdbShow> cached = m_tmdbShows ? m_tmdbShows->show(it.key()) : std::nullopt;
        bool missing = !cached;
        for (const int s : it.value())
            missing = missing || !cached->seasons.contains(s);
        if (!onlyMissing || missing)
            result.insert(it.key(), QList<int>(it.value().cbegin(), it.value().cend()));
    }
    return result;
}

QStringList LibraryModel::showFileIds(const QString &fileId) const
{
    const int row = m_rowById.value(fileId, -1);
    if (row < 0 || !entry(row).file.isEpisode())
        return row < 0 ? QStringList() : QStringList{fileId};
    const auto groups = SeriesGrouper::group(rowCount(), [this](int r) -> const MediaFile & { return entry(r).file; });
    for (const SeriesGrouper::ShowGroup &g : groups) {
        if (!g.rows.contains(row))
            continue;
        QStringList ids;
        for (const int r : g.rows)
            ids << entry(r).file.id;
        return ids;
    }
    return {fileId};
}

void LibraryModel::setTmdbShowMatch(const QStringList &fileIds, int tvId, bool manual)
{
    for (const QString &id : fileIds) {
        const int row = m_rowById.value(id, -1);
        if (row < 0)
            continue;
        MediaFile &f = m_entries[row].file;
        f.tmdbShowId = tvId;
        f.tmdbManual = manual;
        f.tmdbCheckedAt = QDateTime::currentDateTimeUtc();
        updateEntry(row);
    }
    changedFiles();
}

void LibraryModel::markTmdbShowChecked(const QStringList &fileIds)
{
    for (const QString &id : fileIds) {
        const int row = m_rowById.value(id, -1);
        if (row >= 0)
            m_entries[row].file.tmdbCheckedAt = QDateTime::currentDateTimeUtc();
    }
    scheduleSave();
}

void LibraryModel::refreshTmdbShow(int tvId)
{
    for (int row = 0; row < m_entries.size(); ++row)
        if (m_entries.at(row).file.isEpisode() && m_entries.at(row).file.tmdbShowId == tvId)
            updateEntry(row);
    ++m_revision;
    emit statsChanged();
}

// The parser guessed the wrong kind: pin the user's choice and start the TMDB
// match over (a movie match on an episode, or the reverse, is meaningless).
void LibraryModel::setMediaType(const QStringList &fileIds, const QString &mediaType)
{
    for (const QString &id : fileIds) {
        const int row = m_rowById.value(id, -1);
        if (row < 0)
            continue;
        MediaFile &f = m_entries[row].file;
        f.mediaType = mediaType;
        f.mediaTypeManual = true;
        TitleParser::applyTo(f);
        f.tmdbId = 0;
        f.tmdbShowId = 0;
        f.tmdbManual = false;
        f.tmdbCheckedAt = {};
    }
    rebuild(files());   // counts, the series wall and the movie wall all change
    scheduleSave();
}

void LibraryModel::changedFiles()
{
    ++m_revision;
    emit statsChanged();
    scheduleSave();
}
