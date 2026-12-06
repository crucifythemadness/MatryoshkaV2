#include "jsonfile.h"
#include "librarystore.h"

#include <QJsonArray>
#include <QTemporaryDir>
#include <QTest>

namespace {
MediaFile file(const QString &id, const QString &path)
{
    MediaFile f;
    f.id = id;
    f.volumeId = "ser:1";
    f.relativePath = path;
    f.sizeBytes = 1000;
    return f;
}
} // namespace

class TestLibraryStore : public QObject
{
    Q_OBJECT
private slots:
    void episodeRoundTrip();
    void movieOmitsEpisodeKeys();
    void migratesVersion1();
    void currentVersionIsNotMigrated();
    void version2IsReparsed();
};

void TestLibraryStore::episodeRoundTrip()
{
    QTemporaryDir dir;
    JsonLibraryStore store(dir.filePath("library.json"));
    MediaFile f = file("e1", "Series/Dark (2017)/Season 01/Dark - S01E01E02.mkv");
    f.mediaType = "episode";
    f.showTitle = "Dark";
    f.showYear = 2017;
    f.season = 1;
    f.episode = 1;
    f.episodeEnd = 2;
    f.episodeTitle = "Secrets";
    f.tmdbShowId = 70523;
    f.mediaTypeManual = true;
    QVERIFY(store.save({f}));

    const QList<MediaFile> loaded = store.load();
    QCOMPARE(loaded.size(), 1);
    const MediaFile &g = loaded.first();
    QVERIFY(g.isEpisode());
    QCOMPARE(g.showTitle, f.showTitle);
    QCOMPARE(g.showYear, 2017);
    QCOMPARE(g.episodeLabel(), QString("S01E01-E02"));
    QCOMPARE(g.episodeTitle, f.episodeTitle);
    QCOMPARE(g.tmdbShowId, 70523);
    QVERIFY(g.mediaTypeManual);
    QVERIFY(!store.migratedOnLastLoad());
}

void TestLibraryStore::movieOmitsEpisodeKeys()
{
    const QJsonObject o = file("m", "Films/Heat (1995)/Heat.mkv").toJson();
    for (const char *key : {"show", "s", "e", "e2", "epTitle", "tmdbShow", "typeManual"})
        QVERIFY2(!o.contains(QLatin1String(key)), key);
}

void TestLibraryStore::migratesVersion1()
{
    QTemporaryDir dir;
    MediaFile episode = file("e", "Series/Dark (2017)/Season 01/Dark - S01E03.mkv");
    episode.title = "Dark - S01E03";        // how version 1 parsed it
    episode.tmdbId = 1234;                   // automatic (wrong) movie match
    episode.tmdbCheckedAt = QDateTime::currentDateTimeUtc();
    episode.playCount = 2;
    episode.lastPlayedAt = QDateTime(QDate(2026, 1, 2), QTime(20, 0), QTimeZone::UTC);
    MediaFile pinned = file("p", "Docs/Season 01/Planet Earth S01E01.mkv");
    pinned.tmdbId = 777;                     // the user chose a movie via "Fix match"
    pinned.tmdbManual = true;
    const MediaFile movie = file("m", "Films/Heat (1995)/Heat.mkv");
    QJsonArray files{episode.toJson(), pinned.toJson(), movie.toJson()};
    QVERIFY(JsonFile::writeObject(dir.filePath("library.json"), {{"version", 1}, {"files", files}}));

    JsonLibraryStore store(dir.filePath("library.json"));
    const QList<MediaFile> loaded = store.load();
    QVERIFY(store.migratedOnLastLoad());
    QCOMPARE(loaded.size(), 3);

    const MediaFile &e = loaded.at(0);
    QVERIFY(e.isEpisode());
    QCOMPARE(e.title, QString("Dark"));
    QCOMPARE(e.episodeLabel(), QString("S01E03"));
    QCOMPARE(e.tmdbId, 0);
    QVERIFY(!e.tmdbCheckedAt.isValid());
    QCOMPARE(e.id, QString("e"));
    QCOMPARE(e.playCount, 2);
    QCOMPARE(e.lastPlayedAt, episode.lastPlayedAt);

    const MediaFile &p = loaded.at(1);
    QVERIFY(!p.isEpisode());
    QVERIFY(p.mediaTypeManual);
    QCOMPARE(p.tmdbId, 777);

    QVERIFY(!loaded.at(2).isEpisode());
    QCOMPARE(loaded.at(2).title, QString("Heat"));
}

void TestLibraryStore::currentVersionIsNotMigrated()
{
    QTemporaryDir dir;
    JsonLibraryStore store(dir.filePath("library.json"));
    MediaFile odd = file("x", "Series/Show/Season 01/S01E01.mkv");
    odd.title = "Kept";                      // not re-parsed once stored in the current format
    QVERIFY(store.save({odd}));
    const QList<MediaFile> loaded = store.load();
    QVERIFY(!store.migratedOnLastLoad());
    QCOMPARE(loaded.first().title, QString("Kept"));
}

// 1.0.0: the parser learnt per-episode release folders; version 2 libraries
// are re-parsed once, keeping the user's state.
void TestLibraryStore::version2IsReparsed()
{
    QTemporaryDir dir;
    MediaFile e = file("z", "HD Series/ZeroZeroZero (2019)/ZeroZeroZero.S01E01.Der.Deal.GERMAN.DL.1080p.BluRay.x264-PL3X"
                            "/pl3x-zerozerozero.s01e01-1080p.mkv");
    e.mediaType = "episode";
    e.showTitle = e.title = "pl3x-zerozerozero";   // how 0.7 parsed it
    e.season = e.episode = 1;
    e.playCount = 1;
    QVERIFY(JsonFile::writeObject(dir.filePath("library.json"), {{"version", 2}, {"files", QJsonArray{e.toJson()}}}));

    JsonLibraryStore store(dir.filePath("library.json"));
    const QList<MediaFile> loaded = store.load();
    QVERIFY(store.migratedOnLastLoad());
    QCOMPARE(loaded.first().showTitle, QString("ZeroZeroZero"));
    QCOMPARE(loaded.first().showYear, 2019);
    QCOMPARE(loaded.first().episodeTitle, QString("Der Deal"));
    QCOMPARE(loaded.first().playCount, 1);
}

QTEST_GUILESS_MAIN(TestLibraryStore)
#include "tst_librarystore.moc"
