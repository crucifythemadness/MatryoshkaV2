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
    QString mediaType = QStringLiteral("movie"); // "series" later (docs/ROADMAP.md)
    QString title;
    int year = 0;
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
    int tmdbId = 0;                 // TMDB movie, 0 = none
    bool tmdbManual = false;        // chosen via "Fix match": never re-matched automatically
    QDateTime tmdbCheckedAt;        // last automatic match attempt (also when nothing was found)

    QString fileName() const;       // last path component
    QString folderName() const;     // parent folder name ("" at the volume root)

    QJsonObject toJson() const;
    static MediaFile fromJson(const QJsonObject &json);
};
