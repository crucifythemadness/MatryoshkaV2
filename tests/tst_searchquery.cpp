#include "searchquery.h"

#include <QTest>

namespace {
LibraryEntry movie(const QString &title, int year, int w, const QString &codec,
                   const QStringList &audio, const QStringList &subs, const QString &hdr = {})
{
    MediaFile f;
    f.id = title;
    f.volumeId = "ser:1";
    f.relativePath = QStringLiteral("Films/%1 (%2)/%1.mkv").arg(title).arg(year);
    f.title = title;
    f.year = year;
    f.video.width = w;
    f.video.height = w * 9 / 16;
    f.video.format = codec;
    f.video.hdrFormat = hdr;
    for (const QString &l : audio)
        f.audio.append({l, "AC-3", {}, 6});
    for (const QString &l : subs)
        f.subtitles.append({l, "PGS", {}});
    return LibraryEntry::from(f, "Black WD 4TB");
}
} // namespace

class TestSearchQuery : public QObject
{
    Q_OBJECT
private slots:
    void tokens();
};

void TestSearchQuery::tokens()
{
    const LibraryEntry dune = movie("Dune", 2021, 3840, "HEVC", {"en", "de"}, {"de"}, "Dolby Vision");
    const LibraryEntry heat = movie("Heat", 1995, 1920, "AVC", {"en"}, {"de", "en"});

    QVERIFY(SearchQuery("").matches(dune, true));
    QVERIFY(SearchQuery("4k").matches(dune, true));
    QVERIFY(!SearchQuery("4k").matches(heat, true));
    QVERIFY(SearchQuery("hevc audio:de").matches(dune, true));
    QVERIFY(!SearchQuery("hevc audio:de").matches(heat, true));
    QVERIFY(SearchQuery("audio:german").matches(dune, true));
    QVERIFY(SearchQuery("audio:ger").matches(dune, true));
    QVERIFY(SearchQuery("sub:en").matches(heat, true));
    QVERIFY(SearchQuery("dv").matches(dune, true));
    QVERIFY(SearchQuery("hdr").matches(dune, true));
    QVERIFY(!SearchQuery("hdr").matches(heat, true));
    QVERIFY(SearchQuery("h264 1995").matches(heat, true));
    QVERIFY(SearchQuery("year:2021").matches(dune, true));
    QVERIFY(SearchQuery("HEA").matches(heat, true));
    QVERIFY(SearchQuery("black wd").matches(heat, true));     // drive name
    QVERIFY(SearchQuery("\"heat (1995)\"").matches(heat, true)); // folder name, quoted
    QVERIFY(SearchQuery("offline").matches(heat, false));
    QVERIFY(!SearchQuery("online").matches(heat, false));
    QVERIFY(!SearchQuery("dup").matches(heat, true));
}

QTEST_GUILESS_MAIN(TestSearchQuery)
#include "tst_searchquery.moc"
