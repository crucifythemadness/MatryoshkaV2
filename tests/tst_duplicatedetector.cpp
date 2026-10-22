#include "duplicatedetector.h"
#include "librarystore.h"

#include <QTemporaryDir>
#include <QTest>

namespace {
MediaFile file(const QString &id, const QString &path, qint64 size, qint64 br = 0, qint64 dur = 0)
{
    MediaFile f;
    f.id = id;
    f.volumeId = "ser:1";
    f.relativePath = path;
    f.sizeBytes = size;
    f.overallBitRate = br;
    f.durationMs = dur;
    return f;
}
} // namespace

class TestDuplicateDetector : public QObject
{
    Q_OBJECT
private slots:
    void movedKeepsIdentity();
    void movedNeedsSameBitrate();
    void duplicateGroups();
    void storeRoundTrip();
};

void TestDuplicateDetector::movedKeepsIdentity()
{
    MediaFile old = file("old-id", "Films/A.mkv", 1000, 5000, 7200000);
    old.tmdbId = 42;
    old.tmdbShowId = 1399;
    old.addedAt = QDateTime(QDate(2024, 1, 1), QTime(0, 0), QTimeZone::UTC);
    QList<MediaFile> vanished{old, file("gone", "Films/B.mkv", 2000)};
    QList<MediaFile> found{file("new-id", "Films/2024/A.mkv", 1000, 5000, 7200000)};

    QCOMPARE(DuplicateDetector::matchMoved(vanished, found), 1);
    QCOMPARE(found.first().id, QStringLiteral("old-id"));
    QCOMPARE(found.first().tmdbId, 42);
    QCOMPARE(found.first().tmdbShowId, 1399);
    QCOMPARE(found.first().addedAt, old.addedAt);
    QCOMPARE(vanished.size(), 1);
    QCOMPARE(vanished.first().id, QStringLiteral("gone"));
}

void TestDuplicateDetector::movedNeedsSameBitrate()
{
    QList<MediaFile> vanished{file("old", "A.mkv", 1000, 5000, 100)};
    QList<MediaFile> found{file("new", "B.mkv", 1000, 6000, 100)};
    QCOMPARE(DuplicateDetector::matchMoved(vanished, found), 0);
    QCOMPARE(found.first().id, QStringLiteral("new"));
}

void TestDuplicateDetector::duplicateGroups()
{
    const QList<MediaFile> files{file("a", "x/A.mkv", 1000, 5, 9), file("b", "y/A.mkv", 1000, 5, 9),
                                 file("c", "C.mkv", 1000, 7, 9), file("d", "D.mkv", 3000)};
    const QHash<QString, int> groups = DuplicateDetector::duplicateGroups(files);
    QCOMPARE(groups.size(), 2);
    QCOMPARE(groups.value("a"), groups.value("b"));
    QVERIFY(!groups.contains("c"));
    QVERIFY(!groups.contains("d"));
}

void TestDuplicateDetector::storeRoundTrip()
{
    QTemporaryDir dir;
    JsonLibraryStore store(dir.filePath("library.json"));
    MediaFile f = file("id1", "Films/Dune (2021)/Dune.mkv", 123456789012, 40000000, 9360000);
    f.title = "Dune";
    f.year = 2021;
    f.hasMediaInfo = true;
    f.video.width = 3840;
    f.video.format = "HEVC";
    f.video.hdrFormat = "Dolby Vision";
    f.audio.append({"de", "E-AC-3", "Deutsch", 6, 640000, true, false});
    f.subtitles.append({"en", "PGS", "Forced", false, true});
    f.modified = QDateTime(QDate(2024, 5, 1), QTime(12, 0), QTimeZone::UTC);
    f.tmdbId = 438631;
    QVERIFY(store.save({f}));

    const QList<MediaFile> loaded = store.load();
    QCOMPARE(loaded.size(), 1);
    const MediaFile &g = loaded.first();
    QCOMPARE(g.sizeBytes, f.sizeBytes);
    QCOMPARE(g.video.hdrFormat, f.video.hdrFormat);
    QCOMPARE(g.audio.first().channels, 6);
    QVERIFY(g.audio.first().isDefault);
    QVERIFY(g.subtitles.first().forced);
    QCOMPARE(g.modified, f.modified);
    QCOMPARE(g.tmdbId, 438631);
    QCOMPARE(g.mediaType, QStringLiteral("movie"));
}

QTEST_GUILESS_MAIN(TestDuplicateDetector)
#include "tst_duplicatedetector.moc"
