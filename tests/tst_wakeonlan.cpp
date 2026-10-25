#include "volumeid.h"
#include "wakeonlan.h"

#include <QTest>

class TestWakeOnLan : public QObject
{
    Q_OBJECT
private slots:
    void parseMac_data();
    void parseMac();
    void magicPacket();
    void arpText();
    void networkHost();
};

void TestWakeOnLan::parseMac_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("formatted");   // "" = invalid
    QTest::newRow("colons") << "aa:bb:cc:dd:ee:0f" << "AA:BB:CC:DD:EE:0F";
    QTest::newRow("dashes (Windows)") << "AA-BB-CC-DD-EE-0F" << "AA:BB:CC:DD:EE:0F";
    QTest::newRow("cisco") << "aabb.ccdd.ee0f" << "AA:BB:CC:DD:EE:0F";
    QTest::newRow("bare + spaces") << "  aabbccddee0f " << "AA:BB:CC:DD:EE:0F";
    QTest::newRow("too short") << "aa:bb:cc:dd:ee" << "";
    QTest::newRow("not hex") << "zz:bb:cc:dd:ee:ff" << "";
    QTest::newRow("all zero") << "00:00:00:00:00:00" << "";
    QTest::newRow("broadcast") << "ff:ff:ff:ff:ff:ff" << "";
    QTest::newRow("empty") << "" << "";
}

void TestWakeOnLan::parseMac()
{
    QFETCH(QString, text);
    QFETCH(QString, formatted);
    const auto mac = WakeOnLan::parseMac(text);
    QCOMPARE(mac.has_value(), !formatted.isEmpty());
    if (mac)
        QCOMPARE(WakeOnLan::formatMac(*mac), formatted);
}

void TestWakeOnLan::magicPacket()
{
    const QByteArray mac = *WakeOnLan::parseMac("01:23:45:67:89:ab");
    const QByteArray packet = WakeOnLan::magicPacket(mac);
    QCOMPARE(packet.size(), 102);
    QCOMPARE(packet.left(6), QByteArray(6, '\xFF'));
    for (int i = 0; i < 16; ++i)
        QCOMPARE(packet.mid(6 + 6 * i, 6), mac);
}

void TestWakeOnLan::arpText()
{
    const QString arp = QStringLiteral(
        "IP address       HW type     Flags       HW address            Mask     Device\n"
        "192.168.1.1      0x1         0x2         08:00:27:aa:bb:cc     *        eth0\n"
        "192.168.1.20     0x1         0x2         d4:5d:64:01:02:03     *        eth0\n"
        "192.168.1.30     0x1         0x0         00:00:00:00:00:00     *        eth0\n");
    QCOMPARE(WakeOnLan::macFromArpText(arp, "192.168.1.20"), QString("D4:5D:64:01:02:03"));
    QCOMPARE(WakeOnLan::macFromArpText(arp, "192.168.1.30"), QString());   // incomplete entry
    QCOMPARE(WakeOnLan::macFromArpText(arp, "192.168.1.2"), QString());    // not a prefix match
}

void TestWakeOnLan::networkHost()
{
    QCOMPARE(VolumeId::networkHost("net:nas/films"), QString("nas"));
    QCOMPARE(VolumeId::networkHost("net:192.168.1.20/filme"), QString("192.168.1.20"));
    QCOMPARE(VolumeId::networkHost("net:user@media-pc/home"), QString("media-pc"));
    QCOMPARE(VolumeId::networkHost("ser:3E0E3469"), QString());
}

QTEST_GUILESS_MAIN(TestWakeOnLan)
#include "tst_wakeonlan.moc"
