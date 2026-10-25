#include "volumemonitor.h"
#include "volumeregistry.h"

#include <QDir>
#include <QTemporaryDir>
#include <QTest>

namespace {
VolumeIdentity disk(const QString &id, const QString &root)
{
    VolumeIdentity v;
    v.id = id;
    v.kind = VolumeKind::Removable;
    v.label = QStringLiteral("WD");
    v.mountRoot = root;
    return v;
}
} // namespace

class TestVolumeRegistry : public QObject
{
    Q_OBJECT
private slots:
    void addRejectsDuplicatesAndNested();
    void addAbsorbsChildren();
    void removePrunesUnusedVolumes();
    void remapKeepsRowAndCarriesName();
    void remapMergesWithExistingFolder();
    void remapIntoOtherFolderDropsRecord();
    void remapOnSameVolume();
    void hostsRoundTripAndPrune();
    void userNameSurvivesRemount();
    void jsonRoundTrip();
    void probeMarksUnknownVolumeOffline();
    void probeFindsLocalFolder();
};

void TestVolumeRegistry::addRejectsDuplicatesAndNested()
{
    VolumeRegistry reg;
    const VolumeIdentity e = disk("ser:11111111", "E:/");
    QCOMPARE(reg.addFolder(e, "Films"), VolumeRegistry::AddResult::Added);
    QCOMPARE(reg.addFolder(e, "Films"), VolumeRegistry::AddResult::AlreadyPresent);
    QCOMPARE(reg.addFolder(e, "Films/2023"), VolumeRegistry::AddResult::InsideExisting);
    QCOMPARE(reg.addFolder(e, "Series"), VolumeRegistry::AddResult::Added);
    QCOMPARE(reg.addFolder(VolumeIdentity{}, "x"), VolumeRegistry::AddResult::Invalid);
    QCOMPARE(reg.folders().size(), 2);
    QCOMPARE(reg.volumes().size(), 1);
}

void TestVolumeRegistry::addAbsorbsChildren()
{
    VolumeRegistry reg;
    const VolumeIdentity e = disk("ser:11111111", "E:/");
    reg.addFolder(e, "Films/2023");
    reg.addFolder(e, "Films/2024");
    QCOMPARE(reg.addFolder(e, "Films"), VolumeRegistry::AddResult::Added);
    QCOMPARE(reg.folders().size(), 1);
    QCOMPARE(reg.folders().first().relativePath, QStringLiteral("Films"));
}

void TestVolumeRegistry::removePrunesUnusedVolumes()
{
    VolumeRegistry reg;
    reg.addFolder(disk("ser:11111111", "E:/"), "Films");
    reg.addFolder(disk("ser:22222222", "F:/"), "Films");
    reg.removeFolder(0);
    QCOMPARE(reg.volumes().size(), 1);
    QCOMPARE(reg.volumes().first().id, QStringLiteral("ser:22222222"));
}

void TestVolumeRegistry::remapKeepsRowAndCarriesName()
{
    VolumeRegistry reg;
    reg.addFolder(disk("ser:11111111", "D:/"), "Filme");
    reg.addFolder(disk("ser:22222222", "E:/"), "Serien");
    reg.setUserName("ser:11111111", "Black WD 4TB");
    const QDateTime added = reg.folders().first().addedAt;
    VolumeIdentity share = disk("net:nas/filme", "//nas/filme/");
    share.kind = VolumeKind::Network;

    QCOMPARE(reg.remapFolder(0, share, ""), VolumeRegistry::RemapResult::Remapped);
    QCOMPARE(reg.folders().size(), 2);
    QCOMPARE(reg.folders().first().volumeId, QStringLiteral("net:nas/filme"));   // same row
    QCOMPARE(reg.folders().first().relativePath, QString(""));
    QCOMPARE(reg.folders().first().addedAt, added);
    QVERIFY(!reg.volume("ser:11111111"));                                        // pruned
    QCOMPARE(reg.volume("net:nas/filme")->userName, QStringLiteral("Black WD 4TB"));
    QCOMPARE(reg.remapFolder(0, share, ""), VolumeRegistry::RemapResult::Unchanged);
    QCOMPARE(reg.remapFolder(5, share, ""), VolumeRegistry::RemapResult::Invalid);
}

void TestVolumeRegistry::remapMergesWithExistingFolder()
{
    VolumeRegistry reg;
    reg.addFolder(disk("ser:11111111", "D:/"), "Filme");
    reg.setUserName("ser:11111111", "Black WD 4TB");
    const VolumeIdentity share = disk("net:nas/filme", "//nas/filme/");
    reg.addFolder(share, "");                       // already added and scanned on this machine
    QCOMPARE(reg.remapFolder(0, share, ""), VolumeRegistry::RemapResult::Merged);
    QCOMPARE(reg.folders().size(), 1);
    QCOMPARE(reg.folders().first().volumeId, QStringLiteral("net:nas/filme"));
    QCOMPARE(reg.volume("net:nas/filme")->userName, QString());   // a known drive keeps its own name
}

void TestVolumeRegistry::remapIntoOtherFolderDropsRecord()
{
    VolumeRegistry reg;
    reg.addFolder(disk("ser:11111111", "D:/"), "Filme");
    const VolumeIdentity share = disk("net:nas/media", "//nas/media/");
    reg.addFolder(share, "");
    QCOMPARE(reg.remapFolder(0, share, "Filme"), VolumeRegistry::RemapResult::Remapped);
    QCOMPARE(reg.folders().size(), 1);              // the share root covers it
    QCOMPARE(reg.folders().first().relativePath, QString(""));
}

void TestVolumeRegistry::remapOnSameVolume()
{
    VolumeRegistry reg;
    const VolumeIdentity e = disk("ser:11111111", "E:/");
    reg.addFolder(e, "Films");
    reg.addFolder(e, "Archive/Old");
    // Moving into a subfolder of itself is not "inside an existing folder".
    QCOMPARE(reg.remapFolder(0, e, "Films/All"), VolumeRegistry::RemapResult::Remapped);
    QCOMPARE(reg.folders().first().relativePath, QStringLiteral("Films/All"));
    // Moving above another folder absorbs it.
    QCOMPARE(reg.remapFolder(0, e, "Archive"), VolumeRegistry::RemapResult::Remapped);
    QCOMPARE(reg.folders().size(), 1);
    QCOMPARE(reg.volumes().size(), 1);
}

void TestVolumeRegistry::hostsRoundTripAndPrune()
{
    VolumeRegistry reg;
    VolumeIdentity films = disk("net:nas/films", "//nas/films/");
    films.kind = VolumeKind::Network;
    VolumeIdentity series = disk("net:nas/series", "//nas/series/");
    series.kind = VolumeKind::Network;
    reg.addFolder(films, "");
    reg.addFolder(series, "");
    QVERIFY(reg.setHostMac("nas", "AA:BB:CC:DD:EE:FF", "192.168.1.20", true));
    QVERIFY(!reg.setHostMac("nas", "AA:BB:CC:DD:EE:FF", "", true));   // unchanged, IP kept

    const VolumeRegistry copy = VolumeRegistry::fromJson(reg.toJson());
    QVERIFY(copy.host("nas"));
    QCOMPARE(copy.host("nas")->mac, QStringLiteral("AA:BB:CC:DD:EE:FF"));
    QCOMPARE(copy.host("nas")->ip, QStringLiteral("192.168.1.20"));
    QVERIFY(copy.host("nas")->learnedAt.isValid());

    reg.removeFolder(0);
    QVERIFY(reg.host("nas"));        // still used by the series share
    reg.removeFolder(0);
    QVERIFY(!reg.host("nas"));       // last share of the machine gone
}

void TestVolumeRegistry::userNameSurvivesRemount()
{
    VolumeRegistry reg;
    reg.addFolder(disk("ser:11111111", "E:/"), "Films");
    QVERIFY(reg.setUserName("ser:11111111", "  Black WD 4TB "));
    // Same disk comes back as F:
    QVERIFY(reg.markSeen(disk("ser:11111111", "F:/"), 4000, 1000));
    const VolumeRecord *v = reg.volume("ser:11111111");
    QVERIFY(v);
    QCOMPARE(v->displayName(), QStringLiteral("Black WD 4TB"));
    QCOMPARE(v->lastMountRoot, QStringLiteral("F:/"));
    QCOMPARE(v->freeBytes, 1000);
}

void TestVolumeRegistry::jsonRoundTrip()
{
    QTemporaryDir dir;
    const QString file = dir.filePath("volumes.json");
    VolumeRegistry reg;
    reg.addFolder(disk("net:nas/films", "//nas/films/"), "");
    reg.addFolder(disk("ser:11111111", "E:/"), "Films/Action");
    reg.setUserName("ser:11111111", "Black WD 4TB");
    QVERIFY(reg.save(file));

    VolumeRegistry loaded;
    QVERIFY(loaded.load(file));
    QCOMPARE(loaded.folders().size(), 2);
    QCOMPARE(loaded.folders().at(0).relativePath, QString());
    QCOMPARE(loaded.folders().at(1).relativePath, QStringLiteral("Films/Action"));
    QCOMPARE(loaded.volume("ser:11111111")->userName, QStringLiteral("Black WD 4TB"));
    QCOMPARE(loaded.volume("ser:11111111")->kind, VolumeKind::Removable);
}

void TestVolumeRegistry::probeMarksUnknownVolumeOffline()
{
    VolumeRegistry reg;
    reg.addFolder(disk("ser:DEADBEEF", "Q:/"), "Films");
    const ProbeResult r = VolumeMonitor::probe(reg.volumes(), reg.folders());
    QVERIFY(!r.volumes.value("ser:DEADBEEF").online);
    QVERIFY(r.reachableFolders.isEmpty());
}

void TestVolumeRegistry::probeFindsLocalFolder()
{
    QTemporaryDir dir;
    const QString path = QDir(dir.path()).absolutePath();
    const VolumeIdentity v = VolumeId::identify(path);
    QVERIFY(v.isValid());
    if (v.fsType == QLatin1String("overlay"))
        QSKIP("Container root file system (overlay): not a real volume");
    VolumeRegistry reg;
    const QString rel = VolumeId::relativePath(v.mountRoot, path);
    QCOMPARE(reg.addFolder(v, rel), VolumeRegistry::AddResult::Added);
    const ProbeResult r = VolumeMonitor::probe(reg.volumes(), reg.folders());
    QVERIFY(r.volumes.value(v.id).online);
    QVERIFY(r.reachableFolders.contains(VolumeMonitor::folderKey(v.id, rel)));
    QVERIFY(r.volumes.value(v.id).totalBytes > 0);
}

QTEST_GUILESS_MAIN(TestVolumeRegistry)
#include "tst_volumeregistry.moc"
