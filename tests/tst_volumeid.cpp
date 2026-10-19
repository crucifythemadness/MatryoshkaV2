#include "volumeid.h"

#include <QDir>
#include <QTest>

class TestVolumeId : public QObject
{
    Q_OBJECT
private slots:
    void serialIdFormat();
    void linuxUuidMapsToWindowsSerial_data();
    void linuxUuidMapsToWindowsSerial();
    void networkIdIsPlatformNeutral_data();
    void networkIdIsPlatformNeutral();
    void relativePath_data();
    void relativePath();
    void absolutePathRoundTrip();
    void isInside();
    void identifyCurrentDirectory();
};

void TestVolumeId::serialIdFormat()
{
    QCOMPARE(VolumeId::serialId(0x5e6f7a8b), QStringLiteral("ser:5E6F7A8B"));
    QCOMPARE(VolumeId::serialId(0x1), QStringLiteral("ser:00000001"));
}

void TestVolumeId::linuxUuidMapsToWindowsSerial_data()
{
    QTest::addColumn<QString>("uuid");
    QTest::addColumn<QString>("fs");
    QTest::addColumn<QString>("expected");
    // NTFS: 64-bit serial, Windows shows the low 32 bits.
    QTest::newRow("ntfs") << "1A2B3C4D5E6F7A8B" << "ntfs" << "ser:5E6F7A8B";
    QTest::newRow("ntfs-3g") << "1A2B3C4D5E6F7A8B" << "fuseblk" << "ser:5E6F7A8B";
    QTest::newRow("vfat") << "ABCD-1234" << "vfat" << "ser:ABCD1234";
    QTest::newRow("exfat") << "abcd-1234" << "exfat" << "ser:ABCD1234";
    QTest::newRow("ext4") << "3F2504E0-4F89-11D3-9A0C-0305E82C3301" << "ext4"
                          << "uuid:3f2504e0-4f89-11d3-9a0c-0305e82c3301";
}

void TestVolumeId::linuxUuidMapsToWindowsSerial()
{
    QFETCH(QString, uuid);
    QFETCH(QString, fs);
    QFETCH(QString, expected);
    QCOMPARE(VolumeId::idFromFilesystemUuid(uuid, fs), expected);
}

void TestVolumeId::networkIdIsPlatformNeutral_data()
{
    QTest::addColumn<QString>("root");
    QTest::newRow("windows unc") << "\\\\NAS\\Films";
    QTest::newRow("unc trailing") << "\\\\nas\\films\\";
    QTest::newRow("linux cifs") << "//nas/films";
    QTest::newRow("qt unc") << "//NAS/Films/";
}

void TestVolumeId::networkIdIsPlatformNeutral()
{
    QFETCH(QString, root);
    QCOMPARE(VolumeId::networkId(root), QStringLiteral("net:nas/films"));
}

void TestVolumeId::relativePath_data()
{
    QTest::addColumn<QString>("root");
    QTest::addColumn<QString>("path");
    QTest::addColumn<QString>("expected");
    QTest::addColumn<bool>("isNull");
    QTest::newRow("drive") << "E:/" << "E:/Films/2023" << "Films/2023" << false;
#ifdef Q_OS_WIN
    // On Linux '\' is a valid file name character, not a separator.
    QTest::newRow("native seps") << "E:\\" << "E:\\Films\\2023\\" << "Films/2023" << false;
#endif
    QTest::newRow("root itself") << "E:/" << "E:/" << "" << false;
    QTest::newRow("unc") << "//nas/films/" << "//nas/films/Action" << "Action" << false;
    QTest::newRow("linux") << "/media/disk" << "/media/disk/Films" << "Films" << false;
    QTest::newRow("outside") << "/media/disk" << "/media/disk2/Films" << "" << true;
}

void TestVolumeId::relativePath()
{
    QFETCH(QString, root);
    QFETCH(QString, path);
    QFETCH(QString, expected);
    QFETCH(bool, isNull);
    const QString rel = VolumeId::relativePath(root, path);
    QCOMPARE(rel.isNull(), isNull);
    if (!isNull)
        QCOMPARE(rel, expected);
}

void TestVolumeId::absolutePathRoundTrip()
{
    // Same disk, new drive letter: the relative path resolves below the new root.
    QCOMPARE(VolumeId::absolutePath("F:/", "Films/2023"), QStringLiteral("F:/Films/2023"));
    QCOMPARE(VolumeId::absolutePath("F:/", ""), QStringLiteral("F:/"));
    QCOMPARE(VolumeId::absolutePath("/media/x/", "/Films/"), QStringLiteral("/media/x/Films"));
}

void TestVolumeId::isInside()
{
    QVERIFY(VolumeId::isInside("Films", "Films/2023"));
    QVERIFY(VolumeId::isInside("Films", "Films"));
    QVERIFY(VolumeId::isInside("", "anything"));
    QVERIFY(!VolumeId::isInside("Films", "Films2"));
    QVERIFY(!VolumeId::isInside("Films/2023", "Films"));
}

void TestVolumeId::identifyCurrentDirectory()
{
    const QString cwd = QDir::currentPath();
    const VolumeIdentity v = VolumeId::identify(cwd);
    QVERIFY2(v.isValid(), qPrintable(cwd));
    if (v.fsType == QLatin1String("overlay"))
        QSKIP("Container root file system (overlay): not a real volume, mounted() skips it");
    QVERIFY(!VolumeId::relativePath(v.mountRoot, cwd).isNull());
    bool found = false;
    for (const VolumeIdentity &m : VolumeId::mounted())
        found |= (m.id == v.id);
    QVERIFY2(found, qPrintable(v.id));
}

QTEST_GUILESS_MAIN(TestVolumeId)
#include "tst_volumeid.moc"
