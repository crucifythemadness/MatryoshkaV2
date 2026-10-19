#pragma once

#include <QString>

struct ParsedTitle
{
    QString title;
    int year = 0;
};

// Derives a movie title (+ year) from where a file lives. Preferred source is
// the folder name in the user's "Title (Year)" convention; release-style file
// names ("the.movie.2024.1080p.web.h264-grp.mkv") are the fallback.
namespace TitleParser {

ParsedTitle parse(const QString &folderName, const QString &fileName);
ParsedTitle fromFolder(const QString &folderName);   // empty title if no "(Year)"
ParsedTitle fromFileName(const QString &fileName);

} // namespace TitleParser
