#include "badgeclassifier.h"
#include "languages.h"

#include <QTest>

class TestBadgeClassifier : public QObject
{
    Q_OBJECT
private slots:
    void resolution_data();
    void resolution();
    void codecAndHdr();
    void languages();
};

void TestBadgeClassifier::resolution_data()
{
    QTest::addColumn<int>("w");
    QTest::addColumn<int>("h");
    QTest::addColumn<QString>("badge");
    QTest::newRow("uhd") << 3840 << 2160 << "4K";
    QTest::newRow("uhd scope") << 3840 << 1600 << "4K";
    QTest::newRow("fhd") << 1920 << 1080 << "1080p";
    QTest::newRow("fhd scope") << 1920 << 800 << "1080p";
    QTest::newRow("hd") << 1280 << 720 << "720p";
    QTest::newRow("hd scope") << 1280 << 536 << "720p";
    QTest::newRow("pal") << 720 << 576 << "SD";
    QTest::newRow("none") << 0 << 0 << "";
}

void TestBadgeClassifier::resolution()
{
    QFETCH(int, w);
    QFETCH(int, h);
    QFETCH(QString, badge);
    VideoInfo v;
    v.width = w;
    v.height = h;
    QCOMPARE(BadgeClassifier::resolution(v), badge);
}

void TestBadgeClassifier::codecAndHdr()
{
    VideoInfo v;
    v.format = "AVC";
    QCOMPARE(BadgeClassifier::codec(v), QStringLiteral("H.264"));
    v.format = "HEVC";
    QCOMPARE(BadgeClassifier::codec(v), QStringLiteral("HEVC"));
    v.format = "MPEG Video";
    QCOMPARE(BadgeClassifier::codec(v), QStringLiteral("MPEG-2"));
    v.format = "AV1";
    QCOMPARE(BadgeClassifier::codec(v), QStringLiteral("AV1"));

    QCOMPARE(BadgeClassifier::hdr(v), QString());
    v.hdrFormat = "SMPTE ST 2086";
    QCOMPARE(BadgeClassifier::hdr(v), QStringLiteral("HDR"));
    v.hdrFormat = "Dolby Vision / SMPTE ST 2086";
    QCOMPARE(BadgeClassifier::hdr(v), QStringLiteral("DV"));

    QCOMPARE(BadgeClassifier::channelLayout(6), QStringLiteral("5.1"));
    QCOMPARE(BadgeClassifier::channelLayout(8), QStringLiteral("7.1"));
}

void TestBadgeClassifier::languages()
{
    QCOMPARE(Languages::normalize("de"), QStringLiteral("de"));
    QCOMPARE(Languages::normalize("ger"), QStringLiteral("de"));
    QCOMPARE(Languages::normalize("deu"), QStringLiteral("de"));
    QCOMPARE(Languages::normalize("de-CH"), QStringLiteral("de"));
    QCOMPARE(Languages::normalize("EN"), QStringLiteral("en"));
    QCOMPARE(Languages::normalize("und"), QString());
    QCOMPARE(Languages::displayName("de"), QStringLiteral("German"));
}

QTEST_GUILESS_MAIN(TestBadgeClassifier)
#include "tst_badgeclassifier.moc"
