#include "paths.h"

#include <QDir>
#include <QStandardPaths>

namespace Paths {

namespace {
QString ensureDir(const QString &dir)
{
    QDir().mkpath(dir);
    return dir;
}
} // namespace

QString dataDir()
{
    // Test/development override: keeps test runs away from the user's real
    // library, scan folders and settings.
    const QString overrideDir = qEnvironmentVariable("MATRYOSHKA_DATA_DIR");
    if (!overrideDir.isEmpty())
        return ensureDir(QDir::cleanPath(overrideDir));
    return ensureDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation));
}

QString configFile()
{
    return dataDir() + QStringLiteral("/config.json");
}

QString volumesFile()
{
    return dataDir() + QStringLiteral("/volumes.json");
}

QString libraryFile()
{
    return dataDir() + QStringLiteral("/library.json");
}

QString coversDir()
{
    return ensureDir(dataDir() + QStringLiteral("/covers"));
}

QString tmdbDir()
{
    return ensureDir(dataDir() + QStringLiteral("/tmdb"));
}

} // namespace Paths
