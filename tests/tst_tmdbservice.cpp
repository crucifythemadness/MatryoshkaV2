#include "tmdbservice.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTest>
#include <QUrlQuery>

// A tiny fake TMDB (HTTP/1.1 over QTcpServer) so the whole pipeline - search,
// match, details, fallback language, images, cache - runs without network.
class FakeTmdb : public QObject
{
    Q_OBJECT
public:
    QStringList requests;            // "path?query" of every request
    int busyCount = 1;               // how many times "Busy" answers 429

    bool start() { return m_server.listen(QHostAddress::LocalHost); }
    QString apiBase() const { return QStringLiteral("http://127.0.0.1:%1/3").arg(m_server.serverPort()); }
    QString imageBase() const { return QStringLiteral("http://127.0.0.1:%1/t/p").arg(m_server.serverPort()); }

    FakeTmdb()
    {
        connect(&m_server, &QTcpServer::newConnection, this, [this]() {
            QTcpSocket *s = m_server.nextPendingConnection();
            connect(s, &QTcpSocket::readyRead, s, [this, s]() { answer(s); });
        });
    }

private:
    void answer(QTcpSocket *s)
    {
        const QByteArray line = s->readAll().split('\r').first();     // "GET /path?x HTTP/1.1"
        const QUrl url(QString::fromLatin1(line.split(' ').value(1)));
        requests << url.path() + QLatin1Char('?') + url.query();
        int status = 200;
        QByteArray extra;
        const QByteArray body = route(url, &status, &extra);
        s->write("HTTP/1.1 " + QByteArray::number(status) + " X\r\nContent-Length: " + QByteArray::number(body.size())
                 + "\r\nConnection: close\r\n" + extra + "\r\n" + body);
        s->disconnectFromHost();
    }

    static QByteArray json(const QJsonObject &o) { return QJsonDocument(o).toJson(QJsonDocument::Compact); }
    static QJsonObject movie(int id, const QString &title, const QString &date)
    {
        return {{"id", id}, {"title", title}, {"original_title", title}, {"release_date", date}, {"poster_path", "/p.jpg"}};
    }

    QByteArray route(const QUrl &url, int *status, QByteArray *extra)
    {
        const QUrlQuery q(url);
        if (url.path().startsWith("/t/p/"))
            return "IMAGE:" + url.path().toLatin1();
        if (q.queryItemValue("api_key") != "goodkey") { *status = 401; return "{}"; }
        if (url.path() == "/3/configuration")
            return "{}";
        if (url.path() == "/3/search/movie")
            return search(q.queryItemValue("query", QUrl::FullyDecoded), status, extra);
        if (url.path() == "/3/movie/10")
            return details10(q.queryItemValue("language"));
        // TV: show id 10 on purpose - the same number as the movie above.
        if (url.path() == "/3/search/tv" && q.queryItemValue("query", QUrl::FullyDecoded) == "Dark")
            return json({{"results", QJsonArray{QJsonObject{{"id", 10}, {"name", "Dark"}, {"original_name", "Dark"},
                                                            {"first_air_date", "2017-12-01"}}}}});
        if (url.path() == "/3/search/tv")
            return json({{"results", QJsonArray{}}});
        if (url.path() == "/3/tv/10")
            return tv10(q.queryItemValue("language"));
        if (url.path() == "/3/tv/10/season/1")
            return season1(q.queryItemValue("language"));
        *status = 404;   // e.g. season 2, unknown at TMDB
        return "{}";
    }

    QByteArray tv10(const QString &language)
    {
        if (language == "en-US")
            return json({{"name", "Dark"}, {"overview", "English show plot"}});
        QJsonObject images{{"posters", QJsonArray{QJsonObject{{"iso_639_1", "de"}, {"file_path", "/dark-de.jpg"}}}}};
        return json({{"id", 10}, {"name", "Dark"}, {"original_name", "Dark"}, {"overview", "Deutscher Plot"},
                     {"first_air_date", "2017-12-01"}, {"genres", QJsonArray{QJsonObject{{"name", "Drama"}}}},
                     {"created_by", QJsonArray{QJsonObject{{"name", "Baran bo Odar"}}}},
                     {"poster_path", "/dark.jpg"}, {"images", images}});
    }

    QByteArray season1(const QString &language)
    {
        const bool en = language == "en-US";
        QJsonArray episodes{
            QJsonObject{{"episode_number", 1}, {"name", en ? "Secrets" : "Geheimnisse"}, {"overview", "Plot 1"}},
            QJsonObject{{"episode_number", 2}, {"name", en ? "Lies" : "Folge 2"}, {"overview", en ? "Plot 2" : ""}}};
        return json({{"season_number", 1}, {"name", "Staffel 1"}, {"episodes", episodes}});
    }

    QByteArray search(const QString &query, int *status, QByteArray *extra)
    {
        QJsonArray results;
        if (query == "Busy" && busyCount-- > 0) { *status = 429; *extra = "Retry-After: 1\r\n"; return "{}"; }
        if (query == "7 Days")
            results.append(movie(10, "7 Days", "2010-03-11"));
        if (query == "Busy")
            results.append(movie(10, "Busy", "2010-03-11")); // details: the id-10 movie
        if (query == "Kraehen")
            results.append(movie(20, "Krähenkönig", "2023-01-01")); // not similar enough
        return json({{"results", results}});
    }

    QByteArray details10(const QString &language)
    {
        if (language == "en-US")
            return json({{"overview", "English plot"}, {"tagline", "Seven days"}});
        QJsonObject images{{"posters", QJsonArray{QJsonObject{{"iso_639_1", "en"}, {"file_path", "/en.jpg"}},
                                                  QJsonObject{{"iso_639_1", "de"}, {"file_path", "/de.jpg"}}}},
                           {"backdrops", QJsonArray{QJsonObject{{"iso_639_1", QJsonValue::Null}, {"file_path", "/bd.jpg"}}}}};
        QJsonObject credits{{"cast", QJsonArray{QJsonObject{{"name", "Rémy Girard"}, {"character", "Bruno"}}}},
                            {"crew", QJsonArray{QJsonObject{{"job", "Director"}, {"name", "Daniel Grou"}}}}};
        return json({{"id", 10}, {"title", "7 Tage"}, {"original_title", "Les 7 jours du talion"},
                     {"overview", ""}, {"release_date", "2010-03-11"}, {"runtime", 112},
                     {"genres", QJsonArray{QJsonObject{{"name", "Thriller"}}}}, {"vote_average", 6.4},
                     {"poster_path", "/default.jpg"}, {"backdrop_path", "/bd-default.jpg"},
                     {"images", images}, {"credits", credits}});
    }

    QTcpServer m_server;
};

class TestTmdbService : public QObject
{
    Q_OBJECT
private slots:
    void init();
    void matchesFetchesAndCaches();
    void sharesOneFetchBetweenFiles();
    void reportsNotFound();
    void sameFileIsNotMatchedTwiceAtOnce();
    void errorsNeverContainTheKey();
    void invalidKeyStopsEverything();
    void retriesAfter429();
    void verifyKey();
    void showMatchesFetchesSeasons();
    void showAndMovieWithTheSameId();
    void freshShowNeedsNoRequest();
    void showNotFound();

private:
    TmdbSettings settings(const QString &key = "goodkey") const;
    std::unique_ptr<QTemporaryDir> m_dir;
    std::unique_ptr<FakeTmdb> m_fake;
    std::unique_ptr<TmdbCache> m_cache;
    std::unique_ptr<TmdbShowCache> m_showCache;
    std::unique_ptr<TmdbService> m_service;
};

TmdbSettings TestTmdbService::settings(const QString &key) const
{
    TmdbSettings s;
    s.enabled = true;
    s.apiKey = key;
    return s; // de-DE, fallback en-US, posters w500, backdrops w1280
}

void TestTmdbService::init()
{
    m_dir = std::make_unique<QTemporaryDir>();
    m_fake = std::make_unique<FakeTmdb>();
    QVERIFY(m_fake->start());
    m_cache = std::make_unique<TmdbCache>(m_dir->filePath("tmdb"), m_dir->filePath("covers"));
    m_showCache = std::make_unique<TmdbShowCache>(m_dir->filePath("tmdb/tv"), m_dir->filePath("covers/tv"));
    m_service = std::make_unique<TmdbService>(m_cache.get(), m_showCache.get());
    m_service->client().setBaseUrls(m_fake->apiBase(), m_fake->imageBase());
    m_service->setSettings(settings());
}

void TestTmdbService::matchesFetchesAndCaches()
{
    QSignalSpy matched(m_service.get(), &TmdbService::matched);
    m_service->match({{"file1", "7 Days", 2010}});
    QVERIFY(matched.wait(5000));
    QCOMPARE(matched.first().at(0).toString(), QStringLiteral("file1"));
    QCOMPARE(matched.first().at(1).toInt(), 10);

    const auto movie = m_cache->movie(10);
    QVERIFY(movie.has_value());
    QCOMPARE(movie->title, QStringLiteral("7 Tage"));                 // preferred language
    QCOMPARE(movie->overview, QStringLiteral("English plot"));        // fallback for missing plot
    QCOMPARE(movie->posterPath, QStringLiteral("/de.jpg"));           // German poster preferred
    QCOMPARE(movie->backdropPath, QStringLiteral("/bd.jpg"));         // textless backdrop
    QCOMPARE(movie->directors, QStringList({"Daniel Grou"}));
    QCOMPARE(movie->cast.first().name, QStringLiteral("Rémy Girard"));
    QFile poster(m_cache->posterFile(10));
    QVERIFY(poster.open(QIODevice::ReadOnly));
    QCOMPARE(poster.readAll(), QByteArray("IMAGE:/t/p/w500/de.jpg"));
    QVERIFY(!m_cache->backdropFile(10).isEmpty());
    QVERIFY(!m_service->busy());
}

void TestTmdbService::sharesOneFetchBetweenFiles()
{
    QSignalSpy matched(m_service.get(), &TmdbService::matched);
    m_service->match({{"a", "7 Days", 2010}, {"b", "7 Days", 2010}});
    QTRY_COMPARE_WITH_TIMEOUT(matched.count(), 2, 5000);
    const int detailCalls = int(m_fake->requests.filter("/3/movie/10?").filter("de-DE").size());
    QCOMPARE(detailCalls, 1);

    // Fresh in the cache: a third file needs no details request at all.
    m_fake->requests.clear();
    m_service->match({{"c", "7 Days", 2010}});
    QTRY_COMPARE_WITH_TIMEOUT(matched.count(), 3, 5000);
    QVERIFY(m_fake->requests.filter("/3/movie/").isEmpty());
}

void TestTmdbService::errorsNeverContainTheKey()
{
    QSignalSpy failed(m_service.get(), &TmdbService::matchFailed);
    m_service->assign("f", 5005); // the fake answers 404
    QVERIFY(failed.wait(5000));
    const QString error = failed.first().at(1).toString();
    QVERIFY2(!error.contains("goodkey"), qPrintable(error));
    QVERIFY(error.contains("404"));
}

void TestTmdbService::sameFileIsNotMatchedTwiceAtOnce()
{
    QSignalSpy matched(m_service.get(), &TmdbService::matched);
    m_service->match({{"dup", "7 Days", 2010}});
    m_service->match({{"dup", "7 Days", 2010}}); // e.g. start-up + post-scan matching
    QVERIFY(matched.wait(5000));
    QTest::qWait(300);
    QCOMPARE(matched.count(), 1);
    QCOMPARE(m_fake->requests.filter("/3/search/movie").size(), 1);
}

void TestTmdbService::reportsNotFound()
{
    QSignalSpy notFound(m_service.get(), &TmdbService::notFound);
    m_service->match({{"k", "Kraehen", 2023}});
    QVERIFY(notFound.wait(5000));
    // Searched with year, then without.
    QCOMPARE(m_fake->requests.filter("/3/search/movie").size(), 2);
}

void TestTmdbService::invalidKeyStopsEverything()
{
    m_service->setSettings(settings("wrong"));
    QSignalSpy failed(m_service.get(), &TmdbService::failed);
    m_service->match({{"x", "7 Days", 2010}, {"y", "Heat", 1995}});
    QVERIFY(failed.wait(5000));
    QVERIFY(!m_service->busy());
}

void TestTmdbService::retriesAfter429()
{
    QSignalSpy matched(m_service.get(), &TmdbService::matched);
    m_service->match({{"z", "Busy", 0}});
    QVERIFY(matched.wait(6000));
    QCOMPARE(m_fake->requests.filter("query=Busy").size(), 2);
}

void TestTmdbService::verifyKey()
{
    bool ok = false;
    bool done = false;
    m_service->verifyKey([&](bool good, const QString &) { ok = good; done = true; });
    QTRY_VERIFY_WITH_TIMEOUT(done, 5000);
    QVERIFY(ok);
    m_service->setSettings(settings("bad"));
    done = false;
    m_service->verifyKey([&](bool good, const QString &) { ok = good; done = true; });
    QTRY_VERIFY_WITH_TIMEOUT(done, 5000);
    QVERIFY(!ok);
}

void TestTmdbService::showMatchesFetchesSeasons()
{
    QSignalSpy matched(m_service.get(), &TmdbService::showMatched);
    m_service->matchShows({{{"e1", "e2"}, "Dark", 2017, {1, 2}}});
    QVERIFY(matched.wait(5000));
    QCOMPARE(matched.first().at(0).toStringList(), QStringList({"e1", "e2"}));   // one match for all files
    QCOMPARE(matched.first().at(1).toInt(), 10);
    QCOMPARE(m_fake->requests.filter("/3/search/tv").size(), 1);

    const auto show = m_showCache->show(10);
    QVERIFY(show.has_value());
    QCOMPARE(show->overview, QStringLiteral("Deutscher Plot"));
    QCOMPARE(show->creators, QStringList({"Baran bo Odar"}));
    QVERIFY(show->episode(1, 1));
    QCOMPARE(show->episode(1, 1)->name, QStringLiteral("Geheimnisse"));       // preferred language
    QCOMPARE(show->episode(1, 2)->name, QStringLiteral("Lies"));              // "Folge 2" placeholder replaced
    QCOMPARE(show->episode(1, 2)->overview, QStringLiteral("Plot 2"));
    QVERIFY(show->seasons.value(2).episodes.isEmpty());                       // 404: stored empty, not failed
    QFile poster(m_showCache->posterFile(10));
    QVERIFY(poster.open(QIODevice::ReadOnly));
    QCOMPARE(poster.readAll(), QByteArray("IMAGE:/t/p/w500/dark-de.jpg"));
    QVERIFY(!m_service->busy());

    // Reloaded from disk (tmdb/tv/10.json).
    TmdbShowCache reloaded(m_dir->filePath("tmdb/tv"), m_dir->filePath("covers/tv"));
    reloaded.loadAll();
    QCOMPARE(reloaded.show(10)->episode(1, 2)->name, QStringLiteral("Lies"));
}

void TestTmdbService::showAndMovieWithTheSameId()
{
    QSignalSpy showMatched(m_service.get(), &TmdbService::showMatched);
    QSignalSpy movieMatched(m_service.get(), &TmdbService::matched);
    m_service->matchShows({{{"e1"}, "Dark", 2017, {1}}});
    m_service->match({{"m1", "7 Days", 2010}});
    QVERIFY(showMatched.wait(5000) || showMatched.count() == 1);
    QTRY_COMPARE_WITH_TIMEOUT(movieMatched.count(), 1, 5000);

    QCOMPARE(m_cache->movie(10)->title, QStringLiteral("7 Tage"));
    QCOMPARE(m_showCache->show(10)->name, QStringLiteral("Dark"));
    QVERIFY(m_cache->posterFile(10) != m_showCache->posterFile(10));
    // The movie cache never picks up show files (they live in tv/).
    TmdbCache movies(m_dir->filePath("tmdb"), m_dir->filePath("covers"));
    movies.loadAll();
    QCOMPARE(movies.movie(10)->title, QStringLiteral("7 Tage"));
}

void TestTmdbService::freshShowNeedsNoRequest()
{
    QSignalSpy matched(m_service.get(), &TmdbService::showMatched);
    m_service->matchShows({{{"e1"}, "Dark", 2017, {1}}});
    QVERIFY(matched.wait(5000));
    m_fake->requests.clear();
    m_service->assignShow({"e3"}, 10, {1});
    QTRY_COMPARE_WITH_TIMEOUT(matched.count(), 2, 5000);
    QVERIFY(m_fake->requests.filter("/3/tv/").isEmpty());
}

void TestTmdbService::showNotFound()
{
    QSignalSpy notFound(m_service.get(), &TmdbService::showNotFound);
    m_service->matchShows({{{"x1", "x2"}, "Unknown Show", 2001, {1}}});
    QVERIFY(notFound.wait(5000));
    QCOMPARE(notFound.first().at(0).toStringList(), QStringList({"x1", "x2"}));
    QCOMPARE(m_fake->requests.filter("/3/search/tv").size(), 2);   // with year, then without
}

QTEST_GUILESS_MAIN(TestTmdbService)
#include "tst_tmdbservice.moc"
