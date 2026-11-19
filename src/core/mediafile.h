#pragma once

#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QString>

// Technical metadata of a video file as read by MediaInfo. Values are raw
// (codes, numbers); presentation (badges, language names) is derived later.

struct VideoInfo
{
    int width = 0;
    int height = 0;
    QString format;      // MediaInfo "Format": AVC, HEVC, AV1, ...
    QString profile;     // "Main 10@L5.1@High"
    QString hdrFormat;   // "SMPTE ST 2086", "Dolby Vision", ... (empty = SDR)
    QString scanType;    // Progressive / Interlaced / MBAFF
    int bitDepth = 0;
    double frameRate = 0;
    double displayAspect = 0;
    qint64 bitRate = 0;
};

struct AudioTrack
{
    QString language;    // ISO 639-1 where possible ("de"), else as reported
    QString format;      // "E-AC-3", "DTS XLL", ...
    QString title;
    int channels = 0;
    qint64 bitRate = 0;
    bool isDefault = false;
    bool forced = false;
};

struct SubtitleTrack
{
    QString language;
    QString format;      // "UTF-8", "PGS", "ASS", ...
    QString title;
    bool isDefault = false;
    bool forced = false;
};

// One video file in the library, located by volume ID + relative path (see
// volumeid.h), so it stays known while its drive is offline.
struct MediaFile
{
    QString id;                     // QUuid; stable across moves (DuplicateDetector)
    QString volumeId;
    QString relativePath;           // '/' separators, below the volume root
    qint64 sizeBytes = 0;
    QDateTime modified;             // UTC
    QString mediaType = QStringLiteral("movie"); // "movie" or "episode" (TitleParser::applyTo)
    bool mediaTypeManual = false;   // kind chosen via "Fix match": the parser keeps it
    QString title;                  // movie title; for episodes the show title
    int year = 0;
    // Episodes only (see TitleParser::parseEpisode).
    QString showTitle;
    int showYear = 0;
    int season = 0;                 // 0 = Specials
    int episode = 0;                // 0 = unknown (season folder without a number in the name)
    int episodeEnd = 0;             // last episode of a multi-episode file (S01E01E02 -> 2)
    QString episodeTitle;           // from the file name
    qint64 durationMs = 0;
    qint64 overallBitRate = 0;
    VideoInfo video;
    QList<AudioTrack> audio;
    QList<SubtitleTrack> subtitles;
    bool hasMediaInfo = false;      // false if MediaInfo was unavailable or failed
    QDateTime addedAt;
    QDateTime scannedAt;
    QDateTime lastPlayedAt;         // set when MatryoshkaV2 starts the player
    int playCount = 0;
    qint64 resumeMs = 0;            // where an mpv playback was stopped, 0 = from the start
    int tmdbId = 0;                // TMDB movie, 0 = none
    int tmdbShowId = 0;             // TMDB TV show (own id space, never mixed with tmdbId)
    bool tmdbManual = false;        // chosen via "Fix match": never re-matched automatically
    QDateTime tmdbCheckedAt;        // last automatic match attempt (also when nothing was found)

    bool isEpisode() const { return mediaType == QLatin1String("episode"); }
    QString episodeLabel() const;   // "S01E02", "S01E01-E02", "S01" (episode unknown)
    QString fileName() const;       // last path component
    QString folderName() const;     // parent folder name ("" at the volume root)
    QString grandParentFolderName() const;
    // Carries what the user (or TMDB) attached to a file over to its re-read or
    // moved copy: id, history, matches and a forced kind.
    void copyUserStateFrom(const MediaFile &old);
    // A moved file whose parsed title/year changed (the user renamed it to fix
    // them) loses an automatic TMDB match, so it is matched again from the new
    // name. A match chosen via "Fix match" stays.
    void dropStaleTmdbMatch(const MediaFile &old);

    QJsonObject toJson() const;
    static MediaFile fromJson(const QJsonObject &json);

private:
    void insertEpisodeFields(QJsonObject &o) const;
};
