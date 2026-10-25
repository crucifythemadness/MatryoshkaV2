#pragma once

#include <QList>
#include <QString>
#include <QtGlobal>

// Identifies volumes (drives, partitions, network shares) independently of the
// drive letter / mount point they currently use. Every library file is stored
// as volume ID + relative path, so a disk that shows up as E: today and F:
// tomorrow (or /media/a vs. /media/b) is still recognised, and files on a
// disconnected disk stay searchable as "offline".
//
// ID formats (identical on Windows and Linux where the filesystem allows it):
//   ser:1A2B3C4D       NTFS / FAT / exFAT volume serial (Windows serial number;
//                      on Linux the low 32 bits of the filesystem UUID)
//   uuid:<uuid>        other filesystems (ext4, btrfs, xfs, ...) on Linux
//   net:server/share   network shares (SMB/CIFS, NFS), lower case
//   dev:<device>       last-resort fallback (not stable across reboots)

enum class VolumeKind { Unknown, Fixed, Removable, Network };

struct VolumeIdentity
{
    QString id;
    VolumeKind kind = VolumeKind::Unknown;
    QString label;      // filesystem label or share name
    QString mountRoot;  // current root, '/' separators, trailing '/' ("E:/", "//nas/films/", "/media/x/")
    QString fsType;

    bool isValid() const { return !id.isEmpty(); }
};

namespace VolumeId {

// ── Platform backend (volumeid_win.cpp / volumeid_linux.cpp) ─────────────

// Identifies the volume containing `absolutePath`. May touch the device, so
// callers on the GUI thread should only pass paths that are known reachable.
VolumeIdentity identify(const QString &absolutePath);

// All currently mounted volumes. Does not perform I/O on network servers.
QList<VolumeIdentity> mounted();

// ── Portable helpers (volumeid.cpp) ──────────────────────────────────────

QString serialId(quint32 serial);
// Maps a Linux filesystem UUID to an ID; NTFS/FAT/exFAT become ser:XXXXXXXX
// so the same disk gets the same ID as on Windows.
QString idFromFilesystemUuid(const QString &uuid, const QString &fsType);
// "\\NAS\Films", "//nas/films/", "nas:/export/films" -> "net:nas/films" etc.
QString networkId(const QString &shareRoot);
// The machine behind a network volume: "net:nas/films" -> "nas",
// "net:user@host/x" -> "host"; "" for local volumes.
QString networkHost(const QString &volumeId);
bool isNetworkFsType(const QString &fsType);

QString normalizedRoot(const QString &root);  // '/' separators + trailing '/'
// Relative path of `absolutePath` below `mountRoot` ('/' separators, no
// leading '/'); empty if the path is the root itself. Returns a null QString
// if the path is not below the root.
QString relativePath(const QString &mountRoot, const QString &absolutePath);
QString absolutePath(const QString &mountRoot, const QString &relativePath);

// Relative-path comparisons (case-insensitive on Windows).
bool samePath(const QString &a, const QString &b);
bool isInside(const QString &parent, const QString &child); // child below or equal to parent

QString kindName(VolumeKind kind);
VolumeKind kindFromName(const QString &name);

} // namespace VolumeId
