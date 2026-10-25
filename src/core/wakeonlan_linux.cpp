// WakeOnLan::lookupMac on Linux: the kernel's ARP cache. It holds the machine
// while a share of it is in use, which is when the lookup runs.
#include "wakeonlan.h"

#include <QFile>

namespace WakeOnLan {

QString lookupMac(const QString &ip)
{
    QFile arp(QStringLiteral("/proc/net/arp"));
    if (!arp.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    return macFromArpText(QString::fromLatin1(arp.readAll()), ip);
}

} // namespace WakeOnLan
