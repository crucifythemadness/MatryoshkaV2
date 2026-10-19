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
};

// Periodically resolves the known volumes to their current mount roots and
// reads free space. Probing runs on the global thread pool (network shares can
// block for many seconds); only one probe is in flight at any time.
class VolumeMonitor : public QObject
{
    Q_OBJECT
public:
    explicit VolumeMonitor(QObject *parent = nullptr);

    void setKnown(const QList<VolumeRecord> &volumes, const QList<ScanFolder> &folders);
    void start(int intervalMs = 10000);
    void refreshNow();

    const ProbeResult &result() const { return m_result; }
    bool isOnline(const QString &volumeId) const;
    bool isFolderReachable(const QString &volumeId, const QString &relativePath) const;
    QString mountRoot(const QString &volumeId) const;

    static QString folderKey(const QString &volumeId, const QString &relativePath);
    // The probe itself; public for tests.
    static ProbeResult probe(const QList<VolumeRecord> &volumes, const QList<ScanFolder> &folders);

signals:
    void updated();

private:
    void onProbeFinished();

    QTimer m_timer;
    QFutureWatcher<ProbeResult> m_watcher;
    QList<VolumeRecord> m_volumes;
    QList<ScanFolder> m_folders;
    ProbeResult m_result;
    bool m_rerun = false;
};
