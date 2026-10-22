#pragma once

#include "mediafile.h"

#include <QList>
#include <QString>

#include <functional>

// Groups episode files into shows and answers "which episode is next?".
// The library itself stays a flat list of files; shows are derived from it.
namespace SeriesGrouper {

// Normalised title + year ("dark|2017"), so "Dark" and "dark" are one show.
QString titleKey(const QString &title, int year);

struct ShowGroup
{
    QString key;             // "tv:<tmdbShowId>" once matched, else "s:<titleKey>"
    QString title;           // parsed show title of the first file
    int year = 0;
    int tmdbShowId = 0;
    QList<int> rows;         // indexes into the caller's list, in episode order
};

using FileAt = std::function<const MediaFile &(int)>;

// Episodes only; movies are skipped. A show without a year joins the one show
// of the same title that has a year ("Dark/S01E01.mkv" + "Dark (2017)/...").
QList<ShowGroup> group(int count, const FileAt &fileAt);

// Season (Specials last) -> episode -> file name.
bool lessEpisode(const MediaFile &a, const MediaFile &b);

// Episodes without a TMDB show id take the id of their show's matched files,
// so a newly scanned episode joins the matched show. Returns the files changed.
int propagateShowIds(QList<MediaFile> &files);

struct EpisodeState
{
    int season = 0;
    int episode = 0;
    bool watched = false;
    bool online = false;
};

// Index (into the lessEpisode-sorted list) of the episode to continue with: the
// first unwatched online episode after the last watched one, else the first
// unwatched online one; -1 if there is none. Specials are never "next". Several
// files of the same episode count as one: watched if any of them is.
int nextUp(const QList<EpisodeState> &sorted);

} // namespace SeriesGrouper
