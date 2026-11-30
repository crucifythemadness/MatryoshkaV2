#include "scancontroller.h"

#include "appconfig.h"
#include "foldersmodel.h"
#include "librarymodel.h"
#include "volumeid.h"

#include <QDir>
#include <QJsonArray>

ScanController::ScanController(QObject *parent)
    : QObject(parent)
    , m_thread(new QThread)
    , m_scanner(new LibraryScanner)
{
    m_scanner->moveToThread(m_thread);
    connect(m_thread, &QThread::finished, m_scanner, &QObject::deleteLater);
    connect(this, &ScanController::requestScan, m_scanner, &LibraryScanner::scan, Qt::QueuedConnection);
    connect(m_scanner, &LibraryScanner::progress, this, &ScanController::onProgress, Qt::QueuedConnection);
    connect(m_scanner, &LibraryScanner::finished, this, &ScanController::onFinished, Qt::QueuedConnection);
    m_thread->setObjectName(QStringLiteral("LibraryScanner"));
    m_thread->start();
}

ScanController::~ScanController()
{
    m_scanner->cancel();
    m_thread->quit();
    // A MediaInfo read on a dead network share can block far longer than the
    // cancel checks; never destroy a running QThread - leak it instead.
    if (m_thread->wait(5000))
        delete m_thread;
}

void ScanController::setFolders(FoldersModel *folders)
{
    if (m_folders == folders)
        return;
    if (m_folders)
        disconnect(m_folders, nullptr, this, nullptr);
    m_folders = folders;
    if (m_folders) {
        connect(m_folders, &FoldersModel::probeCompleted, this, &ScanController::onProbeCompleted);
        connect(m_folders, &FoldersModel::volumeCameOnline, this, &ScanController::onVolumeCameOnline);
    }
    emit wiringChanged();
}

// ── Requests ─────────────────────────────────────────────────────────────

void ScanController::scanAll()
{
    if (!m_folders)
        return;
    const QList<ScanRoot> roots = m_folders->scanRoots();
    if (roots.isEmpty()) {
        emit message(m_folders->count() == 0 ? tr("Add a scan folder first.")
                                             : tr("None of the scan folders is online."), true);
        return;
    }
    enqueue(roots);
}

void ScanController::scanVolume(const QString &volumeId)
{
    if (m_folders)
        enqueue(m_folders->scanRoots(volumeId));
}

void ScanController::scanFolder(const QString &volumeId, const QString &relativePath)
{
    if (!m_folders)
        return;
    const QList<ScanRoot> roots = m_folders->scanRoots(volumeId, relativePath);
    if (roots.isEmpty())
        emit message(tr("This folder is offline."), true);
    enqueue(roots);
}

void ScanController::cancel()
{
    if (!m_scanning)
        return;
    m_cancelRequested = true;
    m_pending.clear();
    m_scanner->cancel(); // atomic flag, safe across threads
}

void ScanController::enqueue(const QList<ScanRoot> &roots)
{
    for (const ScanRoot &r : roots) {
        const bool known = std::any_of(m_pending.cbegin(), m_pending.cend(), [&](const ScanRoot &p) {
            return p.volumeId == r.volumeId && VolumeId::samePath(p.relativePath, r.relativePath);
        });
        if (!known)
            m_pending.append(r);
    }
    if (!m_scanning)
        startNext();
}

void ScanController::startNext()
{
    if (m_pending.isEmpty() || !m_library)
        return;
    const ScanRequest request = buildRequest(m_pending);
    m_pending.clear();
    m_scanning = true;
    m_cancelRequested = false;
    m_percent = -1;
    m_phase = LibraryScanner::Discovering;
    m_done = m_total = 0;
    m_currentFolder.clear();
    emit scanningChanged();
    emit progressChanged();
    emit requestScan(request);
}

ScanRequest ScanController::buildRequest(const QList<ScanRoot> &roots) const
{
    ScanRequest r;
    r.roots = roots;
    r.existing = m_library->files();
    if (!m_config)
        return r;
    const QJsonObject scan = m_config->section(QStringLiteral("scan"));
    r.threads = scan.value(QStringLiteral("threads")).toInt(4);
    r.networkThreads = scan.value(QStringLiteral("networkThreads")).toInt(2);
    r.extensions.clear();
    for (const QJsonValue &v : scan.value(QStringLiteral("extensions")).toArray())
        if (!v.toString().trimmed().isEmpty())
            r.extensions << v.toString().trimmed().toLower();
    if (r.extensions.isEmpty())
        r.extensions = defaultScanExtensions();
    const QJsonObject mi = m_config->section(QStringLiteral("mediainfo"));
    r.mediaInfo.parseSpeed = MediaInfoReader::parseSpeedFromName(mi.value(QStringLiteral("parseSpeed")).toString());
    r.mediaInfo.readTrackTitles = mi.value(QStringLiteral("readTrackTitles")).toBool(true);
    return r;
}

// ── Worker feedback ──────────────────────────────────────────────────────

void ScanController::onProgress(int percent, int phase, int done, int total, const QString &folder)
{
    m_percent = percent;
    m_phase = phase;
    m_done = done;
    m_total = total;
    if (!folder.isEmpty())
        m_currentFolder = QDir::toNativeSeparators(folder);
    emit progressChanged();
}

void ScanController::onFinished(const ScanResult &result)
{
    m_scanning = false;
    if (result.cancelled || m_cancelRequested) {
        emit message(tr("Scan cancelled – the library was not changed."), false);
    } else if (m_library) {
        m_library->setFiles(result.files);
        emit message(summary(result), false);
        if (result.withoutMediaInfo > 0 && !MediaInfoReader::isAvailable())
            emit message(tr("MediaInfo was not found – resolution, codecs and tracks are missing. "
                            "See Settings › Scan & MediaInfo."), true);
    }
    emit scanningChanged();
    startNext();
}

QString ScanController::summary(const ScanResult &r) const
{
    QStringList parts;
    if (r.added) parts << tr("%n new", nullptr, r.added);
    if (r.updated) parts << tr("%n updated", nullptr, r.updated);
    if (r.moved) parts << tr("%n moved", nullptr, r.moved);
    if (r.removed) parts << tr("%n removed", nullptr, r.removed);
    if (parts.isEmpty())
        return tr("Scan finished – no changes (%n files checked).", nullptr, r.unchanged);
    return tr("Scan finished: %1.").arg(parts.join(QStringLiteral(", ")));
}

// ── Auto scan ────────────────────────────────────────────────────────────

bool ScanController::autoScanEnabled() const
{
    return m_config && m_config->section(QStringLiteral("scan")).value(QStringLiteral("autoScan")).toString()
                           == QLatin1String("startupAndOnline");
}

void ScanController::onProbeCompleted()
{
    if (m_startupScanDone)
        return;
    m_startupScanDone = true; // only the very first probe triggers the startup scan
    if (autoScanEnabled() && m_folders && !m_folders->scanRoots().isEmpty())
        enqueue(m_folders->scanRoots());
}

void ScanController::onVolumeCameOnline(const QString &volumeId)
{
    if (autoScanEnabled())
        scanVolume(volumeId);
}
