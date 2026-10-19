// Linux backend of VolumeId: filesystem UUIDs from /dev/disk/by-uuid for block
// devices, the mount source ("//nas/films", "nas:/export") for network mounts.
#include "volumeid.h"

#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QStorageInfo>

namespace VolumeId {

namespace {

// canonical device path ("/dev/sdb1") -> filesystem UUID
QHash<QString, QString> uuidByDevice()
{
    QHash<QString, QString> map;
    const QDir dir(QStringLiteral("/dev/disk/by-uuid"));
    const QFileInfoList links = dir.entryInfoList(QDir::Files | QDir::System | QDir::NoDotAndDotDot);
    for (const QFileInfo &link : links)
        map.insert(QFileInfo(link.absoluteFilePath()).canonicalFilePath(), link.fileName());
    return map;
}

VolumeKind localKind(const QString &root)
{
    static const QStringList removablePrefixes{
        QStringLiteral("/media/"), QStringLiteral("/run/media/"), QStringLiteral("/mnt/")};
    for (const QString &prefix : removablePrefixes)
        if (root.startsWith(prefix))
            return VolumeKind::Removable;
    return VolumeKind::Fixed;
}

QString localId(const QStorageInfo &st, const QHash<QString, QString> &uuids)
{
    const QString device = QString::fromLocal8Bit(st.device());
    const QString uuid = uuids.value(QFileInfo(device).canonicalFilePath());
    if (uuid.isEmpty())
        return QStringLiteral("dev:") + device;
    QString id = idFromFilesystemUuid(uuid, QString::fromLatin1(st.fileSystemType()));
    // btrfs subvolumes share one UUID but are mounted at different roots.
    const QString subvolume = QString::fromLocal8Bit(st.subvolume());
    if (!subvolume.isEmpty() && subvolume != QLatin1String("/"))
        id += QLatin1Char('@') + subvolume;
    return id;
}

VolumeIdentity fromStorage(const QStorageInfo &st, const QHash<QString, QString> &uuids)
{
    VolumeIdentity v;
    v.fsType = QString::fromLatin1(st.fileSystemType());
    v.mountRoot = normalizedRoot(st.rootPath());
    v.label = st.name();
    const QString device = QString::fromLocal8Bit(st.device());
    if (isNetworkFsType(v.fsType)) {
        v.id = networkId(device);
        v.kind = VolumeKind::Network;
        if (v.label.isEmpty())
            v.label = device.section(QLatin1Char('/'), -1);
    } else {
        v.id = localId(st, uuids);
        v.kind = localKind(v.mountRoot);
    }
    return v;
}

} // namespace

VolumeIdentity identify(const QString &absolutePath)
{
    const QStorageInfo st(absolutePath);
    if (!st.isValid())
        return {};
    return fromStorage(st, uuidByDevice());
}

QList<VolumeIdentity> mounted()
{
    const QHash<QString, QString> uuids = uuidByDevice();
    QList<VolumeIdentity> result;
    const QList<QStorageInfo> volumes = QStorageInfo::mountedVolumes();
    for (const QStorageInfo &st : volumes) {
        if (!st.isValid() || !st.isReady())
            continue;
        const QString device = QString::fromLocal8Bit(st.device());
        if (!device.startsWith(QLatin1String("/dev/"))
            && !isNetworkFsType(QString::fromLatin1(st.fileSystemType())))
            continue; // pseudo filesystems (tmpfs, proc, overlay, ...)
        result.append(fromStorage(st, uuids));
    }
    return result;
}

} // namespace VolumeId
