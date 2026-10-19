#pragma once

#include <QString>

// Locations of all persisted data. Everything lives below one per-user folder:
// Windows: %LOCALAPPDATA%\MatryoshkaV2\   Linux: ~/.local/share/MatryoshkaV2/
// The environment variable MATRYOSHKA_DATA_DIR overrides the folder (tests).
namespace Paths {

QString dataDir();
QString configFile();   // options + window/layout state
QString volumesFile();  // known volumes + scan folders
QString libraryFile();  // scanned video files (milestone 2)
QString coversDir();    // covers/<tmdb_id>.jpg (milestone 4)
QString tmdbDir();      // tmdb/<tmdb_id>.json (milestone 4)

} // namespace Paths
