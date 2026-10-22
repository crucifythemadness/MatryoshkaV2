#include "tmdbcache.h"
#include "tmdbmatcher.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

namespace {
TmdbSearchResult result(int id, const QString &title, const QString &date, const QString &original = {})
{
    TmdbSearchResult r;
    r.id = id;
    r.title = title;
    r.originalTitle = original.isEmpty() ? title : original;
    r.releaseDate = date;
    return r;
}
} // namespace

class TestTmdbMatcher : public QObject
{
    Q_OBJECT
private slots:
    void normalize();
    void matchesUmlautsAndPunctuation();
    void yearDecidesBetweenRemakes();
    void rejectsDifferentTitles();
    void originalTitleCounts();
    void cacheExpiry();
    void tvSearchResults();
};

void TestTmdbMatcher::normalize()
{
    QCOMPARE(TmdbMatcher::normalize("Krähen"), QStringLiteral("kraehen"));
    QCOMPARE(TmdbMatcher::normalize("Avatar: Fire and Ash"), QStringLiteral("avatar fire and ash"));
    QCOMPARE(TmdbMatcher::normalize("Avatar - Fire and Ash"), QStringLiteral("avatar fire and ash"));
    QCOMPARE(TmdbMatcher::normalize("Amélie"), QStringLiteral("amelie"));
    QCOMPARE(TmdbMatcher::normalize("Fast & Furious"), QStringLiteral("fast and furious"));
}

void TestTmdbMatcher::matchesUmlautsAndPunctuation()
{
    const QList<TmdbSearchResult> r{result(1, "Krähen", "2023-05-04")};
    QCOMPARE(TmdbMatcher::bestMatch(r, "Kraehen", 2023), 0);
    const QList<TmdbSearchResult> r2{result(2, "Die Lautlosen – Der perfekte Coup", "2024-01-01")};
    QCOMPARE(TmdbMatcher::bestMatch(r2, "Die Lautlosen - Der perfekte Coup", 2024), 0);
}

void TestTmdbMatcher::yearDecidesBetweenRemakes()
{
    const QList<TmdbSearchResult> r{result(1, "Heat", "2013-01-01"), result(2, "Heat", "1995-12-15")};
    QCOMPARE(TmdbMatcher::bestMatch(r, "Heat", 1995), 1);
    QCOMPARE(TmdbMatcher::bestMatch(r, "Heat", 1994), 1);         // ±1 year
    QCOMPARE(TmdbMatcher::bestMatch({r.at(0)}, "Heat", 1995), -1); // only the remake: no match
    QCOMPARE(TmdbMatcher::bestMatch(r, "Heat", 0), 0);             // year unknown: first (most relevant)
}

void TestTmdbMatcher::rejectsDifferentTitles()
{
    const QList<TmdbSearchResult> r{result(1, "Krähenkönig", "2023-01-01"), result(2, "Brick Mansions", "2014-01-01")};
    QCOMPARE(TmdbMatcher::bestMatch(r, "Kraehen", 2023), -1);
    QCOMPARE(TmdbMatcher::bestMatch(r, "Brick", 2014), -1);
}

void TestTmdbMatcher::originalTitleCounts()
{
    const QList<TmdbSearchResult> r{result(10, "Das Leben der Anderen", "2006-03-23", "The Lives of Others")};
    QCOMPARE(TmdbMatcher::bestMatch(r, "The Lives of Others", 2006), 0);
}

void TestTmdbMatcher::cacheExpiry()
{
    const QDateTime now = QDateTime::currentDateTimeUtc();
    TmdbMovie m;
    m.id = 5;
    m.fetchedAt = now.addDays(-10);
    QVERIFY(!TmdbCache::needsRefresh(m, now));
    m.fetchedAt = now.addDays(-151);
    QVERIFY(TmdbCache::needsRefresh(m, now));
    QVERIFY(!TmdbCache::isExpired(m, now));
    m.fetchedAt = now.addDays(-181);
    QVERIFY(TmdbCache::isExpired(m, now));

    QTemporaryDir dir;
    TmdbCache cache(dir.filePath("tmdb"), dir.filePath("covers"));
    m.title = "Test";
    m.cast = {{"A", "Role"}};
    cache.store(m);
    cache.storeImage(5, false, "IMG");
    TmdbCache reloaded(dir.filePath("tmdb"), dir.filePath("covers"));
    reloaded.loadAll();
    QVERIFY(reloaded.movie(5).has_value());
    QCOMPARE(reloaded.movie(5)->cast.first().character, QStringLiteral("Role"));
    QVERIFY(!reloaded.posterFile(5).isEmpty());
    QCOMPARE(reloaded.idsNeedingRefresh(now), QList<int>({5}));
}

void TestTmdbMatcher::tvSearchResults()
{
    // search/tv names the fields differently (name, original_name, first_air_date).
    const QJsonArray json{QJsonObject{{"id", 1399}, {"name", "Haus des Geldes"}, {"original_name", "La casa de papel"},
                                      {"first_air_date", "2017-05-02"}}};
    const QList<TmdbSearchResult> results = TmdbSearchResult::fromSearchJson(json);
    QCOMPARE(results.first().title, QStringLiteral("Haus des Geldes"));
    QCOMPARE(results.first().originalTitle, QStringLiteral("La casa de papel"));
    QCOMPARE(results.first().year(), 2017);
    QCOMPARE(TmdbMatcher::bestMatch(results, "La Casa de Papel", 2017), 0);
}

QTEST_GUILESS_MAIN(TestTmdbMatcher)
#include "tst_tmdbmatcher.moc"
