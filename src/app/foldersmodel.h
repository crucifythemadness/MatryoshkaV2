#pragma once

#include "libraryscanner.h"
#include "volumemonitor.h"
#include "volumeregistry.h"

#include <QAbstractListModel>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

// Scan folders for QML, one row per folder, enriched with the live state of
// its volume (online dot, current path, free space). Owns the VolumeRegistry
// (persisted to Paths::volumesFile()) and the VolumeMonitor.
class FoldersModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int onlineCount READ onlineCount NOTIFY statusChanged)
    // Machines whose network shares (with scan folders) are all offline:
    // [{ volumeId, host }] - the Media Center offers "Wake <host>" for them.
    Q_PROPERTY(QVariantList sleepingHosts READ sleepingHosts NOTIFY statusChanged)
    // How often drives are checked (config "scan.pollSeconds"), clamped to 2–30 s.
    Q_PROPERTY(int pollSeconds READ pollSeconds WRITE setPollSeconds NOTIFY pollSecondsChanged)

public:
    enum Role {
        VolumeIdRole = Qt::UserRole + 1,
        VolumeNameRole,     // user name, else label, else root
        VolumeLabelRole,
        UserNameRole,
        KindRole,           // "fixed" | "removable" | "network" | "unknown"
        RelativePathRole,
        PathRole,           // absolute path (current mount, else last known)
        OnlineRole,         // volume online AND folder exists
        VolumeOnlineRole,
        FreeBytesRole,      // -1 = unknown
        TotalBytesRole,
        HostNameRole,       // machine behind a network share, "" for local drives (Wake-on-LAN)
    };
    Q_ENUM(Role)

    explicit FoldersModel(QObject *parent = nullptr);
    ~FoldersModel() override;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return int(m_registry.folders().size()); }
    int onlineCount() const;
    int pollSeconds() const { return m_pollSeconds; }
    void setPollSeconds(int seconds);

    // Returns an empty string on success, otherwise a user-facing message.
    Q_INVOKABLE QString addFolder(const QUrl &folderUrl);
    Q_INVOKABLE void removeFolder(int row);
    // Points the folder to a new location (e.g. now a network share); its
    // library entries move along (folderRemapped). Returns "" or an error text.
    Q_INVOKABLE QString remapFolder(int row, const QUrl &folderUrl);
    Q_INVOKABLE bool renameVolume(const QString &volumeId, const QString &name);
    Q_INVOKABLE void refresh();

    // Wake-on-LAN: { host, mac, ip, learned, learnedAt, shareName, path } of the
    // machine behind a network volume.
    Q_INVOKABLE QVariantMap hostInfo(const QString &volumeId) const;
    // A MAC typed in by the user. Returns "" or an error text.
    Q_INVOKABLE QString setHostMac(const QString &host, const QString &macText);
    QVariantList sleepingHosts() const;

    const VolumeRegistry &registry() const { return m_registry; }
    const VolumeMonitor &monitor() const { return m_monitor; }

    // Reachable scan folders as scan roots; optionally only those of one
    // volume, or one specific folder.
    QList<ScanRoot> scanRoots(const QString &volumeId = QString(), const QString &relativePath = QString()) const;
    QString volumeName(const QString &volumeId) const;
    bool isVolumeOnline(const QString &volumeId) const { return m_monitor.isOnline(volumeId); }
    // Current mount root, or the last known one while offline.
    QString volumeRoot(const QString &volumeId) const;
    bool firstProbeDone() const { return m_firstProbeDone; }

signals:
    void countChanged();
    void statusChanged();
    void pollSecondsChanged();
    void probeCompleted();
    // Only after the first probe: a known volume went from offline to online.
    void volumeCameOnline(const QString &volumeId);
    void folderRemoved(const QString &volumeId, const QString &relativePath);
    void folderRemapped(const QString &oldVolumeId, const QString &oldRelativePath,
                        const QString &newVolumeId, const QString &newRelativePath);

private:
    void onMonitorUpdated();
    void detectTransitions();
    void persist();
    void syncMonitor();
    void learnMacs();
    void storeLearnedMac(const QString &host, const QString &ip, const QString &mac);
    QString displayPath(const ScanFolder &folder, const VolumeRecord &volume) const;

    VolumeRegistry m_registry;
    VolumeMonitor m_monitor;
    QString m_filePath;
    QSet<QString> m_onlineVolumes;
    QSet<QString> m_macLookups;         // hosts already looked up this session
    int m_pollSeconds = 5;
    bool m_firstProbeDone = false;
};
