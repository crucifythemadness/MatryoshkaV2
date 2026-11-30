#pragma once

#include "mediafile.h"
#include "mediainforeader.h"

#include <QDateTime>
#include <QHash>
#include <QObject>
#include <QSet>
#include <QStringList>
#include <atomic>
#include <functional>
#include <optional>

class QThreadPool;

// A scan folder that is online right now.
struct ScanRoot
{
    QString volumeId;
    QString relativePath;  // of the folder below the volume root
    QString mountRoot;     // current mount root of the volume
    bool network = false;
};

// Officially supported containers (0.7.2). Used as the config default and
// as the fallback for an empty list. AVI/MOV can be added in Settings › Scan.
QStringList defaultScanExtensions();

struct ScanRequest
{
    QList<ScanRoot> roots;
    QList<MediaFile> existing;          // whole library; entries outside `roots` pass through untouched
    QStringList extensions = defaultScanExtensions();
    int threads = 4;                    // MediaInfo reads in parallel (1..4)
    int networkThreads = 2;             // used instead if any root is on a network volume
    MediaInfoReader::Options mediaInfo;
};

struct ScanResult
{
    QList<MediaFile> files;             // the complete new library
    int added = 0;
    int updated = 0;
    int removed = 0;
    int moved = 0;
    int unchanged = 0;
    int withoutMediaInfo = 0;
    bool cancelled = false;
};

Q_DECLARE_METATYPE(ScanRequest)
Q_DECLARE_METATYPE(ScanResult)

// Scans scan folders for video files and reads their metadata. Lives on a
// worker thread (see ScanController); run() is synchronous and also used by
// the tests. Phases:
//   1. discover  - recursive directory walk (indeterminate progress)
//   2. classify  - same path + size + mtime as before -> reuse the entry
//   3. read      - MediaInfo in parallel on a bounded pool, chunk by chunk (0..92 %)
//   4. finalize  - removed files, moved-file matching (92..100 %)
// A cancelled scan returns `cancelled = true` and must not be applied.
class LibraryScanner : public QObject
{
    Q_OBJECT
public:
    enum Phase { Discovering = 0, Reading = 1, Finalizing = 2 };
    Q_ENUM(Phase)

    // Reads metadata of one file; default: MediaInfoReader::read.
    using Reader = std::function<std::optional<MediaFile>(const QString &absolutePath)>;

    static constexpr int kChunkSize = 25;
    static constexpr int kMaxThreads = 4;

    explicit LibraryScanner(QObject *parent = nullptr);
    void setReader(Reader reader) { m_reader = std::move(reader); }

    // Thread-safe; called directly from the GUI thread.
    void cancel() { m_cancel.store(true, std::memory_order_relaxed); }

    ScanResult run(const ScanRequest &request);

    // true if `file` lies below one of `roots` (same volume, inside the folder).
    static bool isCovered(const MediaFile &file, const QList<ScanRoot> &roots);

    // true if a folder segment of `relativePath` is BDMV or VIDEO_TS.
    static bool isInsideDiscFolder(const QString &relativePath);

public slots:
    void scan(const ScanRequest &request);

signals:
    // percent -1 = indeterminate (discovering)
    void progress(int percent, int phase, int done, int total, const QString &currentFolder);
    void finished(const ScanResult &result);

private:
    struct Found
    {
        QString volumeId;
        QString relativePath;
        QString absolutePath;
        qint64 size = 0;
        QDateTime modified;
    };

    QList<Found> discover(const ScanRequest &request);
    void discoverRoot(const ScanRoot &root, const QStringList &filters, QList<Found> &out);
    static void classify(const QList<Found> &found, QHash<QString, MediaFile> &previous,
                         QList<MediaFile> &unchanged, QList<Found> &toRead, QSet<QString> &updatedKeys);
    QList<MediaFile> readParallel(const QList<Found> &files, const ScanRequest &request,
                                  const QHash<QString, MediaFile> &previous, ScanResult &result);
    MediaFile buildEntry(const Found &found, const std::optional<MediaFile> &info,
                         const MediaFile *previous) const;
    void finalize(const ScanRequest &request, QList<MediaFile> &read, QList<MediaFile> &unchanged,
                  QList<MediaFile> &vanished, const QSet<QString> &updatedKeys, ScanResult &result);
    bool cancelled() const { return m_cancel.load(std::memory_order_relaxed); }
    void reportDiscovery(int found, const QString &folder, bool force = false);

    static QString pathKey(const QString &volumeId, const QString &relativePath);

    Reader m_reader;
    std::atomic<bool> m_cancel{false};
    qint64 m_lastReportMs = 0;
};
