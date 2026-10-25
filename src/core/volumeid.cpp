#include "volumeid.h"

#include <QDir>
#include <QRegularExpression>
#include <QSet>

namespace VolumeId {

namespace {
Qt::CaseSensitivity pathCase()
{
#ifdef Q_OS_WIN
    return Qt::CaseInsensitive;
#else
    return Qt::CaseSensitive;
#endif
}

QString trimSlashes(QString path)
{
    while (path.startsWith(QLatin1Char('/')))
        path.remove(0, 1);
    while (path.endsWith(QLatin1Char('/')))
        path.chop(1);
    return path;
}
} // namespace

QString serialId(quint32 serial)
{
    return QStringLiteral("ser:") + QStringLiteral("%1").arg(serial, 8, 16, QLatin1Char('0')).toUpper();
}

QString idFromFilesystemUuid(const QString &uuid, const QString &fsType)
{
    static const QSet<QString> serialFs{
        QStringLiteral("ntfs"), QStringLiteral("ntfs3"), QStringLiteral("fuseblk"),
        QStringLiteral("vfat"), QStringLiteral("msdos"), QStringLiteral("exfat")};
    QString hex = uuid;
    hex.remove(QLatin1Char('-'));
    static const QRegularExpression hexOnly(QStringLiteral("^[0-9A-Fa-f]{8,16}$"));
    if (serialFs.contains(fsType.toLower()) && hexOnly.match(hex).hasMatch()) {
        bool ok = false;
        const quint32 serial = hex.right(8).toUInt(&ok, 16);
        if (ok)
            return serialId(serial);
    }
    return QStringLiteral("uuid:") + uuid.toLower();
}

QString networkId(const QString &shareRoot)
{
    // Explicit '\' -> '/' (fromNativeSeparators does nothing on Linux): the ID
    // must be the same for "\\nas\films" and "//nas/films" on every OS, and a
    // share name never contains a backslash.
    QString s = shareRoot.trimmed().replace(QLatin1Char('\\'), QLatin1Char('/'));
    s.replace(QLatin1String(":/"), QLatin1String("/")); // NFS "host:/export"
    return QStringLiteral("net:") + trimSlashes(s).toLower();
}

QString networkHost(const QString &volumeId)
{
    if (!volumeId.startsWith(QLatin1String("net:")))
        return {};
    const QString host = volumeId.mid(4).section(QLatin1Char('/'), 0, 0);
    return host.section(QLatin1Char('@'), -1);   // sshfs "user@host"
}

bool isNetworkFsType(const QString &fsType)
{
    static const QSet<QString> netFs{
        QStringLiteral("cifs"), QStringLiteral("smb3"), QStringLiteral("smbfs"),
        QStringLiteral("nfs"), QStringLiteral("nfs4"), QStringLiteral("fuse.sshfs"),
        QStringLiteral("9p"), QStringLiteral("davfs")};
    return netFs.contains(fsType.toLower());
}

QString normalizedRoot(const QString &root)
{
    QString r = QDir::fromNativeSeparators(root);
    if (!r.endsWith(QLatin1Char('/')))
        r += QLatin1Char('/');
    return r;
}

QString relativePath(const QString &mountRoot, const QString &absolutePath)
{
    const QString root = normalizedRoot(mountRoot);
    QString abs = QDir::fromNativeSeparators(absolutePath);
    if (!abs.endsWith(QLatin1Char('/')))
        abs += QLatin1Char('/');
    if (!abs.startsWith(root, pathCase()))
        return QString();
    return QString(trimSlashes(abs.mid(root.size()))); // non-null even if empty
}

QString absolutePath(const QString &mountRoot, const QString &relativePath)
{
    // The root keeps its trailing '/' ("E:/", "/"); anything below it has none.
    const QString rel = trimSlashes(QDir::fromNativeSeparators(relativePath));
    return normalizedRoot(mountRoot) + rel;
}

bool samePath(const QString &a, const QString &b)
{
    return trimSlashes(a).compare(trimSlashes(b), pathCase()) == 0;
}

bool isInside(const QString &parent, const QString &child)
{
    const QString p = trimSlashes(parent);
    const QString c = trimSlashes(child);
    if (p.isEmpty())
        return true;
    if (c.compare(p, pathCase()) == 0)
        return true;
    return c.startsWith(p + QLatin1Char('/'), pathCase());
}

QString kindName(VolumeKind kind)
{
    switch (kind) {
    case VolumeKind::Fixed: return QStringLiteral("fixed");
    case VolumeKind::Removable: return QStringLiteral("removable");
    case VolumeKind::Network: return QStringLiteral("network");
    case VolumeKind::Unknown: break;
    }
    return QStringLiteral("unknown");
}

VolumeKind kindFromName(const QString &name)
{
    if (name == QLatin1String("fixed"))
        return VolumeKind::Fixed;
    if (name == QLatin1String("removable"))
        return VolumeKind::Removable;
    if (name == QLatin1String("network"))
        return VolumeKind::Network;
    return VolumeKind::Unknown;
}

} // namespace VolumeId
