#pragma once

#include <QDateTime>
#include <QMap>
#include <QString>
#include <QStringList>

#include <functional>

// Backup archives: one ZIP with a manifest and the chosen data categories,
// laid out exactly like the data folder:
//
//   manifest.json   {"app","format","version","created","categories"}
//   config.json     category "settings"
//   volumes.json    category "folders"
//   library.json    category "library"
//   covers/... tmdb/...   category "covers"
//
// Archives are streamed through QFile callbacks (Unicode-safe paths, covers
// never all in memory). All functions block; callers run them on a worker
// thread.
namespace BackupCategory {
inline const QString Settings = QStringLiteral("settings");
inline const QString Folders = QStringLiteral("folders");
inline const QString Library = QStringLiteral("library");
inline const QString Covers = QStringLiteral("covers");
QStringList all();
} // namespace BackupCategory

// What an archive contains (BackupArchive::inspect).
struct BackupInfo
{
    bool valid = false;
    QString error;
    QString appVersion;
    QDateTime createdAt;
    QStringList categories;   // present in the archive
    int coverFileCount = 0;   // files below covers/ and tmdb/
};

namespace BackupArchive {

// Reports bytes done / total; returning false cancels the operation.
using Progress = std::function<bool(qint64 done, qint64 total)>;

// Bytes on disk per category of the data folder (for the backup dialog).
QMap<QString, qint64> categorySizes(const QString &dataDir);

// Writes `zipPath` atomically (QSaveFile). A cancelled or failed backup leaves
// no file behind. `fileCount` receives the number of data files written.
bool create(const QString &dataDir, const QStringList &categories, const QString &zipPath,
            const Progress &progress, QString *error, int *fileCount = nullptr);

BackupInfo inspect(const QString &zipPath);

// Unpacks the chosen categories into `stagingDir` (emptied first) and writes
// the marker file last, so an interrupted extraction is never applied.
bool extract(const QString &zipPath, const QStringList &categories, const QString &stagingDir,
             const Progress &progress, QString *error);

} // namespace BackupArchive

// A restore is applied at the next start, before anything is loaded, so the
// running app can never overwrite restored files with its in-memory state.
namespace PendingRestore {

QString stagingDir(const QString &dataDir);   // <dataDir>/restore-pending
bool isPending(const QString &dataDir);
// Moves the staged files into place and removes the staging folder.
bool apply(const QString &dataDir, QString *error = nullptr);
void discard(const QString &dataDir);

} // namespace PendingRestore
