#include "wakeonlan.h"

#include <QHostAddress>
#include <QNetworkInterface>
#include <QRegularExpression>
#include <QSet>
#include <QUdpSocket>

namespace WakeOnLan {

std::optional<QByteArray> parseMac(const QString &text)
{
    QString hex = text.trimmed();
    hex.remove(QRegularExpression(QStringLiteral("[:\\-.\\s]")));
    static const QRegularExpression twelveHex(QStringLiteral("^[0-9A-Fa-f]{12}$"));
    if (!twelveHex.match(hex).hasMatch())
        return std::nullopt;
    const QByteArray mac = QByteArray::fromHex(hex.toLatin1());
    if (mac == QByteArray(6, '\0') || mac == QByteArray(6, '\xFF'))
        return std::nullopt;
    return mac;
}

QString formatMac(const QByteArray &mac)
{
    return QString::fromLatin1(mac.toHex(':').toUpper());
}

QByteArray magicPacket(const QByteArray &mac)
{
    QByteArray packet(6, '\xFF');
    for (int i = 0; i < 16; ++i)
        packet.append(mac);
    return packet;
}

int send(const QByteArray &mac)
{
    if (mac.size() != 6)
        return 0;
    // The machine's network may be any of ours: try every broadcast address.
    QSet<QHostAddress> targets{QHostAddress::Broadcast};
    for (const QNetworkInterface &iface : QNetworkInterface::allInterfaces()) {
        if (!(iface.flags() & QNetworkInterface::IsUp) || (iface.flags() & QNetworkInterface::IsLoopBack))
            continue;
        for (const QNetworkAddressEntry &entry : iface.addressEntries())
            if (entry.ip().protocol() == QAbstractSocket::IPv4Protocol && !entry.broadcast().isNull())
                targets.insert(entry.broadcast());
    }
    const QByteArray packet = magicPacket(mac);
    QUdpSocket socket;
    int sent = 0;
    for (const QHostAddress &target : std::as_const(targets))
        for (const quint16 port : {quint16(9), quint16(7)})
            sent += socket.writeDatagram(packet, target, port) == packet.size() ? 1 : 0;
    return sent;
}

// Columns: IP address, HW type, Flags, HW address, Mask, Device. Flags 0x0 = incomplete.
QString macFromArpText(const QString &procNetArp, const QString &ip)
{
    const QStringList lines = procNetArp.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        const QStringList cols = line.simplified().split(QLatin1Char(' '));
        if (cols.size() < 4 || cols.at(0) != ip || cols.at(2) == QLatin1String("0x0"))
            continue;
        const std::optional<QByteArray> mac = parseMac(cols.at(3));
        return mac ? formatMac(*mac) : QString();
    }
    return {};
}

} // namespace WakeOnLan
