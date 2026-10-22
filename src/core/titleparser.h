#pragma once

#include <QString>

#include <optional>

struct MediaFile;

struct ParsedTitle
{
    QString title;
    int year = 0;
};

struct ParsedEpisode
{
    QString show;
    int showYear = 0;
    int season = 0;          // 0 = Specials
    int episode = 0;         // 0 = unknown
    int episodeEnd = 0;      // multi-episode file: last episode, else 0
    QString episodeTitle;
};

// Derives a movie title (+ year) from where a file lives. Preferred source is
// the folder name in the user's "Title (Year)" convention; release-style file
// names ("the.movie.2024.1080p.web.h264-grp.mkv") are the fallback.
//
// Episodes are recognised by an "S01E02" / "1x02" marker in the file name or
// by a "Season 01" / "Staffel 01" / "Specials" folder; everything else is a movie.
namespace TitleParser {

ParsedTitle parse(const QString &folderName, const QString &fileName);
ParsedTitle fromFolder(const QString &folderName);   // empty title if no "(Year)"
ParsedTitle fromFileName(const QString &fileName);

int seasonFromFolder(const QString &folderName);     // -1 if not a season folder
std::optional<ParsedEpisode> parseEpisode(const QString &grandParentFolder, const QString &folderName,
                                          const QString &fileName);
// Sets mediaType, title/year and the episode fields of a file from its path.
// A kind forced by the user (mediaTypeManual) is kept.
void applyTo(MediaFile &file);

} // namespace TitleParser
