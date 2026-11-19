// LibraryModel::details(): everything the details pane shows for one file,
// as plain QVariantMaps/Lists for QML.
#include "librarymodel.h"

#include "badgeclassifier.h"
#include "languages.h"

#include <QDir>

namespace {

QVariantMap videoMap(const VideoInfo &v)
{
    return {{"width", v.width}, {"height", v.height}, {"format", v.format},
            {"profile", v.profile}, {"hdrFormat", v.hdrFormat}, {"scanType", v.scanType},
            {"bitDepth", v.bitDepth}, {"frameRate", v.frameRate},
            {"aspect", v.displayAspect}, {"bitRate", double(v.bitRate)}};
}

QVariantList audioList(const QList<AudioTrack> &tracks)
{
    QVariantList list;
    for (const AudioTrack &a : tracks)
        list.append(QVariantMap{{"language", a.language}, {"languageName", Languages::displayName(a.language)},
                                {"format", a.format}, {"title", a.title},
                                {"channels", BadgeClassifier::channelLayout(a.channels)},
                                {"bitRate", double(a.bitRate)}, {"isDefault", a.isDefault},
                                {"forced", a.forced}});
    return list;
}

QVariantList subtitleList(const QList<SubtitleTrack> &tracks)
{
    QVariantList list;
    for (const SubtitleTrack &s : tracks)
        list.append(QVariantMap{{"language", s.language}, {"languageName", Languages::displayName(s.language)},
                                {"format", s.format}, {"title", s.title},
                                {"isDefault", s.isDefault}, {"forced", s.forced}});
    return list;
}

} // namespace

QVariantList LibraryModel::duplicatesOf(const LibraryEntry &e) const
{
    QVariantList list;
    if (e.duplicateGroup == 0)
        return list;
    for (int i = 0; i < m_entries.size(); ++i) {
        const LibraryEntry &other = m_entries.at(i);
        if (other.duplicateGroup != e.duplicateGroup || other.file.id == e.file.id)
            continue;
        list.append(QVariantMap{{"id", other.file.id}, {"title", other.displayTitle},
                                {"path", QDir::toNativeSeparators(absolutePath(other.file))},
                                {"volumeName", volumeName(other.file.volumeId)},
                                {"online", m_online.value(i)}});
    }
    return list;
}

QVariantMap LibraryModel::details(const QString &id) const
{
    const int row = m_rowById.value(id, -1);
    if (row < 0)
        return {};
    const LibraryEntry &e = m_entries.at(row);
    const MediaFile &f = e.file;
    // Folder path relative to the drive, as shown for offline files
    // ("on 'Black WD 4TB' (offline) in /Films/2023/").
    const QString folder = QLatin1Char('/') + f.relativePath.section(QLatin1Char('/'), 0, -2);
    QVariantMap map{{"id", f.id}, {"title", e.displayTitle}, {"year", e.displayYear}, {"fileName", f.fileName()},
            {"path", QDir::toNativeSeparators(absolutePath(f))}, {"folderOnDrive", folder},
            {"volumeName", volumeName(f.volumeId)}, {"volumeId", f.volumeId},
            {"online", m_online.value(row)}, {"sizeBytes", double(f.sizeBytes)},
            {"durationMs", double(f.durationMs)}, {"overallBitRate", double(f.overallBitRate)},
            {"resolution", e.resolution}, {"codec", e.codec}, {"hdr", e.hdr},
            {"hasMediaInfo", f.hasMediaInfo}, {"video", videoMap(f.video)},
            {"audio", audioList(f.audio)}, {"subtitles", subtitleList(f.subtitles)},
            {"addedAt", f.addedAt.toLocalTime()}, {"scannedAt", f.scannedAt.toLocalTime()},
            {"lastPlayedAt", f.lastPlayedAt.toLocalTime()}, {"playCount", f.playCount},
            {"duplicates", duplicatesOf(e)}, {"mediaType", f.mediaType},
            {"isEpisode", f.isEpisode()}, {"watched", f.playCount > 0},
            {"resumeMs", double(f.resumeMs)}};
    if (f.isEpisode())
        map.insert({{"showTitle", e.displayTitle}, {"season", f.season}, {"episode", f.episode},
                    {"episodeLabel", e.episodeLabel}, {"episodeTitle", e.episodeTitle}});
    map.insert(tmdbDetails(f));
    return map;
}

// TMDB part of the details: empty values if the file is not matched or the
// cached data has expired (never shown after six months, TMDB terms).
QVariantMap LibraryModel::tmdbDetails(const MediaFile &f) const
{
    if (f.isEpisode())
        return showDetails(f);
    QVariantMap map{{"tmdbId", f.tmdbId}, {"tmdbManual", f.tmdbManual},
                    {"tmdbChecked", f.tmdbCheckedAt.isValid()},
                    {"posterUrl", posterUrl(f)}, {"backdropUrl", backdropUrl(f)}};
    const std::optional<TmdbMovie> m = movieFor(f);
    map.insert("hasTmdb", m.has_value());
    if (!m)
        return map;
    QVariantList cast;
    for (const TmdbMovie::CastMember &c : m->cast)
        cast.append(QVariantMap{{"name", c.name}, {"character", c.character}});
    map.insert({{"originalTitle", m->originalTitle}, {"overview", m->overview}, {"tagline", m->tagline},
                {"releaseDate", m->releaseDate}, {"runtime", m->runtime}, {"genres", m->genres},
                {"rating", m->voteAverage}, {"voteCount", m->voteCount}, {"directors", m->directors},
                {"cast", cast}, {"tmdbUrl", QStringLiteral("https://www.themoviedb.org/movie/%1").arg(m->id)}});
    return map;
}

// Episodes: the show's TMDB data, with the episode's own plot and air date
// where TMDB has them. Same keys as for movies, so TmdbInfo shows both.
QVariantMap LibraryModel::showDetails(const MediaFile &f) const
{
    QVariantMap map{{"tmdbId", f.tmdbShowId}, {"tmdbManual", f.tmdbManual},
                    {"tmdbChecked", f.tmdbCheckedAt.isValid()},
                    {"posterUrl", posterUrl(f)}, {"backdropUrl", backdropUrl(f)}};
    const std::optional<TmdbShow> s = showFor(f);
    map.insert("hasTmdb", s.has_value());
    if (!s)
        return map;
    QVariantList cast;
    for (const TmdbMovie::CastMember &c : s->cast)
        cast.append(QVariantMap{{"name", c.name}, {"character", c.character}});
    const TmdbEpisode *ep = s->episode(f.season, f.episode);
    QString url = QStringLiteral("https://www.themoviedb.org/tv/%1").arg(s->id);
    if (ep)
        url += QStringLiteral("/season/%1/episode/%2").arg(f.season).arg(f.episode);
    map.insert({{"originalTitle", s->originalName},
                {"overview", ep && !ep->overview.isEmpty() ? ep->overview : s->overview},
                {"tagline", s->tagline}, {"releaseDate", ep ? ep->airDate : s->firstAirDate},
                {"runtime", ep ? ep->runtime : 0}, {"genres", s->genres}, {"rating", s->voteAverage},
                {"voteCount", s->voteCount}, {"creators", s->creators}, {"cast", cast}, {"tmdbUrl", url}});
    return map;
}
