// WakeOnLan::lookupMac on Windows: an ARP request via SendARP (iphlpapi).
#include "wakeonlan.h"

#include <QHostAddress>

#include <winsock2.h>
#include <iphlpapi.h>

namespace WakeOnLan {

QString lookupMac(const QString &ip)
{
    QHostAddress address(ip);
    if (address.protocol() != QAbstractSocket::IPv4Protocol)
        return {};
    const IPAddr destination = htonl(address.toIPv4Address());
    ULONG mac[2] = {0, 0};
    ULONG length = 6;
    if (SendARP(destination, 0, mac, &length) != NO_ERROR || length != 6)
        return {};
    const QByteArray bytes(reinterpret_cast<const char *>(mac), 6);
    const std::optional<QByteArray> parsed = parseMac(QString::fromLatin1(bytes.toHex()));
    return parsed ? formatMac(*parsed) : QString();
}

} // namespace WakeOnLan
