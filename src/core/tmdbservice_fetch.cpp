// TmdbService: fetching a movie (details, fallback texts, images) into the cache.
#include "tmdbservice.h"

#include <QJsonArray>

// Files waiting for a movie are collected per TMDB id, so the movie is
// fetched once even if several files (copies, a scan of many files) need it.
void TmdbService::ensureMovie(int tmdbId, const QString &fileId)
{
    const std::optional<TmdbMovie> cached = m_cache->movie(tmdbId);
    if (cached && !TmdbCache::needsRefresh(*cached)) {
        emit matched(fileId, tmdbId);
        jobDone();
        return;
    }
    const bool alreadyFetching = m_waiting.contains(tmdbId);
    m_waiting[tmdbId].append(fileId);
    if (!alreadyFetching)
        fetchDetails(tmdbId);
}

void TmdbService::fetchDetails(int tmdbId)
{
    QUrlQuery q{{"language", m_settings.language},
                {"append_to_response", m_settings.cast ? "credits,images" : "images"},
                {"include_image_language", imageLanguages()}};
    m_client.get(QStringLiteral("/movie/%1").arg(tmdbId), q, [this, tmdbId](const QJsonObject &json, int status, const QString &error) {
        if (handleHttpError(status, error)) {
            if (status != 401)
                failMovie(tmdbId, error.isEmpty() ? tr("HTTP %1").arg(status) : error);
            return;
        }
        const TmdbMovie movie = movieFromDetails(tmdbId, json);
        if (movie.overview.isEmpty() && m_settings.fallbackLanguage != m_settings.language)
            fetchFallbackTexts(movie, json);
        else
            fetchImages(movie);
    });
}

// The preferred language has no plot (common for smaller films): take the
// texts that are missing from the fallback language.
void TmdbService::fetchFallbackTexts(TmdbMovie movie, const QJsonObject &)
{
    QUrlQuery q{{"language", m_settings.fallbackLanguage}};
    m_client.get(QStringLiteral("/movie/%1").arg(movie.id), q, [this, movie](const QJsonObject &json, int status, const QString &error) mutable {
        if (!handleHttpError(status, error)) {
            if (movie.overview.isEmpty())
                movie.overview = json.value("overview").toString();
            if (movie.tagline.isEmpty())
                movie.tagline = json.value("tagline").toString();
            if (movie.title.isEmpty())
                movie.title = json.value("title").toString();
        }
        fetchImages(movie);
    });
}

void TmdbService::fetchImages(const TmdbMovie &movie)
{
    if (movie.posterPath.isEmpty()) {
        completeMovie(movie);
        return;
    }
    m_client.download(m_settings.posterSize, movie.posterPath, [this, movie](const QByteArray &data, const QString &) {
        if (!data.isEmpty())
            m_cache->storeImage(movie.id, false, data);
        if (!m_settings.backdrops || movie.backdropPath.isEmpty()) {
            completeMovie(movie);
            return;
        }
        m_client.download(m_settings.backdropSize, movie.backdropPath, [this, movie](const QByteArray &bd, const QString &) {
            if (!bd.isEmpty())
                m_cache->storeImage(movie.id, true, bd);
            completeMovie(movie);
        });
    });
}

void TmdbService::completeMovie(const TmdbMovie &movie)
{
    m_cache->store(movie);
    emit movieUpdated(movie.id);
    const QStringList fileIds = m_waiting.take(movie.id);
    for (const QString &fileId : fileIds) {
        if (!fileId.isEmpty())
            emit matched(fileId, movie.id);
        jobDone();
    }
}

void TmdbService::failMovie(int tmdbId, const QString &error)
{
    const QStringList fileIds = m_waiting.take(tmdbId);
    for (const QString &fileId : fileIds) {
        if (!fileId.isEmpty())
            emit matchFailed(fileId, error);
        jobDone();
    }
}

// ── Parsing ──────────────────────────────────────────────────────────────

TmdbMovie TmdbService::movieFromDetails(int id, const QJsonObject &d) const
{
    TmdbMovie m;
    m.id = id;
    m.title = d.value("title").toString();
    m.originalTitle = d.value("original_title").toString();
    m.overview = d.value("overview").toString();
    m.tagline = d.value("tagline").toString();
    m.releaseDate = d.value("release_date").toString();
    m.runtime = d.value("runtime").toInt();
    for (const QJsonValue &g : d.value("genres").toArray())
        m.genres << g.toObject().value("name").toString();
    m.voteAverage = d.value("vote_average").toDouble();
    m.voteCount = d.value("vote_count").toInt();
    const QJsonObject credits = d.value("credits").toObject();
    for (const QJsonValue &c : credits.value("crew").toArray())
        if (c.toObject().value("job").toString() == QLatin1String("Director"))
            m.directors << c.toObject().value("name").toString();
    for (const QJsonValue &c : credits.value("cast").toArray()) {
        if (m.cast.size() >= 10)
            break;
        m.cast.append({c.toObject().value("name").toString(), c.toObject().value("character").toString()});
    }
    const QJsonObject images = d.value("images").toObject();
    m.posterPath = pickImage(images.value("posters").toArray(), d.value("poster_path").toString(), false);
    m.backdropPath = pickImage(images.value("backdrops").toArray(), d.value("backdrop_path").toString(), true);
    m.language = m_settings.language;
    m.fetchedAt = QDateTime::currentDateTimeUtc();
    return m;
}

// Posters: preferred language, then fallback language, then textless, then
// TMDB's default. Backdrops: textless first (they sit behind other text).
QString TmdbService::pickImage(const QJsonArray &images, const QString &fallbackPath, bool preferTextless) const
{
    QStringList order{m_settings.language.left(2), m_settings.fallbackLanguage.left(2), QString()};
    if (preferTextless)
        order = {QString(), m_settings.language.left(2), m_settings.fallbackLanguage.left(2)};
    for (const QString &lang : order) {
        for (const QJsonValue &v : images) { // TMDB lists the best voted first
            const QJsonObject img = v.toObject();
            if (img.value("iso_639_1").toString() == lang)
                return img.value("file_path").toString();
        }
    }
    return fallbackPath;
}
