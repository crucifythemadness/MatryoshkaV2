#include "libraryscanner.h"

#include "duplicatedetector.h"
#include "titleparser.h"
#include "volumeid.h"

#include <QDateTime>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QRegularExpression>
#include <QThreadPool>
#include <QTimeZone>
#include <QUuid>
#include <QtConcurrent/QtConcurrentMap>

namespace {
QElapsedTimer &monotonicClock()
{
    static QElapsedTimer timer;
    if (!timer.isValid())
        timer.start();
    return timer;
}
} // namespace

QStringList defaultScanExtensions()
{
    return {QStringLiteral("mkv"), QStringLiteral("mp4"), QStringLiteral("m4v"), QStringLiteral("m2ts"),
            QStringLiteral("mts"), QStringLiteral("ts"), QStringLiteral("webm")};
}

LibraryScanner::LibraryScanner(QObject *parent)
    : QObject(parent)
{
    qRegisterMetaType<ScanRequest>();
    qRegisterMetaType<ScanResult>();
}

QString LibraryScanner::pathKey(const QString &volumeId, const QString &relativePath)
{
#ifdef Q_OS_WIN
    return volumeId + QLatin1Char('|') + relativePath.toLower();
#else
    return volumeId + QLatin1Char('|') + relativePath;
#endif
}

bool LibraryScanner::isCovered(const MediaFile &file, const QList<ScanRoot> &roots)
{
    for (const ScanRoot &root : roots)
        if (root.volumeId == file.volumeId && VolumeId::isInside(root.relativePath, file.relativePath))
            return true;
    return false;
}

// A Blu-ray or DVD folder holds menus, extras and playlists as numbered
// streams (00001.m2ts, VTS_01_1.vob), not single movies. Listing them would
// flood the library with nameless entries; whole-disc support is a later
// feature. Covers AVCHD camera folders (AVCHD/BDMV/STREAM) as well.
bool LibraryScanner::isInsideDiscFolder(const QString &relativePath)
{
    const QStringList parts = relativePath.split(QRegularExpression(QStringLiteral("[/\\\\]")), Qt::SkipEmptyParts);
    for (qsizetype i = 0; i + 1 < parts.size(); ++i) // the last part is the file name
        if (parts[i].compare(QLatin1String("BDMV"), Qt::CaseInsensitive) == 0
            || parts[i].compare(QLatin1String("VIDEO_TS"), Qt::CaseInsensitive) == 0)
            return true;
    return false;
}

void LibraryScanner::scan(const ScanRequest &request)
{
    emit finished(run(request));
}

// ── Phase 1: discover ────────────────────────────────────────────────────

void LibraryScanner::reportDiscovery(int found, const QString &folder, bool force)
{
    const qint64 now = monotonicClock().elapsed();
    if (!force && now - m_lastReportMs < 100) // ~10 updates per second are enough
        return;
    m_lastReportMs = now;
    emit progress(-1, Discovering, found, 0, folder);
}

void LibraryScanner::discoverRoot(const ScanRoot &root, const QStringList &filters, QList<Found> &out)
{
    const QString rootPath = VolumeId::absolutePath(root.mountRoot, root.relativePath);
    QDirIterator it(rootPath, filters, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
    while (it.hasNext() && !cancelled()) {
        const QFileInfo info = it.nextFileInfo();
        Found f;
        f.volumeId = root.volumeId;
        f.relativePath = VolumeId::relativePath(root.mountRoot, info.absoluteFilePath());
        if (f.relativePath.isEmpty() || isInsideDiscFolder(f.relativePath))
            continue;
        f.absolutePath = info.absoluteFilePath();
        f.size = info.size();
        f.modified = info.lastModified(QTimeZone::UTC);
        out.append(f);
        reportDiscovery(int(out.size()), info.absolutePath());
    }
}

QList<LibraryScanner::Found> LibraryScanner::discover(const ScanRequest &request)
{
    QStringList filters;
    for (const QString &ext : request.extensions)
        filters << QStringLiteral("*.") + ext.trimmed().remove(QLatin1Char('.'));
    QList<Found> found;
    for (const ScanRoot &root : request.roots) {
        if (cancelled())
            break;
        reportDiscovery(int(found.size()), VolumeId::absolutePath(root.mountRoot, root.relativePath), true);
        discoverRoot(root, filters, found);
    }
    return found;
}

// ── Phase 3: read ────────────────────────────────────────────────────────

MediaFile LibraryScanner::buildEntry(const Found &found, const std::optional<MediaFile> &info,
                                     const MediaFile *previous) const
{
    MediaFile f = info.value_or(MediaFile{});
    f.volumeId = found.volumeId;
    f.relativePath = found.relativePath;
    f.sizeBytes = found.size;
    f.modified = found.modified;
    f.scannedAt = QDateTime::currentDateTimeUtc();
    if (previous) {
        f.copyUserStateFrom(*previous);
    } else {
        f.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        f.addedAt = f.scannedAt;
    }
    // After the user state, so a kind forced via "Fix match" is respected.
    TitleParser::applyTo(f);
    return f;
}

QList<MediaFile> LibraryScanner::readParallel(const QList<Found> &files, const ScanRequest &request,
                                              const QHash<QString, MediaFile> &previous, ScanResult &result)
{
    bool anyNetwork = false;
    for (const ScanRoot &r : request.roots)
        anyNetwork |= r.network;
    QThreadPool pool;
    pool.setMaxThreadCount(qBound(1, anyNetwork ? request.networkThreads : request.threads, kMaxThreads));

    const Reader reader = m_reader ? m_reader : Reader([opts = request.mediaInfo](const QString &path) {
        return MediaInfoReader::read(path, opts);
    });
    auto readOne = [&](const Found &f) {
        const auto it = previous.constFind(pathKey(f.volumeId, f.relativePath));
        return buildEntry(f, reader(f.absolutePath), it != previous.constEnd() ? &it.value() : nullptr);
    };

    QList<MediaFile> out;
    out.reserve(files.size());
    emit progress(0, Reading, 0, int(files.size()), QString());
    for (qsizetype i = 0; i < files.size() && !cancelled(); i += kChunkSize) {
        const QList<Found> chunk = files.mid(i, kChunkSize);
        out.append(QtConcurrent::blockingMapped<QList<MediaFile>>(&pool, chunk, readOne));
        const int done = int(out.size());
        emit progress(done * 92 / int(files.size()), Reading, done, int(files.size()),
                      QFileInfo(chunk.last().absolutePath).absolutePath());
    }
    for (const MediaFile &f : std::as_const(out))
        result.withoutMediaInfo += f.hasMediaInfo ? 0 : 1;
    return out;
}

// ── Orchestration ────────────────────────────────────────────────────────

// Phase 2: files with the same path, size and mtime as last time are reused
// (moved out of `previous`); everything else is read again.
void LibraryScanner::classify(const QList<Found> &found, QHash<QString, MediaFile> &previous,
                              QList<MediaFile> &unchanged, QList<Found> &toRead,
                              QSet<QString> &updatedKeys)
{
    for (const Found &f : found) {
        const QString key = pathKey(f.volumeId, f.relativePath);
        const auto it = previous.constFind(key);
        if (it == previous.constEnd()) {
            toRead.append(f);
        } else if (it->sizeBytes == f.size && it->modified == f.modified) {
            unchanged.append(previous.take(key));
        } else {
            toRead.append(f);
            updatedKeys.insert(key);
        }
    }
}

ScanResult LibraryScanner::run(const ScanRequest &request)
{
    m_cancel.store(false);
    ScanResult result;
    const QList<Found> found = discover(request);
    reportDiscovery(int(found.size()), QString(), true);

    QHash<QString, MediaFile> previous;
    for (const MediaFile &f : request.existing)
        if (isCovered(f, request.roots))
            previous.insert(pathKey(f.volumeId, f.relativePath), f);

    QList<MediaFile> unchanged;
    QList<Found> toRead;
    QSet<QString> updatedKeys;
    classify(found, previous, unchanged, toRead, updatedKeys);

    QList<MediaFile> read;
    if (!cancelled())
        read = readParallel(toRead, request, previous, result);
    if (cancelled()) {
        result.cancelled = true;
        return result;
    }
    for (const QString &key : std::as_const(updatedKeys))
        previous.remove(key);
    QList<MediaFile> vanished = previous.values(); // under a scanned root, but gone
    finalize(request, read, unchanged, vanished, updatedKeys, result);
    return result;
}

// Phase 4: new vs. updated, moved-file matching, assemble the full library.
void LibraryScanner::finalize(const ScanRequest &request, QList<MediaFile> &read, QList<MediaFile> &unchanged,
                              QList<MediaFile> &vanished, const QSet<QString> &updatedKeys, ScanResult &result)
{
    emit progress(95, Finalizing, 0, 0, QString());
    QList<MediaFile> added;
    QList<MediaFile> updated;
    for (MediaFile &f : read)
        (updatedKeys.contains(pathKey(f.volumeId, f.relativePath)) ? updated : added).append(std::move(f));

    result.moved = DuplicateDetector::matchMoved(vanished, added);
    result.added = int(added.size()) - result.moved;
    result.updated = int(updated.size());
    result.removed = int(vanished.size());
    result.unchanged = int(unchanged.size());

    for (const MediaFile &f : request.existing)
        if (!isCovered(f, request.roots))
            result.files.append(f); // offline / not scanned: untouched
    result.files << unchanged << updated << added;
    emit progress(100, Finalizing, 0, 0, QString());
}
