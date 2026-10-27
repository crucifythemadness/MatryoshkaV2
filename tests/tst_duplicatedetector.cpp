#include "duplicatedetector.h"
#include "librarystore.h"
#include "titleparser.h"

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
    void renamedDropsAutomaticMatch();
    void renamedKeepsManualMatch();
    void renamedShowDropsShowMatch();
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

namespace {
// A matched movie on disk, parsed like the scanner does.
MediaFile movie(const QString &id, const QString &path, int tmdbId)
{
    MediaFile f = file(id, path, 1000, 5000, 7200000);
    TitleParser::applyTo(f);
    f.tmdbId = tmdbId;
    if (tmdbId > 0)
        f.tmdbCheckedAt = QDateTime(QDate(2026, 10, 1), QTime(0, 0), QTimeZone::UTC);
    return f;
}
} // namespace

// The user renamed "Arrival (2015)" to fix the year: the match made from the
// wrong year must go, so TMDB matches again. History stays.
void TestDuplicateDetector::renamedDropsAutomaticMatch()
{
    MediaFile old = movie("old-id", "Films/Arrival (2015)/Arrival (2015).mkv", 111);
    old.playCount = 3;
    QList<MediaFile> vanished{old};
    QList<MediaFile> found{movie("new-id", "Films/Arrival (2016)/Arrival (2016).mkv", 0)};

    QCOMPARE(DuplicateDetector::matchMoved(vanished, found), 1);
    const MediaFile &f = found.first();
    QCOMPARE(f.id, QStringLiteral("old-id"));
    QCOMPARE(f.playCount, 3);
    QCOMPARE(f.year, 2016);
    QCOMPARE(f.tmdbId, 0);
    QVERIFY(!f.tmdbCheckedAt.isValid());

    // Moved without renaming (other folder, same name): the match stays.
    QList<MediaFile> vanished2{old};
    QList<MediaFile> found2{movie("new-id", "Archive/Arrival (2015)/Arrival (2015).mkv", 0)};
    QCOMPARE(DuplicateDetector::matchMoved(vanished2, found2), 1);
    QCOMPARE(found2.first().tmdbId, 111);
    QVERIFY(found2.first().tmdbCheckedAt.isValid());
}

void TestDuplicateDetector::renamedKeepsManualMatch()
{
    MediaFile old = movie("old-id", "Films/Arrival (2015)/Arrival (2015).mkv", 111);
    old.tmdbManual = true;
    QList<MediaFile> vanished{old};
    QList<MediaFile> found{movie("new-id", "Films/Arrival (2016)/Arrival (2016).mkv", 0)};

    QCOMPARE(DuplicateDetector::matchMoved(vanished, found), 1);
    QCOMPARE(found.first().tmdbId, 111);
    QVERIFY(found.first().tmdbManual);
}

void TestDuplicateDetector::renamedShowDropsShowMatch()
{
    MediaFile old = movie("old-id", "Series/Dark (2016)/Season 01/Dark S01E01.mkv", 0);
    old.tmdbShowId = 70523;
    old.tmdbCheckedAt = QDateTime(QDate(2026, 10, 1), QTime(0, 0), QTimeZone::UTC);
    QVERIFY(old.isEpisode());
    QList<MediaFile> vanished{old};
    QList<MediaFile> found{movie("new-id", "Series/Dark (2017)/Season 01/Dark S01E01.mkv", 0)};

    QCOMPARE(DuplicateDetector::matchMoved(vanished, found), 1);
    QCOMPARE(found.first().showYear, 2017);
    QCOMPARE(found.first().tmdbShowId, 0);
    QVERIFY(!found.first().tmdbCheckedAt.isValid());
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
