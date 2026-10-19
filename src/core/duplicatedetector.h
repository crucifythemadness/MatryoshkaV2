#pragma once

#include "mediafile.h"

#include <QHash>
#include <QList>
#include <QString>

// Identifies "the same video" without hashing content: identical size, and -
// when MediaInfo provided them - identical overall bitrate and duration. Size
// alone already separates almost all files and is free; bitrate/duration
// confirm the match at no extra cost because the scanner reads them anyway.
namespace DuplicateDetector {

QString key(const MediaFile &file);

// Moved files: a file that vanished from a scanned folder and a newly found
// file with the same key are the same video. The new file takes over the old
// id, addedAt and tmdbId (one-to-one). Matched files are removed from
// `vanished`; returns the number of moves.
int matchMoved(QList<MediaFile> &vanished, QList<MediaFile> &found);

// Duplicate groups: id -> group number (1..n) for every file whose key is
// shared with at least one other file. Unique files are not in the map.
QHash<QString, int> duplicateGroups(const QList<MediaFile> &files);

} // namespace DuplicateDetector
