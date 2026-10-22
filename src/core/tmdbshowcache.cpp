#include "tmdbshowcache.h"

#include "jsonfile.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QSaveFile>

// ── JSON ─────────────────────────────────────────────────────────────────

namespace {

QStringList stringList(const QJsonValue &v)
{
    QStringList list;
    for (const QJsonValue &item : v.toArray())
        list << item.toString();
    return list;
}

QJsonArray seasonsToJson(const QMap<int, TmdbSeason> &seasons)
{
    QJsonArray array;
    for (const TmdbSeason &s : seasons) {
        QJsonArray episodes;
        for (const TmdbEpisode &e : s.episodes)
            episodes.append(QJsonObject{{"number", e.number}, {"name", e.name}, {"overview", e.overview},
                                        {"airDate", e.airDate}, {"runtime", e.runtime}});
        array.append(QJsonObject{{"number", s.number}, {"name", s.name}, {"episodes", episodes}});
    }
    return array;
}

QMap<int, TmdbSeason> seasonsFromJson(const QJsonArray &array)
{
    QMap<int, TmdbSeason> seasons;
    for (const QJsonValue &v : array) {
        const QJsonObject o = v.toObject();
        TmdbSeason s;
        s.number = o.value("number").toInt();
        s.name = o.value("name").toString();
        for (const QJsonValue &ev : o.value("episodes").toArray()) {
            const QJsonObject e = ev.toObject();
            const TmdbEpisode episode{e.value("number").toInt(), e.value("name").toString(),
                                      e.value("overview").toString(), e.value("airDate").toString(),
                                      e.value("runtime").toInt()};
            s.episodes.insert(episode.number, episode);
        }
        seasons.insert(s.number, s);
    }
    return seasons;
}

} // namespace

const TmdbEpisode *TmdbShow::episode(int season, int number) const
{
    const auto s = seasons.constFind(season);
    if (s == seasons.cend())
        return nullptr;
    const auto e = s->episodes.constFind(number);
    return e == s->episodes.cend() ? nullptr : &e.value();
}

QJsonObject TmdbShow::toJson() const
{
    QJsonArray castArray;
    for (const TmdbMovie::CastMember &c : cast)
        castArray.append(QJsonObject{{"name", c.name}, {"character", c.character}});
    return {{"id", id}, {"name", name}, {"originalName", originalName}, {"overview", overview},
            {"tagline", tagline}, {"firstAirDate", firstAirDate}, {"genres", QJsonArray::fromStringList(genres)},
            {"creators", QJsonArray::fromStringList(creators)}, {"voteAverage", voteAverage},
            {"voteCount", voteCount}, {"cast", castArray}, {"posterPath", posterPath},
            {"backdropPath", backdropPath}, {"seasons", seasonsToJson(seasons)}, {"language", language},
            {"fetchedAt", fetchedAt.toUTC().toString(Qt::ISODateWithMs)}};
}

TmdbShow TmdbShow::fromJson(const QJsonObject &o)
{
    TmdbShow s;
    s.id = o.value("id").toInt();
    s.name = o.value("name").toString();
    s.originalName = o.value("originalName").toString();
    s.overview = o.value("overview").toString();
    s.tagline = o.value("tagline").toString();
    s.firstAirDate = o.value("firstAirDate").toString();
    s.genres = stringList(o.value("genres"));
    s.creators = stringList(o.value("creators"));
    s.voteAverage = o.value("voteAverage").toDouble();
    s.voteCount = o.value("voteCount").toInt();
    for (const QJsonValue &v : o.value("cast").toArray())
        s.cast.append({v.toObject().value("name").toString(), v.toObject().value("character").toString()});
    s.posterPath = o.value("posterPath").toString();
    s.backdropPath = o.value("backdropPath").toString();
    s.seasons = seasonsFromJson(o.value("seasons").toArray());
    s.language = o.value("language").toString();
    s.fetchedAt = QDateTime::fromString(o.value("fetchedAt").toString(), Qt::ISODateWithMs);
    return s;
}

// ── TmdbShowCache ────────────────────────────────────────────────────────

TmdbShowCache::TmdbShowCache(const QString &tmdbTvDir, const QString &coversTvDir)
    : m_tmdbDir(tmdbTvDir)
    , m_coversDir(coversTvDir)
{
    QDir().mkpath(m_tmdbDir);
    QDir().mkpath(m_coversDir);
}

QString TmdbShowCache::jsonFile(int id) const
{
    return QStringLiteral("%1/%2.json").arg(m_tmdbDir).arg(id);
}

QString TmdbShowCache::imageFile(int id, bool backdrop) const
{
    return QStringLiteral("%1/%2%3.jpg").arg(m_coversDir).arg(id).arg(backdrop ? "_backdrop" : "");
}

void TmdbShowCache::loadAll()
{
    m_shows.clear();
    const QFileInfoList files = QDir(m_tmdbDir).entryInfoList({QStringLiteral("*.json")}, QDir::Files);
    for (const QFileInfo &fi : files) {
        const TmdbShow s = TmdbShow::fromJson(JsonFile::readObject(fi.absoluteFilePath()));
        if (s.id > 0)
            m_shows.insert(s.id, s);
    }
}

std::optional<TmdbShow> TmdbShowCache::show(int id) const
{
    const auto it = m_shows.constFind(id);
    if (it == m_shows.constEnd())
        return std::nullopt;
    return it.value();
}

void TmdbShowCache::store(const TmdbShow &show)
{
    if (show.id <= 0)
        return;
    m_shows.insert(show.id, show);
    JsonFile::writeObject(jsonFile(show.id), show.toJson());
}

void TmdbShowCache::storeImage(int id, bool backdrop, const QByteArray &data)
{
    QSaveFile file(imageFile(id, backdrop));
    if (file.open(QIODevice::WriteOnly)) {
        file.write(data);
        file.commit();
    }
}

QString TmdbShowCache::posterFile(int id) const
{
    const QString f = imageFile(id, false);
    return QFileInfo::exists(f) ? f : QString();
}

QString TmdbShowCache::backdropFile(int id) const
{
    const QString f = imageFile(id, true);
    return QFileInfo::exists(f) ? f : QString();
}

bool TmdbShowCache::needsRefresh(const TmdbShow &show, const QDateTime &now)
{
    return !show.fetchedAt.isValid() || show.fetchedAt.daysTo(now) >= TmdbCache::kRefreshDays;
}

bool TmdbShowCache::isExpired(const TmdbShow &show, const QDateTime &now)
{
    return !show.fetchedAt.isValid() || show.fetchedAt.daysTo(now) >= TmdbCache::kExpireDays;
}

QList<int> TmdbShowCache::idsNeedingRefresh(const QDateTime &now) const
{
    QList<int> ids;
    for (const TmdbShow &s : m_shows)
        if (needsRefresh(s, now))
            ids << s.id;
    return ids;
}
