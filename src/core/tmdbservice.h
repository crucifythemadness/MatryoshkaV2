#pragma once

#include "tmdbcache.h"
#include "tmdbclient.h"
#include "tmdbmatcher.h"
#include "tmdbshowcache.h"

#include <QHash>
#include <QObject>
#include <QSet>
#include <functional>

// Settings > TMDB (config section "tmdb").
struct TmdbSettings
{
    bool enabled = false;
    QString apiKey;
    QString language = QStringLiteral("de-DE");          // texts and preferred poster language
    QString fallbackLanguage = QStringLiteral("en-US");  // used where the preferred one is missing
    QString region = QStringLiteral("CH");
    QString posterSize = QStringLiteral("w500");          // w342 | w500 | w780 | original
    bool backdrops = true;
    QString backdropSize = QStringLiteral("w1280");
    bool cast = true;
    bool autoMatch = true;                                // match new files after each scan

    bool usable() const { return enabled && !apiKey.trimmed().isEmpty(); }
    static TmdbSettings fromJson(const QJsonObject &json);
    QJsonObject toJson() const;
};

struct TmdbMatchRequest
{
    QString fileId;
    QString title;
    int year = 0;
};

// One show to match: all its episode files are matched together.
struct TmdbShowMatchRequest
{
    QStringList fileIds;
    QString title;
    int year = 0;
    QList<int> seasons;      // the seasons the user has (their episode titles are fetched)
};

// TMDB pipeline: search -> pick the match -> fetch details (credits, images)
// -> download poster/backdrop -> store in TmdbCache. Several files of the
// same movie share one fetch. A movie that is still fresh in the cache is
// not fetched again. TV shows (tmdbservice_tv.cpp) run the same way, plus one
// request per season the user has, into TmdbShowCache.
class TmdbService : public QObject
{
    Q_OBJECT
public:
    explicit TmdbService(TmdbCache *cache, TmdbShowCache *showCache = nullptr, QObject *parent = nullptr);

    void setSettings(const TmdbSettings &settings);
    TmdbClient &client() { return m_client; }
    const TmdbClient &client() const { return m_client; }

    void match(const QList<TmdbMatchRequest> &requests);   // automatic matching
    void assign(const QString &fileId, int tmdbId);         // "Fix match": a chosen movie
    void refresh(const QList<int> &tmdbIds);                // re-fetch (6-month rule)
    void search(const QString &query, int year,
                std::function<void(const QList<TmdbSearchResult> &, const QString &error)> callback);
    void verifyKey(std::function<void(bool ok, const QString &message)> callback);
    void cancelAll();

    // TV shows
    void matchShows(const QList<TmdbShowMatchRequest> &requests);
    void assignShow(const QStringList &fileIds, int tvId, const QList<int> &seasons);   // "Fix match"
    // Re-fetch (6-month rule) or complete (seasons not cached yet), per show id.
    void refreshShows(const QHash<int, QList<int>> &seasonsByShow);
    void searchTv(const QString &query, int year,
                  std::function<void(const QList<TmdbSearchResult> &, const QString &error)> callback);

    int total() const { return m_total; }
    int done() const { return m_done; }
    bool busy() const { return m_done < m_total; }

signals:
    void matched(const QString &fileId, int tmdbId);
    void notFound(const QString &fileId);
    void matchFailed(const QString &fileId, const QString &error);  // network etc.; retry later
    void movieUpdated(int tmdbId);
    void showMatched(const QStringList &fileIds, int tvId);
    void showNotFound(const QStringList &fileIds);
    void showMatchFailed(const QStringList &fileIds, const QString &error);
    void showUpdated(int tvId);
    void progressChanged();
    void failed(const QString &message);                            // e.g. invalid API key

private:
    void addJobs(int count);
    void jobDone();
    void searchFor(const TmdbMatchRequest &request, int attempt);
    bool nextAttempt(const TmdbMatchRequest &request, int attempt);
    void ensureMovie(int tmdbId, const QString &fileId);
    void fetchDetails(int tmdbId);
    void fetchFallbackTexts(TmdbMovie movie, const QJsonObject &details);
    void fetchImages(const TmdbMovie &movie);
    void completeMovie(const TmdbMovie &movie);
    void failMovie(int tmdbId, const QString &error);
    bool handleHttpError(int status, const QString &error);

    TmdbMovie movieFromDetails(int id, const QJsonObject &details) const;
    QString pickImage(const QJsonArray &images, const QString &fallbackPath, bool preferTextless) const;
    QString imageLanguages() const;
    // Search attempts: 0 = title + year, 1 = title only, 2 = part before " - " / ":"; -1 = give up.
    static int followingAttempt(const QString &title, int year, int attempt);
    static QString searchText(const QString &title, int attempt);

    // TV (tmdbservice_tv.cpp)
    struct ShowFetch
    {
        TmdbShow show;
        QList<int> seasons;     // to fetch
        int next = 0;
    };
    void searchShow(const TmdbShowMatchRequest &request, int attempt);
    void ensureShow(int tvId, const QStringList &fileIds, const QList<int> &seasons);
    void fetchShowDetails(int tvId, const QList<int> &seasons);
    void fetchShowFallback(ShowFetch fetch);
    void fetchNextSeason(ShowFetch fetch);
    void fetchSeasonFallback(ShowFetch fetch, TmdbSeason season);
    void fetchShowImages(const TmdbShow &show);
    void completeShow(const TmdbShow &show);
    void failShow(int tvId, const QString &error);
    void finishShowFiles(const QStringList &fileIds);
    TmdbShow showFromDetails(int id, const QJsonObject &details) const;
    static TmdbSeason seasonFromJson(const QJsonObject &json);
    static bool needsEpisodeFallback(const TmdbSeason &season);
    static bool isPlaceholderName(const QString &name);   // "", "Episode 3", "Folge 3"

    TmdbCache *m_cache;
    TmdbShowCache *m_showCache;
    TmdbClient m_client;
    TmdbSettings m_settings;
    QHash<int, QStringList> m_waiting;   // tmdbId -> fileIds waiting for the movie ("" = refresh)
    QSet<QString> m_inProgress;          // fileIds of running automatic matches (movies and episodes)
    QHash<int, QList<QStringList>> m_waitingShows;   // tvId -> file groups waiting ({} = refresh)
    int m_total = 0;
    int m_done = 0;
};
