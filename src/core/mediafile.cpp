#include "mediafile.h"

#include <QJsonArray>

// JSON keys are kept short: library.json holds one object per file and can
// reach tens of thousands of entries.

namespace {

// Milliseconds matter: the scanner compares the stored mtime with the file's
// exact mtime to decide whether a file must be read again.
QString dateToString(const QDateTime &dt)
{
    return dt.isValid() ? dt.toUTC().toString(Qt::ISODateWithMs) : QString();
}

QDateTime dateFromJson(const QJsonValue &v)
{
    return QDateTime::fromString(v.toString(), Qt::ISODateWithMs);
}

QJsonObject videoToJson(const VideoInfo &v)
{
    return {{"w", v.width}, {"h", v.height}, {"fmt", v.format}, {"prof", v.profile},
            {"hdr", v.hdrFormat}, {"scan", v.scanType}, {"bits", v.bitDepth},
            {"fps", v.frameRate}, {"dar", v.displayAspect}, {"br", double(v.bitRate)}};
}

VideoInfo videoFromJson(const QJsonObject &o)
{
    VideoInfo v;
    v.width = o.value("w").toInt();
    v.height = o.value("h").toInt();
    v.format = o.value("fmt").toString();
    v.profile = o.value("prof").toString();
    v.hdrFormat = o.value("hdr").toString();
    v.scanType = o.value("scan").toString();
    v.bitDepth = o.value("bits").toInt();
    v.frameRate = o.value("fps").toDouble();
    v.displayAspect = o.value("dar").toDouble();
    v.bitRate = qint64(o.value("br").toDouble());
    return v;
}

QJsonArray audioToJson(const QList<AudioTrack> &tracks)
{
    QJsonArray arr;
    for (const AudioTrack &a : tracks)
        arr.append(QJsonObject{{"lang", a.language}, {"fmt", a.format}, {"title", a.title},
                               {"ch", a.channels}, {"br", double(a.bitRate)},
                               {"def", a.isDefault}, {"forced", a.forced}});
    return arr;
}

QList<AudioTrack> audioFromJson(const QJsonArray &arr)
{
    QList<AudioTrack> tracks;
    for (const QJsonValue &v : arr) {
        const QJsonObject o = v.toObject();
        tracks.append({o.value("lang").toString(), o.value("fmt").toString(), o.value("title").toString(),
                       o.value("ch").toInt(), qint64(o.value("br").toDouble()),
                       o.value("def").toBool(), o.value("forced").toBool()});
    }
    return tracks;
}

QJsonArray subtitlesToJson(const QList<SubtitleTrack> &tracks)
{
    QJsonArray arr;
    for (const SubtitleTrack &s : tracks)
        arr.append(QJsonObject{{"lang", s.language}, {"fmt", s.format}, {"title", s.title},
                               {"def", s.isDefault}, {"forced", s.forced}});
    return arr;
}

QList<SubtitleTrack> subtitlesFromJson(const QJsonArray &arr)
{
    QList<SubtitleTrack> tracks;
    for (const QJsonValue &v : arr) {
        const QJsonObject o = v.toObject();
        tracks.append({o.value("lang").toString(), o.value("fmt").toString(), o.value("title").toString(),
                       o.value("def").toBool(), o.value("forced").toBool()});
    }
    return tracks;
}

} // namespace

QString MediaFile::fileName() const
{
    return relativePath.section(QLatin1Char('/'), -1);
}

QString MediaFile::folderName() const
{
    return relativePath.section(QLatin1Char('/'), -2, -2);
}

QJsonObject MediaFile::toJson() const
{
    QJsonObject o{{"id", id}, {"vol", volumeId}, {"path", relativePath},
                  {"size", double(sizeBytes)}, {"mtime", dateToString(modified)},
                  {"type", mediaType}, {"title", title}, {"year", year},
                  {"dur", double(durationMs)}, {"br", double(overallBitRate)},
                  {"mi", hasMediaInfo}, {"added", dateToString(addedAt)},
                  {"scanned", dateToString(scannedAt)}};
    if (hasMediaInfo) {
        o.insert("video", videoToJson(video));
        o.insert("audio", audioToJson(audio));
        o.insert("subs", subtitlesToJson(subtitles));
    }
    if (tmdbId > 0)
        o.insert("tmdb", tmdbId);
    if (tmdbManual)
        o.insert("tmdbManual", true);
    if (tmdbCheckedAt.isValid())
        o.insert("tmdbChecked", dateToString(tmdbCheckedAt));
    if (playCount > 0) {
        o.insert("plays", playCount);
        o.insert("played", dateToString(lastPlayedAt));
    }
    return o;
}

MediaFile MediaFile::fromJson(const QJsonObject &o)
{
    MediaFile f;
    f.id = o.value("id").toString();
    f.volumeId = o.value("vol").toString();
    f.relativePath = o.value("path").toString();
    f.sizeBytes = qint64(o.value("size").toDouble());
    f.modified = dateFromJson(o.value("mtime"));
    f.mediaType = o.value("type").toString(QStringLiteral("movie"));
    f.title = o.value("title").toString();
    f.year = o.value("year").toInt();
    f.durationMs = qint64(o.value("dur").toDouble());
    f.overallBitRate = qint64(o.value("br").toDouble());
    f.hasMediaInfo = o.value("mi").toBool();
    f.video = videoFromJson(o.value("video").toObject());
    f.audio = audioFromJson(o.value("audio").toArray());
    f.subtitles = subtitlesFromJson(o.value("subs").toArray());
    f.addedAt = dateFromJson(o.value("added"));
    f.scannedAt = dateFromJson(o.value("scanned"));
    f.tmdbId = o.value("tmdb").toInt();
    f.tmdbManual = o.value("tmdbManual").toBool();
    f.tmdbCheckedAt = dateFromJson(o.value("tmdbChecked"));
    f.playCount = o.value("plays").toInt();
    f.lastPlayedAt = dateFromJson(o.value("played"));
    return f;
}
