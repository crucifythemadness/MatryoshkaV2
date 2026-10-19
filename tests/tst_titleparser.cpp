#include "titleparser.h"

#include <QTest>

class TestTitleParser : public QObject
{
    Q_OBJECT
private slots:
    void parse_data();
    void parse();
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

QTEST_GUILESS_MAIN(TestTitleParser)
#include "tst_titleparser.moc"
