// FoldersModel: the machines behind network shares, for Wake-on-LAN. Their MAC
// address is learned while a share is online, because a sleeping machine
// cannot tell it.
#include "foldersmodel.h"

#include "wakeonlan.h"

#include <QHostInfo>
#include <QPair>
#include <QtConcurrent>

namespace {

// Background: name -> IPv4 (DNS/NetBIOS) -> MAC (ARP). Both may block.
QPair<QString, QString> lookupHost(const QString &host)
{
    QString ip;
    for (const QHostAddress &a : QHostInfo::fromName(host).addresses()) {
        if (a.protocol() == QAbstractSocket::IPv4Protocol) {
            ip = a.toString();
            break;
        }
    }
    return {ip, ip.isEmpty() ? QString() : WakeOnLan::lookupMac(ip)};
}

} // namespace

void FoldersModel::learnMacs()
{
    for (const VolumeStatus &s : m_monitor.result().volumes) {
        const QString host = VolumeId::networkHost(s.identity.id);
        if (!s.online || host.isEmpty() || m_macLookups.contains(host))
            continue;
        m_macLookups.insert(host);   // once per session: the IP may change, the MAC hardly
        QtConcurrent::run(lookupHost, host).then(this, [this, host](const QPair<QString, QString> &r) {
            storeLearnedMac(host, r.first, r.second);
        });
    }
}

// A MAC the user typed in is kept: behind a router ARP only sees the router.
void FoldersModel::storeLearnedMac(const QString &host, const QString &ip, const QString &mac)
{
    const HostRecord *known = m_registry.host(host);
    const bool typedIn = known && !known->mac.isEmpty() && !known->learnedAt.isValid();
    bool changed = false;
    if (!mac.isEmpty() && !typedIn)
        changed = m_registry.setHostMac(host, mac, ip, true);
    else if (known && !ip.isEmpty())
        changed = m_registry.setHostMac(host, known->mac, ip, known->learnedAt.isValid());
    if (changed)
        persist();
}

QVariantMap FoldersModel::hostInfo(const QString &volumeId) const
{
    const QString host = VolumeId::networkHost(volumeId);
    const HostRecord *h = m_registry.host(host);
    QString path;
    for (const ScanFolder &f : m_registry.folders()) {
        if (f.volumeId == volumeId) {
            path = displayPath(f, *m_registry.volume(volumeId));
            break;
        }
    }
    return {{"host", host}, {"mac", h ? h->mac : QString()}, {"ip", h ? h->ip : QString()},
            {"learned", h && h->learnedAt.isValid()},
            {"learnedAt", h ? h->learnedAt.toLocalTime() : QDateTime()},
            {"shareName", volumeName(volumeId)}, {"path", path}};
}

QString FoldersModel::setHostMac(const QString &host, const QString &macText)
{
    if (macText.trimmed().isEmpty())
        return tr("Enter the MAC address of %1 first.").arg(host);
    const std::optional<QByteArray> mac = WakeOnLan::parseMac(macText);
    if (!mac)
        return tr("\"%1\" is not a valid MAC address (e.g. AA:BB:CC:DD:EE:FF).").arg(macText.trimmed());
    if (m_registry.setHostMac(host, WakeOnLan::formatMac(*mac), QString(), false))
        persist();
    return QString();
}

QVariantList FoldersModel::sleepingHosts() const
{
    if (!m_firstProbeDone)   // before the first check every drive looks offline
        return {};
    QHash<QString, QString> volumeOfHost;   // host -> one of its volumes
    QSet<QString> awake;
    for (const ScanFolder &f : m_registry.folders()) {
        const QString host = VolumeId::networkHost(f.volumeId);
        if (host.isEmpty())
            continue;
        volumeOfHost.insert(host, f.volumeId);
        if (m_monitor.isOnline(f.volumeId))
            awake.insert(host);
    }
    QStringList hosts = volumeOfHost.keys();
    hosts.sort(Qt::CaseInsensitive);   // stable chip order (QHash order is random)
    QVariantList list;
    for (const QString &host : std::as_const(hosts))
        if (!awake.contains(host))
            list.append(QVariantMap{{"volumeId", volumeOfHost.value(host)}, {"host", host}});
    return list;
}
