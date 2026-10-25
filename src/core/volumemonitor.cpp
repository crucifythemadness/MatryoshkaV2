#include "volumemonitor.h"

#include <QDir>
#include <QEventLoop>
#include <QFileInfo>
#include <QHostInfo>
#include <QStorageInfo>
#include <QTcpSocket>
#include <QtConcurrent/QtConcurrentRun>

#include <memory>
#include <vector>

namespace {

// SMB, NFS, sshfs, WebDAV. A sleeping or switched-off server answers on none.
const QList<quint16> kSharePorts{445, 139, 2049, 22, 443, 80};
constexpr int kHostCheckTimeoutMs = 1500;

QHostAddress resolve(const QString &host)
{
    QHostAddress address(host);
    if (!address.isNull())
        return address;
    const QList<QHostAddress> found = QHostInfo::fromName(host).addresses();
    for (const QHostAddress &a : found) {
        if (a.protocol() == QAbstractSocket::IPv4Protocol)
            return a;
    }
    return found.isEmpty() ? QHostAddress() : found.first();
}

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

// hostDown: the server failed the TCP check. Touching its share would block in
// the SMB/NFS client for up to a minute, so it is offline without asking.
VolumeStatus probeOne(const VolumeRecord &rec, const QHash<QString, VolumeIdentity> &mounted, bool hostDown)
{
    VolumeStatus status;
    status.identity.id = rec.id;
    if (hostDown)
        return status;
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

void VolumeMonitor::setInterval(int intervalMs)
{
    m_timer.setInterval(intervalMs);
}

void VolumeMonitor::refreshNow()
{
    if (m_watcher.isRunning()) {
        m_rerun = true; // inputs may have changed; probe again once this one ends
        return;
    }
    m_watcher.setFuture(QtConcurrent::run(&VolumeMonitor::probe, m_volumes, m_folders, m_trustedHosts));
}

void VolumeMonitor::onProbeFinished()
{
    m_result = m_watcher.result();
    m_trustedHosts.unite(m_result.answeringHosts);
    emit updated();
    if (m_rerun) {
        m_rerun = false;
        refreshNow();
    }
}

ProbeResult VolumeMonitor::probe(const QList<VolumeRecord> &volumes, const QList<ScanFolder> &folders,
                                 const QSet<QString> &trustedHosts)
{
    QHash<QString, VolumeIdentity> mounted;
    for (const VolumeIdentity &v : VolumeId::mounted())
        mounted.insert(v.id, v);

    QStringList hosts;
    for (const VolumeRecord &rec : volumes) {
        const QString host = VolumeId::networkHost(rec.id);
        if (!host.isEmpty() && !hosts.contains(host))
            hosts.append(host);
    }
    ProbeResult result;
    result.answeringHosts = reachableHosts(hosts, kSharePorts, kHostCheckTimeoutMs);

    for (const VolumeRecord &rec : volumes) {
        const QString host = VolumeId::networkHost(rec.id);
        const bool hostDown = trustedHosts.contains(host) && !result.answeringHosts.contains(host);
        result.volumes.insert(rec.id, probeOne(rec, mounted, hostDown));
    }

    for (const ScanFolder &f : folders) {
        const VolumeStatus status = result.volumes.value(f.volumeId);
        if (status.online
            && QFileInfo(VolumeId::absolutePath(status.identity.mountRoot, f.relativePath)).isDir())
            result.reachableFolders.insert(folderKey(f.volumeId, f.relativePath));
    }
    return result;
}

QSet<QString> VolumeMonitor::reachableHosts(const QStringList &hosts, const QList<quint16> &ports, int timeoutMs)
{
    // A local event loop rather than waitForConnected() one socket after the
    // other: Windows retries a refused port for ~2 s, which would use up the
    // deadline before the open port behind it is looked at.
    QEventLoop loop;
    QSet<QString> reachable;
    std::vector<std::unique_ptr<QTcpSocket>> sockets;
    int pending = 0;
    const auto done = [&]() {
        if (--pending == 0 || reachable.size() == hosts.size())
            loop.quit();
    };
    for (const QString &host : hosts) {
        const QHostAddress address = resolve(host);
        if (address.isNull())
            continue;
        for (const quint16 port : ports) {
            auto socket = std::make_unique<QTcpSocket>();
            QTcpSocket *s = socket.get();
            QObject::connect(s, &QTcpSocket::connected, &loop, [&, s, host]() {
                s->disconnect(&loop); // a later error must not count it twice
                reachable.insert(host);
                done();
            });
            QObject::connect(socket.get(), &QTcpSocket::errorOccurred, &loop, done);
            socket->connectToHost(address, port);
            sockets.push_back(std::move(socket));
            ++pending;
        }
    }
    if (pending > 0) {
        QTimer::singleShot(timeoutMs, &loop, &QEventLoop::quit);
        loop.exec();
    }
    for (const auto &socket : sockets) {
        socket->disconnect(&loop);
        socket->abort();
    }
    return reachable;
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
