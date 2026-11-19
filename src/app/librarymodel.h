#pragma once

#include "foldersmodel.h"
#include "libraryentry.h"
#include "librarystore.h"
#include "tmdbcache.h"
#include "tmdbservice.h"

#include <QAbstractListModel>
#include <QHash>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

// All library files for QML, one row per file. Rows carry derived values
// (badges, languages, search key) and the live online state of their volume.
// Loaded from library.json at start; changes are saved debounced and off the
// GUI thread.
class LibraryModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(FoldersModel *folders READ folders WRITE setFolders NOTIFY foldersChanged)
    Q_PROPERTY(int totalCount READ totalCount NOTIFY statsChanged)
    Q_PROPERTY(int onlineCount READ onlineCount NOTIFY statsChanged)
    Q_PROPERTY(int offlineCount READ offlineCount NOTIFY statsChanged)
    Q_PROPERTY(double totalBytes READ totalBytes NOTIFY statsChanged)
    Q_PROPERTY(int duplicateCount READ duplicateCount NOTIFY statsChanged)
    Q_PROPERTY(int episodeCount READ episodeCount NOTIFY statsChanged)
    Q_PROPERTY(int movieCount READ movieCount NOTIFY statsChanged)
    Q_PROPERTY(int revision READ revision NOTIFY statsChanged)

public:
    enum Role {
        IdRole = Qt::UserRole + 1,
        TitleRole,
        YearRole,
        ResolutionRole,
        CodecRole,
        HdrRole,
        AudioLanguagesRole,     // QStringList of codes
        SubtitleLanguagesRole,
        DurationRole,           // ms
        SizeRole,               // bytes
        VolumeNameRole,
        OnlineRole,
        PathRole,               // native absolute path (current or last known)
        FileNameRole,
        DuplicateRole,          // group number, 0 = unique
        HasMediaInfoRole,
        PlayCountRole,
        LastPlayedRole,         // QDateTime (invalid = never)
        PosterRole,             // file:// URL of the cached TMDB poster, "" if none
        TmdbIdRole,
        MediaTypeRole,          // "movie" / "episode"
        SeasonRole,
        EpisodeRole,
        EpisodeLabelRole,       // "S01E02"
        EpisodeTitleRole,
        ResumeRole,             // ms where an mpv playback was stopped, 0 = none
        ProgressRole,           // 0..1 of the resume position, 0 = none
    };
    Q_ENUM(Role)

    explicit LibraryModel(QObject *parent = nullptr);
    ~LibraryModel() override;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    FoldersModel *folders() const { return m_folders; }
    void setFolders(FoldersModel *folders);

    int totalCount() const { return int(m_entries.size()); }
    int onlineCount() const { return m_onlineCount; }
    int offlineCount() const { return totalCount() - m_onlineCount; }
    double totalBytes() const { return double(m_totalBytes); }
    int duplicateCount() const { return m_duplicateCount; }
    int episodeCount() const { return m_episodeCount; }
    int movieCount() const { return totalCount() - m_episodeCount; }
    int revision() const { return m_revision; }

    const LibraryEntry &entry(int row) const { return m_entries.at(row); }
    bool isOnline(int row) const { return m_online.value(row); }
    QList<MediaFile> files() const;

    // Replaces the whole library (scan result) and saves it.
    void setFiles(const QList<MediaFile> &files);

    Q_INVOKABLE QVariantMap details(const QString &id) const;
    Q_INVOKABLE QVariantMap folderStats(const QString &volumeId, const QString &relativePath) const;
    Q_INVOKABLE void removeFolderEntries(const QString &volumeId, const QString &relativePath);
    // Re-map: are a few of the folder's files (name + size) at `target`? Runs
    // in the background -> remapChecked(found, checked); checked 0 = no files known.
    Q_INVOKABLE void checkRemap(const QString &volumeId, const QString &relativePath, const QUrl &target);
    // FoldersModel::folderRemapped: the entries move along, ids and history kept.
    void remapFolderEntries(const QString &oldVolumeId, const QString &oldRelativePath,
                            const QString &newVolumeId, const QString &newRelativePath);

    // Playback support (PlayerController).
    bool isOnlineById(const QString &id) const;
    QString filePathById(const QString &id) const;      // current absolute path, "" if unknown
    QString volumeNameById(const QString &id) const;
    void markPlayed(const QString &id);
    // Where playback stopped (ResumePolicy decides the value); 0 clears it.
    void setResumePosition(const QString &id, qint64 positionMs);
    qint64 resumePosition(const QString &id) const;
    qint64 durationById(const QString &id) const;
    // "Watched" is a play count > 0; unwatching resets the count. Both clear
    // the resume position: the user decided how far they are.
    Q_INVOKABLE void setWatched(const QStringList &ids, bool watched);

    // First letters ("A".."Z", "#") that have at least one file of the given
    // kind ("" = any) - A-Z strip.
    Q_INVOKABLE QStringList initials(bool onlineOnly, const QString &mediaType = QString()) const;

    // TMDB support (TmdbController). The cache is owned by the controller.
    void setTmdbCache(const TmdbCache *cache);
    QList<TmdbMatchRequest> tmdbCandidates(bool includeChecked) const;  // files to match automatically
    QList<int> tmdbIdsInUse() const;
    QStringList fileIdsWithTmdb(int tmdbId) const;
    void setTmdbMatch(const QString &fileId, int tmdbId, bool manual);
    void markTmdbChecked(const QString &fileId);
    void refreshTmdb(int tmdbId);                    // movie data/poster changed

    // TMDB TV: shows are matched as a whole (all files of a show at once).
    void setTmdbShowCache(const TmdbShowCache *cache);
    QList<TmdbShowMatchRequest> tmdbShowCandidates(bool includeChecked) const;
    // Show id -> seasons the library has; onlyMissing: just shows whose cache lacks some.
    QHash<int, QList<int>> tmdbShowSeasons(bool onlyMissing) const;
    QStringList showFileIds(const QString &fileId) const;   // all episodes of that file's show
    void setTmdbShowMatch(const QStringList &fileIds, int tvId, bool manual);
    void markTmdbShowChecked(const QStringList &fileIds);
    void refreshTmdbShow(int tvId);                  // show data/poster changed
    std::optional<TmdbShow> tmdbShow(int tvId) const; // none if unknown or expired
    QString showPosterUrl(int tvId) const;           // "" if none / expired
    QString showBackdropUrl(int tvId) const;
    // "Fix match" with the other kind: the file is a movie / an episode from now on.
    void setMediaType(const QStringList &fileIds, const QString &mediaType);

signals:
    void foldersChanged();
    void statsChanged();
    void onlineStateChanged();
    void filesReplaced();                            // after a scan result / folder removal
    void remapChecked(int found, int checked);
    void folderRemapDone(int remapped, int mergedDuplicates, const QString &volumeName);

private:
    std::optional<TmdbMovie> movieFor(const MediaFile &file) const;  // none if unmatched or expired
    LibraryEntry makeEntry(const MediaFile &file) const;
    QString posterUrl(const MediaFile &file) const;           // "" if none / expired
    QString backdropUrl(const MediaFile &file) const;
    QVariantMap tmdbDetails(const MediaFile &file) const;
    QVariantMap showDetails(const MediaFile &file) const;
    std::optional<TmdbShow> showFor(const MediaFile &file) const;    // none if unmatched or expired
    void changedFiles();                             // after edits of several rows: revision + save
    void updateEntry(int row);
    void rebuild(const QList<MediaFile> &files);
    void refreshOnline();
    void updateStats();
    void scheduleSave();
    void saveNow();
    QString absolutePath(const MediaFile &file) const;
    QString volumeName(const QString &volumeId) const;
    QVariantList duplicatesOf(const LibraryEntry &e) const;

    FoldersModel *m_folders = nullptr;
    const TmdbCache *m_tmdb = nullptr;
    const TmdbShowCache *m_tmdbShows = nullptr;
    QList<LibraryEntry> m_entries;
    QList<bool> m_online;
    QHash<QString, int> m_rowById;
    JsonLibraryStore m_store;
    QTimer m_saveTimer;
    int m_onlineCount = 0;
    qint64 m_totalBytes = 0;
    int m_duplicateCount = 0;
    int m_episodeCount = 0;
    int m_revision = 0;
};
