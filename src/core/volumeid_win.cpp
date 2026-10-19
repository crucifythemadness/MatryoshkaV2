// Windows backend of VolumeId: volume serial numbers for local disks, UNC share
// roots for network drives (mapped drive letters are translated to their UNC
// path, so Z: and \\nas\films end up with the same ID).
#include "volumeid.h"

#include <QDir>

#include <windows.h>
#include <winnetwk.h>

namespace VolumeId {

namespace {

// Suppresses "There is no disk in the drive" system dialogs while probing.
class ErrorModeGuard
{
public:
    ErrorModeGuard() { SetThreadErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX, &m_old); }
    ~ErrorModeGuard() { SetThreadErrorMode(m_old, nullptr); }
private:
    DWORD m_old = 0;
};

std::wstring toW(const QString &s)
{
    return QDir::toNativeSeparators(s).toStdWString();
}

// "\\server\share\dir\x" -> "\\server\share"
QString uncShareRoot(const QString &nativePath)
{
    const QStringList parts = nativePath.mid(2).split(QLatin1Char('\\'), Qt::SkipEmptyParts);
    if (parts.size() < 2)
        return QString();
    return QStringLiteral("\\\\%1\\%2").arg(parts.at(0), parts.at(1));
}

// "Z:\" -> "\\nas\films" for a mapped drive (no network I/O).
QString mappedShare(const QString &driveRoot)
{
    const std::wstring local = toW(driveRoot.left(2));
    wchar_t remote[MAX_PATH + 1];
    DWORD len = MAX_PATH;
    if (WNetGetConnectionW(local.c_str(), remote, &len) != NO_ERROR)
        return QString();
    return QString::fromWCharArray(remote);
}

VolumeIdentity networkIdentity(const QString &shareRoot, const QString &mountRoot)
{
    VolumeIdentity v;
    if (shareRoot.isEmpty())
        return v;
    v.id = networkId(shareRoot);
    v.kind = VolumeKind::Network;
    v.label = shareRoot.section(QLatin1Char('\\'), -1);
    v.mountRoot = normalizedRoot(mountRoot);
    return v;
}

VolumeIdentity localIdentity(const QString &driveRoot, UINT driveType)
{
    ErrorModeGuard guard;
    wchar_t label[MAX_PATH + 1] = {};
    wchar_t fs[MAX_PATH + 1] = {};
    DWORD serial = 0;
    const std::wstring root = toW(driveRoot);
    if (!GetVolumeInformationW(root.c_str(), label, MAX_PATH, &serial, nullptr, nullptr, fs, MAX_PATH))
        return {};
    VolumeIdentity v;
    v.id = serialId(serial);
    v.kind = driveType == DRIVE_REMOVABLE ? VolumeKind::Removable : VolumeKind::Fixed;
    v.label = QString::fromWCharArray(label);
    v.fsType = QString::fromWCharArray(fs);
    v.mountRoot = normalizedRoot(driveRoot);
    return v;
}

VolumeIdentity identifyDriveRoot(const QString &driveRoot)
{
    const std::wstring root = toW(driveRoot);
    const UINT type = GetDriveTypeW(root.c_str());
    if (type == DRIVE_NO_ROOT_DIR || type == DRIVE_UNKNOWN)
        return {};
    if (type == DRIVE_REMOTE)
        return networkIdentity(mappedShare(driveRoot), driveRoot);
    return localIdentity(driveRoot, type);
}

} // namespace

VolumeIdentity identify(const QString &absolutePath)
{
    const QString native = QDir::toNativeSeparators(QDir::cleanPath(absolutePath));
    if (native.startsWith(QLatin1String("\\\\"))) {
        const QString share = uncShareRoot(native);
        return networkIdentity(share, share);
    }
    wchar_t root[MAX_PATH + 1] = {};
    const std::wstring path = native.toStdWString();
    if (!GetVolumePathNameW(path.c_str(), root, MAX_PATH))
        return {};
    return identifyDriveRoot(QString::fromWCharArray(root));
}

QList<VolumeIdentity> mounted()
{
    QList<VolumeIdentity> result;
    const DWORD mask = GetLogicalDrives();
    for (int i = 0; i < 26; ++i) {
        if (!(mask & (1u << i)))
            continue;
        const QString root = QStringLiteral("%1:\\").arg(QChar(u'A' + i));
        const VolumeIdentity v = identifyDriveRoot(root);
        if (v.isValid())
            result.append(v);
    }
    return result;
}

} // namespace VolumeId
