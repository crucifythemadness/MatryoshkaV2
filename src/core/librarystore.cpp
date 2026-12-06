#include "librarystore.h"

#include "jsonfile.h"
#include "titleparser.h"

#include <QJsonArray>

namespace {
// 1: movies only. 2: episodes (mediaType "episode" + show/season/episode fields).
// 3: same fields; loading 2 re-parses titles once (episodes in release folders).
constexpr int kFormatVersion = 3;
}

JsonLibraryStore::JsonLibraryStore(const QString &filePath)
    : m_filePath(filePath)
{
}

QList<MediaFile> JsonLibraryStore::load()
{
    const QJsonObject root = JsonFile::readObject(m_filePath);
    const QJsonArray files = root.value(QStringLiteral("files")).toArray();
    const int version = root.value(QStringLiteral("version")).toInt(1);
    const bool migrate = !files.isEmpty() && version < kFormatVersion;
    QList<MediaFile> result;
    result.reserve(files.size());
    for (const QJsonValue &v : files) {
        MediaFile f = MediaFile::fromJson(v.toObject());
        if (f.id.isEmpty() || f.volumeId.isEmpty())
            continue;
        // The scanner never re-parses unchanged files, so a parser improvement
        // reaches them here, once per format version. applyTo keeps a kind
        // forced by the user.
        if (version < 2)
            migrateFromV1(f);
        else if (migrate)
            TitleParser::applyTo(f);
        result.append(std::move(f));
    }
    m_migrated = migrate;
    return result;
}

// Version 1 knew only movies, so episodes were stored (and maybe TMDB-matched)
// as movies. Unchanged files are never re-parsed by the scanner, hence here.
void JsonLibraryStore::migrateFromV1(MediaFile &f)
{
    if (f.tmdbManual && f.tmdbId > 0) {   // the user picked a movie: that wins
        f.mediaType = QStringLiteral("movie");
        f.mediaTypeManual = true;
    }
    TitleParser::applyTo(f);
    if (f.isEpisode()) {                  // its movie match (or "not found") was wrong
        f.tmdbId = 0;
        f.tmdbManual = false;
        f.tmdbCheckedAt = {};
    }
}

bool JsonLibraryStore::save(const QList<MediaFile> &files)
{
    QJsonArray array;
    for (const MediaFile &f : files)
        array.append(f.toJson());
    const QJsonObject root{{QStringLiteral("version"), kFormatVersion},
                           {QStringLiteral("files"), array}};
    return JsonFile::writeObject(m_filePath, root, /*compact=*/true);
}
