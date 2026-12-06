#include "mediafile.h"
#include "titleparser.h"

#include <QTest>

class TestTitleParser : public QObject
{
    Q_OBJECT
private slots:
    void parse_data();
    void parse();
    void episode_data();
    void episode();
    void notEpisode_data();
    void notEpisode();
    void seasonFolder();
    void applyTo();
};

void TestTitleParser::parse_data()
{
    QTest::addColumn<QString>("folder");
    QTest::addColumn<QString>("file");
    QTest::addColumn<QString>("title");
    QTest::addColumn<int>("year");

    // The user's convention: "Title (Year)" folders.
    QTest::newRow("simple") << "7 Days (2010)" << "7 Days.mkv" << "7 Days" << 2010;
    QTest::newRow("long") << "A House of Dynamite (2025)" << "A House of Dynamite.mkv" << "A House of Dynamite" << 2025;
    QTest::newRow("suffix") << "Kraehen (2023) - German Documentation" << "Kraehen.mkv" << "Kraehen" << 2023;
    QTest::newRow("dash in title") << "Hans Zimmer - Hollywood Rebel (2022)" << "x.mkv" << "Hans Zimmer - Hollywood Rebel" << 2022;
    // Release-style file names when the folder has no year.
    QTest::newRow("scene") << "The epstein files 2024" << "the.epstein.files.2024.1080p.hdtv.h264-cbfm.mkv"
                           << "the epstein files" << 2024;
    QTest::newRow("date name") << "Aktenzeichen XY Ungeloest"
                               << "aktenzeichen.xy.ungeloest.2021.04.21.german.720p.web.x264-tvknow.mkv"
                               << "aktenzeichen xy ungeloest" << 2021;
    QTest::newRow("tag only") << "Docs" << "ind-dasdrittereichinfarbe-e01-720p.mkv"
                              << "ind-dasdrittereichinfarbe-e01-720p" << 0;
    QTest::newRow("year first word") << "" << "1917.2019.2160p.uhd.mkv" << "1917" << 2019;
    QTest::newRow("plain") << "" << "Heat.mkv" << "Heat" << 0;
}

void TestTitleParser::parse()
{
    QFETCH(QString, folder);
    QFETCH(QString, file);
    QFETCH(QString, title);
    QFETCH(int, year);
    const ParsedTitle p = TitleParser::parse(folder, file);
    QCOMPARE(p.title, title);
    QCOMPARE(p.year, year);
}

void TestTitleParser::episode_data()
{
    QTest::addColumn<QString>("grand");
    QTest::addColumn<QString>("folder");
    QTest::addColumn<QString>("file");
    QTest::addColumn<QString>("show");
    QTest::addColumn<int>("showYear");
    QTest::addColumn<int>("season");
    QTest::addColumn<int>("episode");
    QTest::addColumn<int>("episodeEnd");
    QTest::addColumn<QString>("title");

    QTest::newRow("season folder") << "Show Name (2019)" << "Season 01" << "Show Name - S01E02 - Pilot.mkv"
                                   << "Show Name" << 2019 << 1 << 2 << 0 << "Pilot";
    QTest::newRow("scene") << "" << "Series" << "Show.Name.S01E02.Episode.Title.1080p.WEB.h264-GRP.mkv"
                           << "Show Name" << 0 << 1 << 2 << 0 << "Episode Title";
    QTest::newRow("year in scene name") << "" << "Series" << "The.Office.2005.S03E10.720p.mkv"
                                        << "The Office" << 2005 << 3 << 10 << 0 << "";
    QTest::newRow("marker only") << "" << "Dark (2017)" << "S02E05.mkv" << "Dark" << 2017 << 2 << 5 << 0 << "";
    QTest::newRow("plain show folder") << "" << "Dark" << "s2e5.mkv" << "Dark" << 0 << 2 << 5 << 0 << "";
    QTest::newRow("NxNN") << "" << "Shows" << "Show Name 1x02 Title.mkv" << "Show Name" << 0 << 1 << 2 << 0 << "Title";
    QTest::newRow("multi") << "Show (2010)" << "Season 1" << "Show - S01E01E02.mkv" << "Show" << 2010 << 1 << 1 << 2 << "";
    QTest::newRow("multi dash") << "" << "X" << "Show.S01E01-E02.mkv" << "Show" << 0 << 1 << 1 << 2 << "";
    QTest::newRow("multi short") << "" << "X" << "Show S01E01-02.mkv" << "Show" << 0 << 1 << 1 << 2 << "";
    QTest::newRow("staffel number") << "Tatort" << "Staffel 01" << "05 - Der Titel.mkv"
                                    << "Tatort" << 0 << 1 << 5 << 0 << "Der Titel";
    QTest::newRow("folge") << "Tatort" << "Staffel 2" << "Tatort Folge 7.mkv" << "Tatort" << 0 << 2 << 7 << 0 << "";
    QTest::newRow("specials") << "Doctor Who (2005)" << "Specials" << "Doctor Who - S00E01 - Christmas.mkv"
                              << "Doctor Who" << 2005 << 0 << 1 << 0 << "Christmas";
    QTest::newRow("season folder, no number") << "Show (2020)" << "Season 03" << "Making of.mkv"
                                              << "Show" << 2020 << 3 << 0 << 0 << "Making of";
    QTest::newRow("resolution in title") << "" << "X" << "Show.S01E02.1920x1080.x264.mkv"
                                         << "Show" << 0 << 1 << 2 << 0 << "";
    // Release folder per episode with an obfuscated file name inside (1.0.0).
    QTest::newRow("release folder") << "ZeroZeroZero (2019)"
                                    << "ZeroZeroZero.S01E01.Der.Deal.GERMAN.DL.1080p.BluRay.x264-PL3X"
                                    << "pl3x-zerozerozero.s01e01-1080p.mkv"
                                    << "ZeroZeroZero" << 2019 << 1 << 1 << 0 << "Der Deal";
    QTest::newRow("release folder, plain parent") << "Series"
                                                  << "Show.Name.S02E03.Title.720p.WEB-GRP"
                                                  << "grp-sn.s02e03.mkv"
                                                  << "Show Name" << 0 << 2 << 3 << 0 << "Title";
    QTest::newRow("other episode in folder") << "" << "Show.S01E01.720p" << "Show.S01E02.mkv"
                                             << "Show" << 0 << 1 << 2 << 0 << "";
}

void TestTitleParser::episode()
{
    QFETCH(QString, grand);
    QFETCH(QString, folder);
    QFETCH(QString, file);
    const auto p = TitleParser::parseEpisode(grand, folder, file);
    QVERIFY(p.has_value());
    QTEST(p->show, "show");
    QTEST(p->showYear, "showYear");
    QTEST(p->season, "season");
    QTEST(p->episode, "episode");
    QTEST(p->episodeEnd, "episodeEnd");
    QTEST(p->episodeTitle, "title");
}

void TestTitleParser::notEpisode_data()
{
    QTest::addColumn<QString>("folder");
    QTest::addColumn<QString>("file");
    QTest::newRow("movie") << "Heat (1995)" << "Heat.mkv";
    QTest::newRow("tag only") << "Docs" << "ind-dasdrittereichinfarbe-e01-720p.mkv";
    QTest::newRow("date name") << "Aktenzeichen" << "aktenzeichen.xy.ungeloest.2021.04.21.german.720p.web.x264-tvknow.mkv";
    QTest::newRow("resolution") << "X" << "Movie.1920x1080.x264.mkv";
    QTest::newRow("anime style") << "Show" << "Show - 05.mkv";
    QTest::newRow("word with s") << "X" << "Mass 1 e.mkv";
}

void TestTitleParser::notEpisode()
{
    QFETCH(QString, folder);
    QFETCH(QString, file);
    QVERIFY(!TitleParser::parseEpisode(QString(), folder, file).has_value());
}

void TestTitleParser::seasonFolder()
{
    QCOMPARE(TitleParser::seasonFromFolder("Season 01"), 1);
    QCOMPARE(TitleParser::seasonFromFolder("season.2"), 2);
    QCOMPARE(TitleParser::seasonFromFolder("Staffel 10"), 10);
    QCOMPARE(TitleParser::seasonFromFolder("Saison 3"), 3);
    QCOMPARE(TitleParser::seasonFromFolder("Specials"), 0);
    QCOMPARE(TitleParser::seasonFromFolder("Heat (1995)"), -1);
    QCOMPARE(TitleParser::seasonFromFolder("Season of the Witch (2011)"), -1);
}

void TestTitleParser::applyTo()
{
    MediaFile f;
    f.relativePath = "Series/Dark (2017)/Season 01/Dark - S01E03 - Past and Present.mkv";
    TitleParser::applyTo(f);
    QVERIFY(f.isEpisode());
    QCOMPARE(f.title, QString("Dark"));
    QCOMPARE(f.year, 2017);
    QCOMPARE(f.episodeLabel(), QString("S01E03"));
    QCOMPARE(f.episodeTitle, QString("Past and Present"));

    // A movie forced by the user stays a movie, with the movie title.
    f.mediaTypeManual = true;
    f.mediaType = "movie";
    TitleParser::applyTo(f);
    QVERIFY(!f.isEpisode());
    QCOMPARE(f.season, 0);

    // Re-parsing a file that is no longer an episode clears the episode fields.
    MediaFile m;
    m.relativePath = "Movies/Heat (1995)/Heat.mkv";
    m.mediaType = "episode";
    m.season = 2;
    TitleParser::applyTo(m);
    QVERIFY(!m.isEpisode());
    QCOMPARE(m.title, QString("Heat"));
    QCOMPARE(m.season, 0);
}

QTEST_GUILESS_MAIN(TestTitleParser)
#include "tst_titleparser.moc"
