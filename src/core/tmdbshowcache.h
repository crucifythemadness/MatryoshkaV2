#pragma once

#include "tmdbcache.h"

#include <QHash>
#include <QMap>

// TV show information from TMDB, as stored locally (tmdb/tv/<id>.json). TV ids
// are their own id space at TMDB, so shows live in tv/ subfolders and never
// collide with movies of the same number.
struct TmdbEpisode
{
    int number = 0;
    QString name;
    QString overview;
    QString airDate;
    int runtime = 0;            // minutes
};

struct TmdbSeason
{
    int number = 0;             // 0 = Specials
    QString name;
    QMap<int, TmdbEpisode> episodes;
};

struct TmdbShow
{
    int id = 0;
    QString name;               // in the preferred language (fallback language if missing)
    QString originalName;
    QString overview;
    QString tagline;
    QString firstAirDate;
    QStringList genres;
    QStringList creators;
    double voteAverage = 0;
    int voteCount = 0;
    QList<TmdbMovie::CastMember> cast;
    QString posterPath;         // downloaded to covers/tv/<id>.jpg
    QString backdropPath;       // downloaded to covers/tv/<id>_backdrop.jpg
    QMap<int, TmdbSeason> seasons;   // only the seasons the user has
    QString language;
    QDateTime fetchedAt;        // UTC; the whole show incl. its seasons

    int year() const { return firstAirDate.left(4).toInt(); }
    const TmdbEpisode *episode(int season, int number) const;
    QJsonObject toJson() const;
    static TmdbShow fromJson(const QJsonObject &json);
};

// Same rules as TmdbCache (refresh after 150 days, hidden after 180).
class TmdbShowCache
{
public:
    TmdbShowCache(const QString &tmdbTvDir, const QString &coversTvDir);

    void loadAll();
    std::optional<TmdbShow> show(int id) const;     // also returns expired entries
    void store(const TmdbShow &show);
    void storeImage(int id, bool backdrop, const QByteArray &data);

    QString posterFile(int id) const;               // "" if not downloaded
    QString backdropFile(int id) const;

    static bool needsRefresh(const TmdbShow &show, const QDateTime &now = QDateTime::currentDateTimeUtc());
    static bool isExpired(const TmdbShow &show, const QDateTime &now = QDateTime::currentDateTimeUtc());
    QList<int> idsNeedingRefresh(const QDateTime &now = QDateTime::currentDateTimeUtc()) const;

private:
    QString jsonFile(int id) const;
    QString imageFile(int id, bool backdrop) const;

    QString m_tmdbDir;
    QString m_coversDir;
    QHash<int, TmdbShow> m_shows;
};
