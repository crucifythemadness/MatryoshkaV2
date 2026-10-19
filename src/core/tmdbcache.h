#pragma once

#include <QDateTime>
#include <QHash>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <optional>

// Movie information from TMDB, as stored locally (tmdb/<id>.json).
struct TmdbMovie
{
    struct CastMember
    {
        QString name;
        QString character;
    };

    int id = 0;
    QString title;              // in the preferred language (fallback language if missing)
    QString originalTitle;
    QString overview;
    QString tagline;
    QString releaseDate;        // "2010-03-11"
    int runtime = 0;            // minutes
    QStringList genres;
    double voteAverage = 0;
    int voteCount = 0;
    QStringList directors;
    QList<CastMember> cast;     // top billed, in order
    QString posterPath;         // TMDB path ("/abc.jpg"), downloaded to covers/<id>.jpg
    QString backdropPath;       // downloaded to covers/<id>_backdrop.jpg
    QString language;           // language the texts were requested in
    QDateTime fetchedAt;        // UTC

    int year() const { return releaseDate.left(4).toInt(); }
    QJsonObject toJson() const;
    static TmdbMovie fromJson(const QJsonObject &json);
};

// Local TMDB cache: movie JSON files + downloaded posters/backdrops.
// TMDB's terms forbid keeping cached data longer than six months, so entries
// are refreshed after kRefreshDays and not shown at all after kExpireDays.
class TmdbCache
{
public:
    static constexpr int kRefreshDays = 150;
    static constexpr int kExpireDays = 180;

    // `dataDir` holds tmdb/ and covers/ (Paths::tmdbDir()/coversDir() in the app).
    TmdbCache(const QString &tmdbDir, const QString &coversDir);

    void loadAll();
    std::optional<TmdbMovie> movie(int id) const;   // also returns expired entries
    bool contains(int id) const { return m_movies.contains(id); }
    void store(const TmdbMovie &movie);
    void storeImage(int id, bool backdrop, const QByteArray &data);
    void remove(int id);

    QString posterFile(int id) const;     // "" if not downloaded
    QString backdropFile(int id) const;

    static bool needsRefresh(const TmdbMovie &movie, const QDateTime &now = QDateTime::currentDateTimeUtc());
    static bool isExpired(const TmdbMovie &movie, const QDateTime &now = QDateTime::currentDateTimeUtc());
    QList<int> idsNeedingRefresh(const QDateTime &now = QDateTime::currentDateTimeUtc()) const;

    QString tmdbDir() const { return m_tmdbDir; }
    QString coversDir() const { return m_coversDir; }

private:
    QString jsonFile(int id) const;
    QString imageFile(int id, bool backdrop) const;

    QString m_tmdbDir;
    QString m_coversDir;
    QHash<int, TmdbMovie> m_movies;
};
