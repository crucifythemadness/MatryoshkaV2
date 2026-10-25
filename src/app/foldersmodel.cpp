#include "foldersmodel.h"

#include "paths.h"

#include <QDir>
#include <QFileInfo>
#include <QNetworkInformation>

FoldersModel::FoldersModel(QObject *parent)
    : QAbstractListModel(parent)
    , m_filePath(Paths::volumesFile())
{
    m_registry.load(m_filePath);
    connect(&m_monitor, &VolumeMonitor::updated, this, &FoldersModel::onMonitorUpdated);
    syncMonitor();
    m_monitor.addTrustedHosts(m_registry.portCheckHosts());   // before the first probe
    m_monitor.start(m_pollSeconds * 1000);
    // Own cable or Wi-Fi gone or back: check at once, not at the next tick.
    // Without a backend (minimal Linux systems) the regular checks remain.
    if (QNetworkInformation::loadDefaultBackend()) {
        connect(QNetworkInformation::instance(), &QNetworkInformation::reachabilityChanged,
                this, [this]() { m_monitor.refreshNow(); });
    }
}

void FoldersModel::setPollSeconds(int seconds)
{
    seconds = qBound(2, seconds, 30);
    if (seconds == m_pollSeconds)
        return;
    m_pollSeconds = seconds;
    m_monitor.setInterval(seconds * 1000);
    emit pollSecondsChanged();
}

FoldersModel::~FoldersModel()
{
    persist(); // keeps the last known free space for offline display
}

int FoldersModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QHash<int, QByteArray> FoldersModel::roleNames() const
{
    return {
        {VolumeIdRole, "volumeId"},     {VolumeNameRole, "volumeName"},
        {VolumeLabelRole, "volumeLabel"}, {UserNameRole, "userName"},
        {KindRole, "kind"},             {RelativePathRole, "relativePath"},
        {PathRole, "path"},             {OnlineRole, "online"},
        {VolumeOnlineRole, "volumeOnline"}, {FreeBytesRole, "freeBytes"},
        {TotalBytesRole, "totalBytes"}, {HostNameRole, "hostName"},
    };
}

QVariant FoldersModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= count())
        return {};
    const ScanFolder &folder = m_registry.folders().at(index.row());
    const VolumeRecord *volume = m_registry.volume(folder.volumeId);
    if (!volume)
        return {};
    switch (role) {
    case VolumeIdRole: return volume->id;
    case VolumeNameRole: return volume->displayName();
    case VolumeLabelRole: return volume->label;
    case UserNameRole: return volume->userName;
    case KindRole: return VolumeId::kindName(volume->kind);
    case RelativePathRole: return folder.relativePath;
    case PathRole: return displayPath(folder, *volume);
    case OnlineRole: return m_monitor.isFolderReachable(folder.volumeId, folder.relativePath);
    case VolumeOnlineRole: return m_monitor.isOnline(folder.volumeId);
    case FreeBytesRole: return double(volume->freeBytes);
    case TotalBytesRole: return double(volume->totalBytes);
    case HostNameRole: return VolumeId::networkHost(volume->id);
    default: return {};
    }
}

QString FoldersModel::displayPath(const ScanFolder &folder, const VolumeRecord &volume) const
{
    QString root = m_monitor.mountRoot(folder.volumeId);
    if (root.isEmpty())
        root = volume.lastMountRoot;
    return QDir::toNativeSeparators(VolumeId::absolutePath(root, folder.relativePath));
}

int FoldersModel::onlineCount() const
{
    int n = 0;
    for (const ScanFolder &f : m_registry.folders())
        n += m_monitor.isFolderReachable(f.volumeId, f.relativePath) ? 1 : 0;
    return n;
}

QString FoldersModel::addFolder(const QUrl &folderUrl)
{
    const QString path = folderUrl.isLocalFile() ? folderUrl.toLocalFile() : folderUrl.toString();
    if (path.isEmpty() || !QFileInfo(path).isDir())
        return tr("The folder \"%1\" is not reachable.").arg(QDir::toNativeSeparators(path));

    const VolumeIdentity volume = VolumeId::identify(path);
    const QString relative = VolumeId::relativePath(volume.mountRoot, QFileInfo(path).absoluteFilePath());
    beginResetModel();
    const VolumeRegistry::AddResult result = m_registry.addFolder(volume, relative);
    endResetModel();

    switch (result) {
    case VolumeRegistry::AddResult::Added: break;
    case VolumeRegistry::AddResult::AlreadyPresent:
        return tr("This folder is already in the list.");
    case VolumeRegistry::AddResult::InsideExisting:
        return tr("This folder is already covered by a scan folder that contains it.");
    case VolumeRegistry::AddResult::Invalid:
        return tr("The drive of this folder could not be identified.");
    }
    persist();
    syncMonitor();
    m_monitor.refreshNow();
    emit countChanged();
    return QString();
}

void FoldersModel::removeFolder(int row)
{
    if (row < 0 || row >= count())
        return;
    const ScanFolder removed = m_registry.folders().at(row);
    beginRemoveRows({}, row, row);
    m_registry.removeFolder(row);
    endRemoveRows();
    persist();
    syncMonitor();
    emit countChanged();
    emit statusChanged();
    emit folderRemoved(removed.volumeId, removed.relativePath);
}

QString FoldersModel::remapFolder(int row, const QUrl &folderUrl)
{
    if (row < 0 || row >= count())
        return QString();
    const QString path = folderUrl.isLocalFile() ? folderUrl.toLocalFile() : folderUrl.toString();
    if (path.isEmpty() || !QFileInfo(path).isDir())
        return tr("The folder \"%1\" is not reachable.").arg(QDir::toNativeSeparators(path));

    const ScanFolder old = m_registry.folders().at(row);
    const VolumeIdentity volume = VolumeId::identify(path);
    const QString relative = VolumeId::relativePath(volume.mountRoot, QFileInfo(path).absoluteFilePath());
    beginResetModel();
    const VolumeRegistry::RemapResult result = m_registry.remapFolder(row, volume, relative);
    endResetModel();
    if (result == VolumeRegistry::RemapResult::Invalid)
        return tr("The drive of this folder could not be identified.");
    if (result == VolumeRegistry::RemapResult::Unchanged)
        return QString();
    persist();
    syncMonitor();
    m_monitor.refreshNow();
    emit countChanged();
    emit statusChanged();
    emit folderRemapped(old.volumeId, old.relativePath, volume.id, relative);
    return QString();
}

bool FoldersModel::renameVolume(const QString &volumeId, const QString &name)
{
    if (!m_registry.setUserName(volumeId, name))
        return false;
    persist();
    emit dataChanged(index(0), index(count() - 1));
    return true;
}

void FoldersModel::refresh()
{
    m_monitor.refreshNow();
}

void FoldersModel::onMonitorUpdated()
{
    bool changed = false;
    for (const VolumeStatus &s : m_monitor.result().volumes)
        if (s.online)
            changed |= m_registry.markSeen(s.identity, s.totalBytes, s.freeBytes);
    for (const QString &host : m_monitor.result().answeringHosts)
        changed |= m_registry.setHostPortCheck(host);
    if (changed)
        persist();
    // First, so that m_firstProbeDone is set when QML re-reads sleepingHosts:
    // otherwise the Wake chips stay hidden until the next probe.
    detectTransitions();
    if (count() > 0)
        emit dataChanged(index(0), index(count() - 1));
    emit statusChanged();
    learnMacs();
}

void FoldersModel::detectTransitions()
{
    QSet<QString> online;
    for (const VolumeStatus &s : m_monitor.result().volumes)
        if (s.online)
            online.insert(s.identity.id);
    const QSet<QString> cameOnline = online - m_onlineVolumes;
    m_onlineVolumes = online;
    const bool baseline = !m_firstProbeDone; // the first probe is not a transition
    m_firstProbeDone = true;
    emit probeCompleted();
    if (baseline)
        return;
    for (const QString &id : cameOnline)
        emit volumeCameOnline(id);
}

QList<ScanRoot> FoldersModel::scanRoots(const QString &volumeId, const QString &relativePath) const
{
    QList<ScanRoot> roots;
    for (const ScanFolder &f : m_registry.folders()) {
        if (!volumeId.isEmpty() && f.volumeId != volumeId)
            continue;
        if (!relativePath.isNull() && !volumeId.isEmpty() && !VolumeId::samePath(f.relativePath, relativePath))
            continue;
        if (!m_monitor.isFolderReachable(f.volumeId, f.relativePath))
            continue;
        const VolumeRecord *v = m_registry.volume(f.volumeId);
        roots.append({f.volumeId, f.relativePath, m_monitor.mountRoot(f.volumeId),
                      v && v->kind == VolumeKind::Network});
    }
    return roots;
}

QString FoldersModel::volumeName(const QString &volumeId) const
{
    const VolumeRecord *v = m_registry.volume(volumeId);
    return v ? v->displayName() : volumeId;
}

QString FoldersModel::volumeRoot(const QString &volumeId) const
{
    const QString root = m_monitor.mountRoot(volumeId);
    if (!root.isEmpty())
        return root;
    const VolumeRecord *v = m_registry.volume(volumeId);
    return v ? v->lastMountRoot : QString();
}

void FoldersModel::syncMonitor()
{
    m_monitor.setKnown(m_registry.volumes(), m_registry.folders());
}

void FoldersModel::persist()
{
    m_registry.save(m_filePath);
}
