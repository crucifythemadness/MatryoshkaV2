#pragma once

#include "mediafile.h"
#include "tmdbcache.h"
#include "tmdbshowcache.h"

#include <QStringList>

// A MediaFile plus everything derived from it that the UI and the search need
// per row. Computed once when the file enters the model (or its TMDB data
// changes), so filtering and sorting never re-derive strings.
struct LibraryEntry
{
    MediaFile file;
    QString displayTitle;         // TMDB title if matched, else the parsed title (episodes: the show)
    int displayYear = 0;
    QString episodeLabel;         // episodes: "S01E02"
    QString episodeTitle;
    QString resolution;           // BadgeClassifier labels: "4K", "HEVC", "HDR"
    QString codec;
    QString hdr;
    QStringList audioLanguages;   // distinct, in track order ("de", "en")
    QStringList subtitleLanguages;
    QString searchKey;            // lower case: titles, year, file/folder, drive, genres, people
    int duplicateGroup = 0;       // 0 = unique

    // `movie` / `show`: the file's TMDB data if matched and not expired
    // (6-month rule). A movie is ignored for episodes, a show for movies.
    static LibraryEntry from(const MediaFile &file, const QString &volumeName,
                             const TmdbMovie *movie = nullptr, const TmdbShow *show = nullptr);
};
