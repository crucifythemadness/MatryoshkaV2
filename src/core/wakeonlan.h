#pragma once

#include <QByteArray>
#include <QString>

#include <optional>

// Wake-on-LAN: the magic packet that wakes a sleeping or hibernated machine
// (the one providing a network share), and finding that machine's MAC address
// while it is awake, so it is known when it sleeps.
namespace WakeOnLan {

// "aa:bb:cc:dd:ee:ff", "AA-BB-CC-DD-EE-FF", "aabb.ccdd.eeff" or 12 hex digits.
// All-zero and broadcast addresses are rejected.
std::optional<QByteArray> parseMac(const QString &text);
QString formatMac(const QByteArray &mac);             // "AA:BB:CC:DD:EE:FF"

// 6 x 0xFF followed by the MAC 16 times (102 bytes).
QByteArray magicPacket(const QByteArray &mac);

// Broadcasts the packet (255.255.255.255 and each IPv4 interface's broadcast
// address, UDP ports 9 and 7). Returns the datagrams sent; 0 = no network.
int send(const QByteArray &mac);

// The hardware address of `ip` in Linux' /proc/net/arp text, "" if absent.
QString macFromArpText(const QString &procNetArp, const QString &ip);

// MAC of an IPv4 address on the local network (ARP), "" if unknown. Blocks
// for up to a few seconds on Windows: call it from a worker thread.
QString lookupMac(const QString &ip);

} // namespace WakeOnLan
