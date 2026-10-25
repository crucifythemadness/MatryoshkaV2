#pragma once

#include "volumeid.h"
#include "volumeregistry.h"

#include <QFutureWatcher>
#include <QHash>
#include <QObject>
#include <QSet>
#include <QTimer>

// Live state of one known volume, produced by a background probe.
struct VolumeStatus
{
    VolumeIdentity identity;   // id always set; mountRoot/label only when online
    bool online = false;
    qint64 totalBytes = -1;    // -1 = unknown / not reported
    qint64 freeBytes = -1;
};

struct ProbeResult
{
    QHash<QString, VolumeStatus> volumes;   // by volume id
    QSet<QString> reachableFolders;         // "volumeId|relativePath" of existing folders
    QSet<QString> answeringHosts;           // network hosts that passed the TCP check
};

// Periodically resolves the known volumes to their current mount roots and
// reads free space. Probing runs on the global thread pool (network shares can
// block for many seconds); only one probe is in flight at any time. Network
// hosts get a short TCP check first, so a vanished server is reported offline
// at once instead of after the SMB/NFS client's own timeout.
class VolumeMonitor : public QObject
{
    Q_OBJECT
public:
    explicit VolumeMonitor(QObject *parent = nullptr);

    void setKnown(const QList<VolumeRecord> &volumes, const QList<ScanFolder> &folders);
    void start(int intervalMs = 5000);
    void setInterval(int intervalMs);
    // Hosts known from earlier sessions to answer the TCP check.
    void addTrustedHosts(const QSet<QString> &hosts) { m_trustedHosts.unite(hosts); }
    void refreshNow();

    const ProbeResult &result() const { return m_result; }
    bool isOnline(const QString &volumeId) const;
    bool isFolderReachable(const QString &volumeId, const QString &relativePath) const;
    QString mountRoot(const QString &volumeId) const;

    static QString folderKey(const QString &volumeId, const QString &relativePath);
    // The probe itself; public for tests. A host in trustedHosts that fails the
    // TCP check is offline without touching its shares. Other hosts (never seen
    // answering, e.g. sshfs on an unusual port) still get the file-system check.
    static ProbeResult probe(const QList<VolumeRecord> &volumes, const QList<ScanFolder> &folders,
                             const QSet<QString> &trustedHosts = {});
    // Blocking: the hosts that accept a TCP connection on any of the ports
    // within timeoutMs (one deadline for all hosts, not one per host).
    static QSet<QString> reachableHosts(const QStringList &hosts, const QList<quint16> &ports, int timeoutMs);

signals:
    void updated();

private:
    void onProbeFinished();

    QTimer m_timer;
    QFutureWatcher<ProbeResult> m_watcher;
    QList<VolumeRecord> m_volumes;
    QList<ScanFolder> m_folders;
    ProbeResult m_result;
    QSet<QString> m_trustedHosts;   // answered the TCP check at least once
    bool m_rerun = false;
};
