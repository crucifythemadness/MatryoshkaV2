#include "resumepolicy.h"

#include <QTest>

class TestResumePolicy : public QObject
{
    Q_OBJECT
private slots:
    void positionToStore_data();
    void positionToStore();
    void offerFollowsTheSameRule();
    void formatTime();
};

void TestResumePolicy::positionToStore_data()
{
    QTest::addColumn<qint64>("position");
    QTest::addColumn<qint64>("duration");
    QTest::addColumn<qint64>("expected");
    const qint64 min = 60 * 1000;
    QTest::newRow("first minute") << 59 * 1000LL << 120 * min << 0LL;
    QTest::newRow("one minute in") << min << 120 * min << min;
    QTest::newRow("middle") << 72 * min << 120 * min << 72 * min;
    QTest::newRow("credits (2 min)") << 118 * min + 1 << 120 * min << 0LL;
    QTest::newRow("past 95 %") << 115 * min << 120 * min << 0LL;
    QTest::newRow("just before") << 113 * min << 120 * min << 113 * min;
    QTest::newRow("short clip 95 %") << 290 * 1000LL << 300 * 1000LL << 0LL;   // within 2 min anyway
    QTest::newRow("unknown length") << 72 * min << 0LL << 72 * min;
    QTest::newRow("no position") << -1LL << 120 * min << 0LL;
}

void TestResumePolicy::positionToStore()
{
    QFETCH(qint64, position);
    QFETCH(qint64, duration);
    QFETCH(qint64, expected);
    QCOMPARE(ResumePolicy::positionToStore(position, duration), expected);
}

void TestResumePolicy::offerFollowsTheSameRule()
{
    const qint64 min = 60 * 1000;
    QVERIFY(ResumePolicy::shouldOffer(30 * min, 120 * min));
    QVERIFY(!ResumePolicy::shouldOffer(0, 120 * min));
    QVERIFY(!ResumePolicy::shouldOffer(119 * min, 120 * min));
    QVERIFY(ResumePolicy::shouldOffer(30 * min, 0));   // length unknown (no MediaInfo)
}

void TestResumePolicy::formatTime()
{
    QCOMPARE(ResumePolicy::formatTime(4325000), QStringLiteral("1:12:05"));
    QCOMPARE(ResumePolicy::formatTime(725000), QStringLiteral("12:05"));
    QCOMPARE(ResumePolicy::formatTime(5000), QStringLiteral("0:05"));
    QCOMPARE(ResumePolicy::formatTime(-1), QStringLiteral("0:00"));
}

QTEST_GUILESS_MAIN(TestResumePolicy)
#include "tst_resumepolicy.moc"
