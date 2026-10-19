#pragma once

#include "mediafile.h"

#include <QString>
#include <QStringList>
#include <optional>

// Reads technical metadata with MediaInfoLib, loaded at run time (no SDK or
// import library needed at build time). Library search order:
//   1. MediaInfo.dll / libmediainfo next to the executable (shipped)
//   2. a user-configured path (Settings > Scan & MediaInfo)
//   3. Windows: the copy bundled with MPC-HC; Linux: the system libmediainfo
// read() is thread-safe: every call uses its own MediaInfo handle.
namespace MediaInfoReader {

enum class ParseSpeed { Fast, Normal, Thorough };

struct Options
{
    ParseSpeed parseSpeed = ParseSpeed::Normal;
    bool readTrackTitles = true;
};

// Loads the library on first use. A configured path is tried before the
// fallbacks; calling again with another path has no effect once loaded.
bool load(const QString &configuredPath = QString());
bool isAvailable();
QString version();      // e.g. "MediaInfoLib - v26.10"
QString loadedFrom();   // absolute path of the loaded library
QStringList candidatePaths(const QString &configuredPath);

// Fills the MediaInfo-derived fields of a MediaFile (video, audio, subtitles,
// duration, overall bitrate). Returns nullopt if the library is unavailable
// or the file cannot be opened.
std::optional<MediaFile> read(const QString &absolutePath, const Options &options = {});

QString parseSpeedName(ParseSpeed speed);
ParseSpeed parseSpeedFromName(const QString &name);

} // namespace MediaInfoReader
