#include "librarymodel.h"

#include "badgeclassifier.h"
#include "duplicatedetector.h"
#include "foldersmodel.h"
#include "languages.h"
#include "libraryfilterproxy.h"
#include "paths.h"
#include "seriesgrouper.h"
#include "volumeid.h"

#include <QDir>
#include <QSet>
#include <QThreadPool>
#include <QUrl>

namespace {
// Progress bar on cards; 0 hides it. Without a known length there is no bar.
double progressOf(const MediaFile &f)
{
    if (f.resumeMs <= 0 || f.durationMs <= 0)
        return 0.0;
    return qBound(0.0, double(f.resumeMs) / double(f.durationMs), 1.0);
}
} // namespace

LibraryModel::LibraryModel(QObject *parent)
    : QAbstractListModel(parent)
    , m_store(Paths::libraryFile())
{
    m_saveTimer.setSingleShot(true);
    m_saveTimer.setInterval(1000);
    connect(&m_saveTimer, &QTimer::timeout, this, &LibraryModel::saveNow);
    rebuild(m_store.load());
    if (m_store.migratedOnLastLoad())
        scheduleSave();   // write the upgraded format once
}

LibraryModel::~LibraryModel()
{
    if (m_saveTimer.isActive())
        m_store.save(files()); // synchronous: the app is closing
}

// ── QAbstractListModel ───────────────────────────────────────────────────

int LibraryModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_entries.size());
}

QHash<int, QByteArray> LibraryModel::roleNames() const
{
    return {{IdRole, "fileId"}, {TitleRole, "title"}, {YearRole, "year"},
            {ResolutionRole, "resolution"}, {CodecRole, "codec"}, {HdrRole, "hdr"},
            {AudioLanguagesRole, "audioLanguages"}, {SubtitleLanguagesRole, "subtitleLanguages"},
            {DurationRole, "durationMs"}, {SizeRole, "sizeBytes"}, {VolumeNameRole, "volumeName"},
            {OnlineRole, "online"}, {PathRole, "path"}, {FileNameRole, "fileName"},
            {DuplicateRole, "duplicateGroup"}, {HasMediaInfoRole, "hasMediaInfo"},
            {PlayCountRole, "playCount"}, {LastPlayedRole, "lastPlayed"},
            {PosterRole, "posterUrl"}, {TmdbIdRole, "tmdbId"}, {MediaTypeRole, "mediaType"},
            {SeasonRole, "season"}, {EpisodeRole, "episode"}, {EpisodeLabelRole, "episodeLabel"},
            {EpisodeTitleRole, "episodeTitle"}, {ResumeRole, "resumeMs"}, {ProgressRole, "progress"}};
}

QVariant LibraryModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_entries.size())
        return {};
    const LibraryEntry &e = m_entries.at(index.row());
    switch (role) {
    case IdRole: return e.file.id;
    case TitleRole: return e.displayTitle;
    case YearRole: return e.displayYear;
    case ResolutionRole: return e.resolution;
    case CodecRole: return e.codec;
    case HdrRole: return e.hdr;
    case AudioLanguagesRole: return e.audioLanguages;
    case SubtitleLanguagesRole: return e.subtitleLanguages;
    case DurationRole: return double(e.file.durationMs);
    case SizeRole: return double(e.file.sizeBytes);
    case VolumeNameRole: return volumeName(e.file.volumeId);
    case OnlineRole: return m_online.value(index.row());
    case PathRole: return QDir::toNativeSeparators(absolutePath(e.file));
    case FileNameRole: return e.file.fileName();
    case DuplicateRole: return e.duplicateGroup;
    case HasMediaInfoRole: return e.file.hasMediaInfo;
    case PlayCountRole: return e.file.playCount;
    case LastPlayedRole: return e.file.lastPlayedAt.toLocalTime();
    case PosterRole: return posterUrl(e.file);
    case TmdbIdRole: return e.file.tmdbId;
    case MediaTypeRole: return e.file.mediaType;
    case SeasonRole: return e.file.season;
    case EpisodeRole: return e.file.episode;
    case EpisodeLabelRole: return e.episodeLabel;
    case EpisodeTitleRole: return e.episodeTitle;
    case ResumeRole: return double(e.file.resumeMs);
    case ProgressRole: return progressOf(e.file);
    default: return {};
    }
}

// ── Data ─────────────────────────────────────────────────────────────────

void LibraryModel::setFolders(FoldersModel *folders)
{
    if (m_folders == folders)
        return;
    if (m_folders)
        disconnect(m_folders, nullptr, this, nullptr);
    m_folders = folders;
    if (m_folders) {
        connect(m_folders, &FoldersModel::statusChanged, this, &LibraryModel::refreshOnline);
        connect(m_folders, &FoldersModel::folderRemoved, this, &LibraryModel::removeFolderEntries);
        connect(m_folders, &FoldersModel::folderRemapped, this, &LibraryModel::remapFolderEntries);
    }
    rebuild(files()); // search keys contain the volume names
    emit foldersChanged();
}

QList<MediaFile> LibraryModel::files() const
{
    QList<MediaFile> result;
    result.reserve(m_entries.size());
    for (const LibraryEntry &e : m_entries)
        result.append(e.file);
    return result;
}

void LibraryModel::setFiles(const QList<MediaFile> &files)
{
    QList<MediaFile> list = files;
    SeriesGrouper::propagateShowIds(list);   // new episodes join their matched show
    rebuild(list);
    scheduleSave();
    emit filesReplaced();
}

void LibraryModel::rebuild(const QList<MediaFile> &files)
{
    beginResetModel();
    const QHash<QString, int> groups = DuplicateDetector::duplicateGroups(files);
    m_entries.clear();
    m_entries.reserve(files.size());
    m_rowById.clear();
    for (const MediaFile &f : files) {
        LibraryEntry e = makeEntry(f);
        e.duplicateGroup = groups.value(f.id);
        m_rowById.insert(f.id, int(m_entries.size()));
        m_entries.append(std::move(e));
    }
    m_online = QList<bool>(m_entries.size(), false);
    endResetModel();
    refreshOnline();
}

void LibraryModel::refreshOnline()
{
    bool changed = false;
    for (int i = 0; i < m_entries.size(); ++i) {
        const bool online = m_folders && m_folders->isVolumeOnline(m_entries.at(i).file.volumeId);
        changed |= (m_online[i] != online);
        m_online[i] = online;
    }
    if (changed && !m_entries.isEmpty())
        emit dataChanged(index(0), index(int(m_entries.size()) - 1), {OnlineRole, PathRole});
    updateStats();
    if (changed)
        emit onlineStateChanged();
}

void LibraryModel::updateStats()
{
    m_onlineCount = int(std::count(m_online.cbegin(), m_online.cend(), true));
    m_totalBytes = 0;
    m_duplicateCount = 0;
    m_episodeCount = 0;
    for (const LibraryEntry &e : std::as_const(m_entries)) {
        m_totalBytes += e.file.sizeBytes;
        m_duplicateCount += e.duplicateGroup > 0 ? 1 : 0;
        m_episodeCount += e.file.isEpisode() ? 1 : 0;
    }
    ++m_revision;
    emit statsChanged();
}

void LibraryModel::removeFolderEntries(const QString &volumeId, const QString &relativePath)
{
    QList<MediaFile> kept;
    for (const LibraryEntry &e : std::as_const(m_entries))
        if (e.file.volumeId != volumeId || !VolumeId::isInside(relativePath, e.file.relativePath))
            kept.append(e.file);
    if (kept.size() != m_entries.size())
        setFiles(kept);
}

// ── Playback support ─────────────────────────────────────────────────────

bool LibraryModel::isOnlineById(const QString &id) const
{
    const int row = m_rowById.value(id, -1);
    return row >= 0 && m_online.value(row);
}

QString LibraryModel::filePathById(const QString &id) const
{
    const int row = m_rowById.value(id, -1);
    return row >= 0 ? QDir::toNativeSeparators(absolutePath(m_entries.at(row).file)) : QString();
}

QString LibraryModel::volumeNameById(const QString &id) const
{
    const int row = m_rowById.value(id, -1);
    return row >= 0 ? volumeName(m_entries.at(row).file.volumeId) : QString();
}

void LibraryModel::markPlayed(const QString &id)
{
    const int row = m_rowById.value(id, -1);
    if (row < 0)
        return;
    MediaFile &f = m_entries[row].file;
    f.lastPlayedAt = QDateTime::currentDateTimeUtc();
    ++f.playCount;
    emit dataChanged(index(row), index(row), {PlayCountRole, LastPlayedRole});
    ++m_revision;
    emit statsChanged();
    scheduleSave();
}

void LibraryModel::setResumePosition(const QString &id, qint64 positionMs)
{
    const int row = m_rowById.value(id, -1);
    if (row < 0 || m_entries.at(row).file.resumeMs == qMax<qint64>(0, positionMs))
        return;
    m_entries[row].file.resumeMs = qMax<qint64>(0, positionMs);
    emit dataChanged(index(row), index(row), {ResumeRole, ProgressRole});
    ++m_revision;
    emit statsChanged();
    scheduleSave();
}

qint64 LibraryModel::resumePosition(const QString &id) const
{
    const int row = m_rowById.value(id, -1);
    return row >= 0 ? m_entries.at(row).file.resumeMs : 0;
}

qint64 LibraryModel::durationById(const QString &id) const
{
    const int row = m_rowById.value(id, -1);
    return row >= 0 ? m_entries.at(row).file.durationMs : 0;
}

void LibraryModel::setWatched(const QStringList &ids, bool watched)
{
    bool changed = false;
    for (const QString &id : ids) {
        const int row = m_rowById.value(id, -1);
        if (row < 0 || (m_entries.at(row).file.playCount > 0) == watched)
            continue;
        MediaFile &f = m_entries[row].file;
        f.playCount = watched ? 1 : 0;
        f.lastPlayedAt = watched ? QDateTime::currentDateTimeUtc() : QDateTime();
        f.resumeMs = 0;
        emit dataChanged(index(row), index(row), {PlayCountRole, LastPlayedRole, ResumeRole, ProgressRole});
        changed = true;
    }
    if (!changed)
        return;
    ++m_revision;
    emit statsChanged();
    scheduleSave();
}

QStringList LibraryModel::initials(bool onlineOnly, const QString &mediaType) const
{
    QSet<QString> set;
    for (int i = 0; i < m_entries.size(); ++i) {
        const LibraryEntry &e = m_entries.at(i);
        if ((!onlineOnly || m_online.value(i)) && (mediaType.isEmpty() || e.file.mediaType == mediaType))
            set.insert(LibraryFilterProxy::initialOf(e.displayTitle));
    }
    return QStringList(set.cbegin(), set.cend());
}

// ── Persistence ──────────────────────────────────────────────────────────

void LibraryModel::scheduleSave()
{
    m_saveTimer.start();
}

void LibraryModel::saveNow()
{
    // Serialising + writing a large library takes a moment; do it off the GUI thread.
    QThreadPool::globalInstance()->start([store = m_store, list = files()]() mutable { store.save(list); });
}

// ── Helpers / QML API ────────────────────────────────────────────────────

QString LibraryModel::volumeName(const QString &volumeId) const
{
    return m_folders ? m_folders->volumeName(volumeId) : volumeId;
}

QString LibraryModel::absolutePath(const MediaFile &file) const
{
    const QString root = m_folders ? m_folders->volumeRoot(file.volumeId) : QString();
    return root.isEmpty() ? file.relativePath : VolumeId::absolutePath(root, file.relativePath);
}

QVariantMap LibraryModel::folderStats(const QString &volumeId, const QString &relativePath) const
{
    int count = 0;
    int episodes = 0;
    qint64 bytes = 0;
    for (const LibraryEntry &e : m_entries) {
        if (e.file.volumeId == volumeId && VolumeId::isInside(relativePath, e.file.relativePath)) {
            ++count;
            episodes += e.file.isEpisode() ? 1 : 0;
            bytes += e.file.sizeBytes;
        }
    }
    return {{"count", count}, {"movies", count - episodes}, {"episodes", episodes}, {"bytes", double(bytes)}};
}

// ── TMDB ─────────────────────────────────────────────────────────────────

void LibraryModel::setTmdbCache(const TmdbCache *cache)
{
    m_tmdb = cache;
    rebuild(files()); // titles, search keys and posters now include TMDB data
}

std::optional<TmdbMovie> LibraryModel::movieFor(const MediaFile &file) const
{
    if (!m_tmdb || file.tmdbId <= 0 || file.isEpisode())
        return std::nullopt;
    std::optional<TmdbMovie> movie = m_tmdb->movie(file.tmdbId);
    if (movie && TmdbCache::isExpired(*movie)) // TMDB terms: never show data older than 6 months
        return std::nullopt;
    return movie;
}

LibraryEntry LibraryModel::makeEntry(const MediaFile &file) const
{
    const std::optional<TmdbMovie> movie = movieFor(file);
    const std::optional<TmdbShow> show = showFor(file);
    return LibraryEntry::from(file, volumeName(file.volumeId), movie ? &*movie : nullptr, show ? &*show : nullptr);
}

void LibraryModel::updateEntry(int row)
{
    const int group = m_entries.at(row).duplicateGroup;
    m_entries[row] = makeEntry(m_entries.at(row).file);
    m_entries[row].duplicateGroup = group;
    emit dataChanged(index(row), index(row));
}

QList<TmdbMatchRequest> LibraryModel::tmdbCandidates(bool includeChecked) const
{
    QList<TmdbMatchRequest> requests;
    for (const LibraryEntry &e : m_entries) {
        const MediaFile &f = e.file;
        if (f.isEpisode() || f.tmdbManual || f.title.isEmpty())   // shows are matched per show
            continue;
        if (includeChecked || (f.tmdbId == 0 && !f.tmdbCheckedAt.isValid()))
            requests.append({f.id, f.title, f.year});
    }
    return requests;
}

QList<int> LibraryModel::tmdbIdsInUse() const
{
    QSet<int> ids;
    for (const LibraryEntry &e : m_entries)
        if (e.file.tmdbId > 0)
            ids.insert(e.file.tmdbId);
    return QList<int>(ids.cbegin(), ids.cend());
}

QStringList LibraryModel::fileIdsWithTmdb(int tmdbId) const
{
    QStringList ids;
    for (const LibraryEntry &e : m_entries)
        if (e.file.tmdbId == tmdbId)
            ids << e.file.id;
    return ids;
}

void LibraryModel::setTmdbMatch(const QString &fileId, int tmdbId, bool manual)
{
    const int row = m_rowById.value(fileId, -1);
    if (row < 0)
        return;
    MediaFile &f = m_entries[row].file;
    f.tmdbId = tmdbId;
    f.tmdbManual = manual;
    f.tmdbCheckedAt = QDateTime::currentDateTimeUtc();
    updateEntry(row);
    ++m_revision;
    emit statsChanged();
    scheduleSave();
}

void LibraryModel::markTmdbChecked(const QString &fileId)
{
    const int row = m_rowById.value(fileId, -1);
    if (row < 0)
        return;
    m_entries[row].file.tmdbCheckedAt = QDateTime::currentDateTimeUtc();
    scheduleSave();
}

void LibraryModel::refreshTmdb(int tmdbId)
{
    for (int row = 0; row < m_entries.size(); ++row)
        if (m_entries.at(row).file.tmdbId == tmdbId)
            updateEntry(row);
    ++m_revision;
    emit statsChanged();
}

QString LibraryModel::posterUrl(const MediaFile &file) const
{
    if (file.isEpisode())
        return showPosterUrl(file.tmdbShowId);
    if (!movieFor(file))
        return QString();
    const QString path = m_tmdb->posterFile(file.tmdbId);
    return path.isEmpty() ? QString() : QUrl::fromLocalFile(path).toString();
}

QString LibraryModel::backdropUrl(const MediaFile &file) const
{
    if (file.isEpisode())
        return showBackdropUrl(file.tmdbShowId);
    if (!movieFor(file))
        return QString();
    const QString path = m_tmdb->backdropFile(file.tmdbId);
    return path.isEmpty() ? QString() : QUrl::fromLocalFile(path).toString();
}
