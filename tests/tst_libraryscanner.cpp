#include "libraryscanner.h"
#include "librarystore.h"
#include "volumeid.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

// Uses real files in a temp dir and a fake reader (no MediaInfo needed): the
// "bitrate" is derived from the file size so moved files keep their key.
class TestLibraryScanner : public QObject
{
    Q_OBJECT
private slots:
    void init();
    void discoversAndReads();
    void recognisesEpisodes();
    void reusesUnchangedAndDetectsChanges();
    void unchangedAfterJsonRoundTrip();
    void detectsMovedFile();
    void renamedFolderUpdatesYearAndRematches();
    void keepsEntriesOfUnscannedRoots();
    void extensionFilter();
    void skipsDiscFolders();
    void cancelAppliesNothing();

private:
    void write(const QString &rel, int size);
    ScanRequest request(const QList<MediaFile> &existing = {}) const;
    ScanResult scan(const QList<MediaFile> &existing = {});

    std::unique_ptr<QTemporaryDir> m_dir;
    ScanRoot m_root;
    int m_reads = 0;
};

void TestLibraryScanner::init()
{
    m_dir = std::make_unique<QTemporaryDir>();
    const QString path = QDir(m_dir->path()).absolutePath();
    const VolumeIdentity v = VolumeId::identify(path);
    QVERIFY(v.isValid());
    m_root = {v.id, VolumeId::relativePath(v.mountRoot, path), v.mountRoot, false};
    m_reads = 0;
}

void TestLibraryScanner::write(const QString &rel, int size)
{
    const QString abs = m_dir->filePath(rel);
    QDir().mkpath(QFileInfo(abs).absolutePath());
    QFile f(abs);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(QByteArray(size, 'x'));
}

ScanRequest TestLibraryScanner::request(const QList<MediaFile> &existing) const
{
    ScanRequest r;
    r.roots = {m_root};
    r.existing = existing;
    r.threads = 2;
    return r;
}

ScanResult TestLibraryScanner::scan(const QList<MediaFile> &existing)
{
    LibraryScanner scanner;
    scanner.setReader([this](const QString &path) {
        ++m_reads;
        MediaFile f;
        f.hasMediaInfo = true;
        f.overallBitRate = QFileInfo(path).size() * 8;
        f.video.width = 1920;
        return std::optional<MediaFile>(f);
    });
    return scanner.run(request(existing));
}

void TestLibraryScanner::discoversAndReads()
{
    write("Dune (2021)/Dune.mkv", 100);
    write("Heat (1995)/Heat.mkv", 200);
    write("Heat (1995)/notes.txt", 10);
    const ScanResult r = scan();
    QCOMPARE(r.added, 2);
    QCOMPARE(r.files.size(), 2);
    QCOMPARE(m_reads, 2);
    QStringList titles;
    for (const MediaFile &f : r.files) {
        titles << f.title;
        QVERIFY(!f.id.isEmpty());
        QVERIFY(f.relativePath.endsWith(".mkv"));
    }
    titles.sort();
    QCOMPARE(titles, QStringList({"Dune", "Heat"}));
}

void TestLibraryScanner::recognisesEpisodes()
{
    write("Dark (2017)/Season 01/Dark - S01E02 - Lies.mkv", 100);
    write("Heat (1995)/Heat.mkv", 200);
    const ScanResult r = scan();
    QCOMPARE(r.files.size(), 2);
    for (const MediaFile &f : r.files) {
        if (f.fileName() == "Heat.mkv") {
            QVERIFY(!f.isEpisode());
            continue;
        }
        QVERIFY(f.isEpisode());
        QCOMPARE(f.title, QString("Dark"));
        QCOMPARE(f.showYear, 2017);
        QCOMPARE(f.episodeLabel(), QString("S01E02"));
        QCOMPARE(f.episodeTitle, QString("Lies"));
    }
}

void TestLibraryScanner::reusesUnchangedAndDetectsChanges()
{
    write("A (2001)/A.mkv", 100);
    write("B (2002)/B.mkv", 100);
    const ScanResult first = scan();
    m_reads = 0;
    QTest::qWait(1100); // mtime resolution on some filesystems
    write("B (2002)/B.mkv", 150);
    QFile::remove(m_dir->filePath("A (2001)/A.mkv"));
    write("C (2003)/C.mkv", 300);
    const ScanResult second = scan(first.files);
    QCOMPARE(second.unchanged, 0);
    QCOMPARE(second.updated, 1);
    QCOMPARE(second.added, 1);
    QCOMPARE(second.removed, 1);
    QCOMPARE(m_reads, 2);
    QCOMPARE(second.files.size(), 2);

    m_reads = 0;
    const ScanResult third = scan(second.files);
    QCOMPARE(third.unchanged, 2);
    QCOMPARE(m_reads, 0);
}

void TestLibraryScanner::unchangedAfterJsonRoundTrip()
{
    // Regression: mtimes lost their milliseconds in library.json, so after a
    // restart nearly every file was read again.
    write("A (2001)/A.mkv", 100);
    write("B (2002)/B.mkv", 200);
    const ScanResult first = scan();
    JsonLibraryStore store(m_dir->filePath("library.json"));
    QVERIFY(store.save(first.files));
    m_reads = 0;
    const ScanResult second = scan(store.load());
    QCOMPARE(second.unchanged, 2);
    QCOMPARE(m_reads, 0);
}

void TestLibraryScanner::detectsMovedFile()
{
    write("Inbox/Dune.mkv", 123);
    const ScanResult first = scan();
    const QString id = first.files.first().id;
    QVERIFY(QDir().mkpath(m_dir->filePath("Dune (2021)")));
    QVERIFY(QFile::rename(m_dir->filePath("Inbox/Dune.mkv"), m_dir->filePath("Dune (2021)/Dune.mkv")));
    const ScanResult second = scan(first.files);
    QCOMPARE(second.moved, 1);
    QCOMPARE(second.added, 0);
    QCOMPARE(second.removed, 0);
    QCOMPARE(second.files.size(), 1);
    QCOMPARE(second.files.first().id, id);
    QCOMPARE(second.files.first().title, QStringLiteral("Dune"));
}

// Reported 2026-10-27: the folder was renamed to fix a wrong year, but the
// library kept showing the old year (the TMDB match from the old name won).
void TestLibraryScanner::renamedFolderUpdatesYearAndRematches()
{
    write("Arrival (2015)/Arrival (2015).mkv", 123);
    ScanResult first = scan();
    MediaFile &matched = first.files.first();
    matched.tmdbId = 111;
    matched.tmdbCheckedAt = QDateTime::currentDateTimeUtc();
    matched.playCount = 2;
    QVERIFY(QDir(m_dir->path()).rename("Arrival (2015)", "Arrival (2016)"));
    QVERIFY(QFile::rename(m_dir->filePath("Arrival (2016)/Arrival (2015).mkv"),
                          m_dir->filePath("Arrival (2016)/Arrival (2016).mkv")));

    const ScanResult second = scan(first.files);
    QCOMPARE(second.moved, 1);
    QCOMPARE(second.files.size(), 1);
    const MediaFile &f = second.files.first();
    QCOMPARE(f.id, matched.id);
    QCOMPARE(f.playCount, 2);
    QCOMPARE(f.year, 2016);
    QCOMPARE(f.tmdbId, 0);                  // TMDB matches it again after the scan
    QVERIFY(!f.tmdbCheckedAt.isValid());
}

void TestLibraryScanner::keepsEntriesOfUnscannedRoots()
{
    MediaFile offline;
    offline.id = "offline";
    offline.volumeId = "ser:DEADBEEF";
    offline.relativePath = "Films/Heat.mkv";
    write("Dune.mkv", 10);
    const ScanResult r = scan({offline});
    QCOMPARE(r.files.size(), 2);
    QCOMPARE(r.removed, 0);
}

void TestLibraryScanner::extensionFilter()
{
    write("a.mkv", 10);
    write("b.MKV", 10);
    write("c.mp4", 10);
    write("d.m2ts", 10);
    write("e.ts", 10);
    write("f.webm", 10);
    write("g.avi", 10);
    LibraryScanner scanner;
    scanner.setReader([](const QString &) { return std::optional<MediaFile>(MediaFile{}); });
    ScanRequest r = request();
    QCOMPARE(scanner.run(r).files.size(), 6); // the defaults: everything but .avi
    r.extensions = {"mkv"};
    QCOMPARE(scanner.run(r).files.size(), 2);
    r.extensions = {"mkv", ".avi"};
    QCOMPARE(scanner.run(r).files.size(), 3);
}

void TestLibraryScanner::skipsDiscFolders()
{
    write("Dune (2021)/Dune.m2ts", 10);
    write("Avatar (2009)/BDMV/STREAM/00001.m2ts", 10);
    write("Avatar (2009)/BDMV/STREAM/00002.m2ts", 10);
    write("Camera/AVCHD/bdmv/stream/00000.mts", 10);
    write("Heat (1995)/VIDEO_TS/VTS_01_1.vob", 10);
    write("Odd/BDMV.mkv", 10); // a file named like a disc folder is kept
    LibraryScanner scanner;
    scanner.setReader([](const QString &) { return std::optional<MediaFile>(MediaFile{}); });
    ScanRequest r = request();
    r.extensions << "vob";
    QCOMPARE(scanner.run(r).files.size(), 2);

    QVERIFY(LibraryScanner::isInsideDiscFolder("X/BDMV/STREAM/00001.m2ts"));
    QVERIFY(LibraryScanner::isInsideDiscFolder("X\\video_ts\\VTS_01_1.vob"));
    QVERIFY(!LibraryScanner::isInsideDiscFolder("BDMV"));
    QVERIFY(!LibraryScanner::isInsideDiscFolder("X/BDMV.mkv"));
    QVERIFY(!LibraryScanner::isInsideDiscFolder("X/MyBDMV/a.mkv"));
}

void TestLibraryScanner::cancelAppliesNothing()
{
    for (int i = 0; i < 60; ++i)
        write(QStringLiteral("f%1.mkv").arg(i), 10);
    LibraryScanner scanner;
    scanner.setReader([&scanner](const QString &) {
        scanner.cancel(); // cancel while reading the first chunk
        return std::optional<MediaFile>(MediaFile{});
    });
    const ScanResult r = scanner.run(request());
    QVERIFY(r.cancelled);
    QVERIFY(r.files.isEmpty());
}

QTEST_GUILESS_MAIN(TestLibraryScanner)
#include "tst_libraryscanner.moc"
