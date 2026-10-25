#pragma once

#include "volumeid.h"

#include <QDateTime>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QSet>
#include <QString>

// A volume MatryoshkaV2 has seen at least once (persisted, so it can be shown
// while offline).
struct VolumeRecord
{
    QString id;
    VolumeKind kind = VolumeKind::Unknown;
    QString label;          // filesystem label / share name
    QString userName;       // user-editable, e.g. "Black WD 4TB"
    QString lastMountRoot;  // where it was mounted last time
    QString fsType;
    qint64 totalBytes = -1; // last known, -1 = unknown
    qint64 freeBytes = -1;
    QDateTime lastSeen;

    QString displayName() const;
};

// A machine providing network shares (VolumeId::networkHost), for Wake-on-LAN.
// Shared by all its shares, so it survives re-maps between them.
struct HostRecord
{
    QString mac;            // "AA:BB:CC:DD:EE:FF"
    QString ip;             // last known IPv4 address
    QDateTime learnedAt;    // invalid = entered by the user
    // Answered VolumeMonitor's TCP check once, so its silence means "offline"
    // even right after start-up (no 20–60 s wait on a sleeping share).
    bool portCheck = false;
};

// A folder the user asked to scan, stored relative to its volume.
struct ScanFolder
{
    QString volumeId;
    QString relativePath;   // '/' separators, empty = volume root
    QDateTime addedAt;
};

// Known volumes + scan folders, persisted as JSON (Paths::volumesFile()).
// Plain value class; FoldersModel wraps it for QML.
class VolumeRegistry
{
public:
    enum class AddResult { Added, AlreadyPresent, InsideExisting, Invalid };
    enum class RemapResult { Remapped, Merged, Unchanged, Invalid };

    // Adds `relativePath` on `volume`. Folders already inside the new one are
    // absorbed (removed), because the new folder covers them.
    AddResult addFolder(const VolumeIdentity &volume, const QString &relativePath);
    void removeFolder(int index);           // also drops volumes no folder uses
    // Points folder `index` to a new location (e.g. a local disk that is a
    // network share on this machine). It keeps its row and addedAt. Folders at
    // or inside the target are absorbed (Merged if one was the target itself);
    // a target inside another folder drops the record, as that folder covers it.
    // A drive name the user gave the old volume moves to the new one, if that
    // drive was not known before (a known drive keeps its own name).
    RemapResult remapFolder(int index, const VolumeIdentity &target, const QString &relativePath);
    const QList<ScanFolder> &folders() const { return m_folders; }

    const QList<VolumeRecord> &volumes() const { return m_volumes; }
    const VolumeRecord *volume(const QString &id) const;
    bool setUserName(const QString &volumeId, const QString &name);
    const HostRecord *host(const QString &name) const;
    // `learned`: found automatically (ARP) rather than typed in. Returns true if changed.
    bool setHostMac(const QString &name, const QString &mac, const QString &ip, bool learned);
    // Returns true if the flag was not set before.
    bool setHostPortCheck(const QString &name);
    QSet<QString> portCheckHosts() const;
    // Records that the volume is mounted at `identity.mountRoot` right now.
    // Returns true if something worth persisting (root/label/kind) changed.
    bool markSeen(const VolumeIdentity &identity, qint64 totalBytes, qint64 freeBytes);

    QJsonObject toJson() const;
    static VolumeRegistry fromJson(const QJsonObject &json);
    bool load(const QString &path);
    bool save(const QString &path) const;

private:
    VolumeRecord *findVolume(const QString &id);
    void upsertVolume(const VolumeIdentity &identity);
    void pruneVolumes();                    // also drops hosts no volume uses
    QJsonObject hostsToJson() const;

    QList<VolumeRecord> m_volumes;
    QList<ScanFolder> m_folders;
    QHash<QString, HostRecord> m_hosts;
};
