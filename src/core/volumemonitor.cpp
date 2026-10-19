#include "volumemonitor.h"

#include <QDir>
#include <QFileInfo>
#include <QStorageInfo>
#include <QtConcurrent/QtConcurrentRun>

namespace {

// Network shares that are not mapped to a drive letter / not mounted are not in
// VolumeId::mounted(); a UNC share root is still reachable directly.
bool tryUncRoot(const VolumeRecord &rec, VolumeStatus &status)
{
    if (rec.kind != VolumeKind::Network || !rec.lastMountRoot.startsWith(QLatin1String("//")))
        return false;
    if (!QFileInfo(rec.lastMountRoot).isDir())
        return false;
    status.identity.mountRoot = rec.lastMountRoot;
    status.identity.kind = VolumeKind::Network;
    status.identity.label = rec.label;
    return true;
}

void readSpace(VolumeStatus &status)
{
    const QStorageInfo st(status.identity.mountRoot);
    if (st.isValid() && st.isReady() && st.bytesTotal() > 0) {
        status.totalBytes = st.bytesTotal();
        status.freeBytes = st.bytesAvailable();
    }
}

VolumeStatus probeOne(const VolumeRecord &rec, const QHash<QString, VolumeIdentity> &mounted)
{
    VolumeStatus status;
    status.identity.id = rec.id;
    const auto it = mounted.constFind(rec.id);
    if (it != mounted.constEnd()) {
        status.identity = it.value();
        // A mapped network drive can exist while its server is unreachable.
        status.online = rec.kind != VolumeKind::Network || QFileInfo(status.identity.mountRoot).isDir();
    } else {
        status.online = tryUncRoot(rec, status);
    }
    if (status.online)
        readSpace(status);
    return status;
}

} // namespace

VolumeMonitor::VolumeMonitor(QObject *parent)
    : QObject(parent)
{
    connect(&m_timer, &QTimer::timeout, this, &VolumeMonitor::refreshNow);
    connect(&m_watcher, &QFutureWatcher<ProbeResult>::finished, this, &VolumeMonitor::onProbeFinished);
}

void VolumeMonitor::setKnown(const QList<VolumeRecord> &volumes, const QList<ScanFolder> &folders)
{
    m_volumes = volumes;
    m_folders = folders;
}

void VolumeMonitor::start(int intervalMs)
{
    m_timer.start(intervalMs);
    refreshNow();
}

void VolumeMonitor::refreshNow()
{
    if (m_watcher.isRunning()) {
        m_rerun = true; // inputs may have changed; probe again once this one ends
        return;
    }
    m_watcher.setFuture(QtConcurrent::run(&VolumeMonitor::probe, m_volumes, m_folders));
}

void VolumeMonitor::onProbeFinished()
{
    m_result = m_watcher.result();
    emit updated();
    if (m_rerun) {
        m_rerun = false;
        refreshNow();
    }
}

ProbeResult VolumeMonitor::probe(const QList<VolumeRecord> &volumes, const QList<ScanFolder> &folders)
{
    QHash<QString, VolumeIdentity> mounted;
    for (const VolumeIdentity &v : VolumeId::mounted())
        mounted.insert(v.id, v);

    ProbeResult result;
    for (const VolumeRecord &rec : volumes)
        result.volumes.insert(rec.id, probeOne(rec, mounted));

    for (const ScanFolder &f : folders) {
        const VolumeStatus status = result.volumes.value(f.volumeId);
        if (status.online
            && QFileInfo(VolumeId::absolutePath(status.identity.mountRoot, f.relativePath)).isDir())
            result.reachableFolders.insert(folderKey(f.volumeId, f.relativePath));
    }
    return result;
}

bool VolumeMonitor::isOnline(const QString &volumeId) const
{
    return m_result.volumes.value(volumeId).online;
}

bool VolumeMonitor::isFolderReachable(const QString &volumeId, const QString &relativePath) const
{
    return m_result.reachableFolders.contains(folderKey(volumeId, relativePath));
}

QString VolumeMonitor::mountRoot(const QString &volumeId) const
{
    const VolumeStatus s = m_result.volumes.value(volumeId);
    return s.online ? s.identity.mountRoot : QString();
}

QString VolumeMonitor::folderKey(const QString &volumeId, const QString &relativePath)
{
    return volumeId + QLatin1Char('|') + relativePath;
}
