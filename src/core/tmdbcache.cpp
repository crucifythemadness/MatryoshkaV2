#include "tmdbcache.h"

#include "jsonfile.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QSaveFile>

// ── TmdbMovie JSON ───────────────────────────────────────────────────────

QJsonObject TmdbMovie::toJson() const
{
    QJsonArray castArray;
    for (const CastMember &c : cast)
        castArray.append(QJsonObject{{"name", c.name}, {"character", c.character}});
    return {{"id", id}, {"title", title}, {"originalTitle", originalTitle}, {"overview", overview},
            {"tagline", tagline}, {"releaseDate", releaseDate}, {"runtime", runtime},
            {"genres", QJsonArray::fromStringList(genres)}, {"voteAverage", voteAverage},
            {"voteCount", voteCount}, {"directors", QJsonArray::fromStringList(directors)},
            {"cast", castArray}, {"posterPath", posterPath}, {"backdropPath", backdropPath},
            {"language", language}, {"fetchedAt", fetchedAt.toUTC().toString(Qt::ISODateWithMs)}};
}

namespace {
QStringList stringList(const QJsonValue &v)
{
    QStringList list;
    for (const QJsonValue &item : v.toArray())
        list << item.toString();
    return list;
}
} // namespace

TmdbMovie TmdbMovie::fromJson(const QJsonObject &o)
{
    TmdbMovie m;
    m.id = o.value("id").toInt();
    m.title = o.value("title").toString();
    m.originalTitle = o.value("originalTitle").toString();
    m.overview = o.value("overview").toString();
    m.tagline = o.value("tagline").toString();
    m.releaseDate = o.value("releaseDate").toString();
    m.runtime = o.value("runtime").toInt();
    m.genres = stringList(o.value("genres"));
    m.voteAverage = o.value("voteAverage").toDouble();
    m.voteCount = o.value("voteCount").toInt();
    m.directors = stringList(o.value("directors"));
    for (const QJsonValue &v : o.value("cast").toArray())
        m.cast.append({v.toObject().value("name").toString(), v.toObject().value("character").toString()});
    m.posterPath = o.value("posterPath").toString();
    m.backdropPath = o.value("backdropPath").toString();
    m.language = o.value("language").toString();
    m.fetchedAt = QDateTime::fromString(o.value("fetchedAt").toString(), Qt::ISODateWithMs);
    return m;
}

// ── TmdbCache ────────────────────────────────────────────────────────────

TmdbCache::TmdbCache(const QString &tmdbDir, const QString &coversDir)
    : m_tmdbDir(tmdbDir)
    , m_coversDir(coversDir)
{
    QDir().mkpath(m_tmdbDir);
    QDir().mkpath(m_coversDir);
}

QString TmdbCache::jsonFile(int id) const
{
    return QStringLiteral("%1/%2.json").arg(m_tmdbDir).arg(id);
}

QString TmdbCache::imageFile(int id, bool backdrop) const
{
    return QStringLiteral("%1/%2%3.jpg").arg(m_coversDir).arg(id).arg(backdrop ? "_backdrop" : "");
}

void TmdbCache::loadAll()
{
    m_movies.clear();
    const QFileInfoList files = QDir(m_tmdbDir).entryInfoList({QStringLiteral("*.json")}, QDir::Files);
    for (const QFileInfo &fi : files) {
        const TmdbMovie m = TmdbMovie::fromJson(JsonFile::readObject(fi.absoluteFilePath()));
        if (m.id > 0)
            m_movies.insert(m.id, m);
    }
}

std::optional<TmdbMovie> TmdbCache::movie(int id) const
{
    const auto it = m_movies.constFind(id);
    if (it == m_movies.constEnd())
        return std::nullopt;
    return it.value();
}

void TmdbCache::store(const TmdbMovie &movie)
{
    if (movie.id <= 0)
        return;
    m_movies.insert(movie.id, movie);
    JsonFile::writeObject(jsonFile(movie.id), movie.toJson());
}

void TmdbCache::storeImage(int id, bool backdrop, const QByteArray &data)
{
    QSaveFile file(imageFile(id, backdrop));
    if (file.open(QIODevice::WriteOnly)) {
        file.write(data);
        file.commit();
    }
}

void TmdbCache::remove(int id)
{
    m_movies.remove(id);
    QFile::remove(jsonFile(id));
    QFile::remove(imageFile(id, false));
    QFile::remove(imageFile(id, true));
}

QString TmdbCache::posterFile(int id) const
{
    const QString f = imageFile(id, false);
    return QFileInfo::exists(f) ? f : QString();
}

QString TmdbCache::backdropFile(int id) const
{
    const QString f = imageFile(id, true);
    return QFileInfo::exists(f) ? f : QString();
}

bool TmdbCache::needsRefresh(const TmdbMovie &movie, const QDateTime &now)
{
    return !movie.fetchedAt.isValid() || movie.fetchedAt.daysTo(now) >= kRefreshDays;
}

bool TmdbCache::isExpired(const TmdbMovie &movie, const QDateTime &now)
{
    return !movie.fetchedAt.isValid() || movie.fetchedAt.daysTo(now) >= kExpireDays;
}

QList<int> TmdbCache::idsNeedingRefresh(const QDateTime &now) const
{
    QList<int> ids;
    for (const TmdbMovie &m : m_movies)
        if (needsRefresh(m, now))
            ids << m.id;
    return ids;
}
