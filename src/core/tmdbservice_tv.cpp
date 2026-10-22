// TmdbService: TV shows. A show is matched once for all its episode files
// (search/tv), then fetched with tv/{id} plus one tv/{id}/season/{n} per season
// the user has, its images downloaded, and stored in TmdbShowCache.
#include "tmdbservice.h"

#include <QJsonArray>
#include <QRegularExpression>

// ── Matching ─────────────────────────────────────────────────────────────

void TmdbService::finishShowFiles(const QStringList &fileIds)
{
    for (const QString &id : fileIds)
        m_inProgress.remove(id);
}

void TmdbService::matchShows(const QList<TmdbShowMatchRequest> &requests)
{
    if (!m_settings.usable() || !m_showCache)
        return;
    QList<TmdbShowMatchRequest> fresh;
    for (const TmdbShowMatchRequest &r : requests)
        if (!r.fileIds.isEmpty() && !m_inProgress.contains(r.fileIds.first()))
            fresh.append(r);
    if (fresh.isEmpty())
        return;
    addJobs(int(fresh.size()));
    for (const TmdbShowMatchRequest &r : std::as_const(fresh)) {
        for (const QString &id : r.fileIds)
            m_inProgress.insert(id);
        searchShow(r, 0);
    }
}

void TmdbService::searchShow(const TmdbShowMatchRequest &request, int attempt)
{
    QUrlQuery q{{"query", searchText(request.title, attempt)}, {"language", m_settings.language},
                {"include_adult", "false"}};
    if (attempt != 1 && request.year > 0)
        q.addQueryItem(QStringLiteral("first_air_date_year"), QString::number(request.year));
    m_client.get(QStringLiteral("/search/tv"), q, [this, request, attempt](const QJsonObject &json, int status, const QString &error) {
        if (handleHttpError(status, error)) {
            if (status != 401) {
                emit showMatchFailed(request.fileIds, error);
                jobDone();
            }
            return;
        }
        const QList<TmdbSearchResult> results = TmdbSearchResult::fromSearchJson(json.value("results").toArray());
        const int best = TmdbMatcher::bestMatch(results, request.title, request.year);
        if (best >= 0) {
            ensureShow(results.at(best).id, request.fileIds, request.seasons);
            return;
        }
        const int next = followingAttempt(request.title, request.year, attempt);
        if (next >= 0) {
            searchShow(request, next);
            return;
        }
        emit showNotFound(request.fileIds);
        jobDone();
    });
}

void TmdbService::assignShow(const QStringList &fileIds, int tvId, const QList<int> &seasons)
{
    if (tvId <= 0 || !m_settings.usable() || !m_showCache)
        return;
    addJobs(1);
    ensureShow(tvId, fileIds, seasons);
}

void TmdbService::refreshShows(const QHash<int, QList<int>> &seasonsByShow)
{
    if (seasonsByShow.isEmpty() || !m_settings.usable() || !m_showCache)
        return;
    addJobs(int(seasonsByShow.size()));
    for (auto it = seasonsByShow.cbegin(); it != seasonsByShow.cend(); ++it) {
        const bool alreadyFetching = m_waitingShows.contains(it.key());
        m_waitingShows[it.key()].append(QStringList()); // {} = refresh, no files to report
        if (!alreadyFetching) {
            QList<int> seasons = it.value();
            if (const auto cached = m_showCache->show(it.key()))
                seasons += cached->seasons.keys();
            fetchShowDetails(it.key(), seasons);
        }
    }
}

void TmdbService::searchTv(const QString &query, int year,
                           std::function<void(const QList<TmdbSearchResult> &, const QString &)> callback)
{
    QUrlQuery q{{"query", query}, {"language", m_settings.language}, {"include_adult", "false"}};
    if (year > 0)
        q.addQueryItem(QStringLiteral("first_air_date_year"), QString::number(year));
    m_client.get(QStringLiteral("/search/tv"), q, [callback](const QJsonObject &json, int status, const QString &error) {
        if (status == 401)
            callback({}, tr("TMDB rejected the API key."));
        else
            callback(TmdbSearchResult::fromSearchJson(json.value("results").toArray()), error);
    });
}

// ── Fetching ─────────────────────────────────────────────────────────────

// A show that is fresh and has all requested seasons needs no request at all.
// Otherwise it is fetched once for all file groups waiting for it.
void TmdbService::ensureShow(int tvId, const QStringList &fileIds, const QList<int> &seasons)
{
    QList<int> wanted = seasons;
    if (const auto cached = m_showCache->show(tvId)) {
        bool complete = !TmdbShowCache::needsRefresh(*cached);
        for (const int s : seasons)
            complete = complete && cached->seasons.contains(s);
        if (complete) {
            emit showMatched(fileIds, tvId);
            jobDone();
            return;
        }
        wanted += cached->seasons.keys();
    }
    const bool alreadyFetching = m_waitingShows.contains(tvId);
    m_waitingShows[tvId].append(fileIds);
    if (!alreadyFetching)
        fetchShowDetails(tvId, wanted);
}

void TmdbService::fetchShowDetails(int tvId, const QList<int> &seasons)
{
    QUrlQuery q{{"language", m_settings.language},
                {"append_to_response", m_settings.cast ? "credits,images" : "images"},
                {"include_image_language", imageLanguages()}};
    m_client.get(QStringLiteral("/tv/%1").arg(tvId), q, [this, tvId, seasons](const QJsonObject &json, int status, const QString &error) {
        if (handleHttpError(status, error)) {
            if (status != 401)
                failShow(tvId, error.isEmpty() ? tr("HTTP %1").arg(status) : error);
            return;
        }
        ShowFetch fetch{showFromDetails(tvId, json), seasons, 0};
        std::sort(fetch.seasons.begin(), fetch.seasons.end());
        fetch.seasons.erase(std::unique(fetch.seasons.begin(), fetch.seasons.end()), fetch.seasons.end());
        if (fetch.show.overview.isEmpty() && m_settings.fallbackLanguage != m_settings.language)
            fetchShowFallback(fetch);
        else
            fetchNextSeason(fetch);
    });
}

// The preferred language has no plot: take the missing texts from the fallback language.
void TmdbService::fetchShowFallback(ShowFetch fetch)
{
    QUrlQuery q{{"language", m_settings.fallbackLanguage}};
    m_client.get(QStringLiteral("/tv/%1").arg(fetch.show.id), q, [this, fetch](const QJsonObject &json, int status, const QString &error) mutable {
        if (!handleHttpError(status, error)) {
            if (fetch.show.overview.isEmpty())
                fetch.show.overview = json.value("overview").toString();
            if (fetch.show.tagline.isEmpty())
                fetch.show.tagline = json.value("tagline").toString();
            if (fetch.show.name.isEmpty())
                fetch.show.name = json.value("name").toString();
        } else if (status == 401) {
            return;
        }
        fetchNextSeason(fetch);
    });
}

// Seasons one after the other. A season TMDB does not know (404) is stored
// empty, so it is not asked for again after every scan.
void TmdbService::fetchNextSeason(ShowFetch fetch)
{
    if (fetch.next >= fetch.seasons.size()) {
        fetchShowImages(fetch.show);
        return;
    }
    const int number = fetch.seasons.at(fetch.next++);
    const QString path = QStringLiteral("/tv/%1/season/%2").arg(fetch.show.id).arg(number);
    m_client.get(path, {{"language", m_settings.language}}, [this, fetch, number](const QJsonObject &json, int status, const QString &error) {
        if (status == 404) {
            ShowFetch next = fetch;
            next.show.seasons.insert(number, TmdbSeason{number, {}, {}});
            fetchNextSeason(next);
            return;
        }
        if (handleHttpError(status, error)) {
            if (status != 401)
                failShow(fetch.show.id, error.isEmpty() ? tr("HTTP %1").arg(status) : error);
            return;
        }
        const TmdbSeason season = seasonFromJson(json);
        if (needsEpisodeFallback(season) && m_settings.fallbackLanguage != m_settings.language) {
            fetchSeasonFallback(fetch, season);
            return;
        }
        ShowFetch next = fetch;
        next.show.seasons.insert(season.number, season);
        fetchNextSeason(next);
    });
}

// Episode names in the preferred language are often missing or placeholders
// ("Episode 3", "Folge 3"): fill them (and missing plots) from the fallback language.
void TmdbService::fetchSeasonFallback(ShowFetch fetch, TmdbSeason season)
{
    const QString path = QStringLiteral("/tv/%1/season/%2").arg(fetch.show.id).arg(season.number);
    m_client.get(path, {{"language", m_settings.fallbackLanguage}}, [this, fetch, season](const QJsonObject &json, int status, const QString &error) mutable {
        if (handleHttpError(status, error)) {
            if (status == 401)
                return;
        } else {
            const TmdbSeason other = seasonFromJson(json);
            for (TmdbEpisode &e : season.episodes) {
                const TmdbEpisode o = other.episodes.value(e.number);
                if (isPlaceholderName(e.name) && !o.name.isEmpty())
                    e.name = o.name;
                if (e.overview.isEmpty())
                    e.overview = o.overview;
            }
        }
        fetch.show.seasons.insert(season.number, season);
        fetchNextSeason(fetch);
    });
}

void TmdbService::fetchShowImages(const TmdbShow &show)
{
    if (show.posterPath.isEmpty()) {
        completeShow(show);
        return;
    }
    m_client.download(m_settings.posterSize, show.posterPath, [this, show](const QByteArray &data, const QString &) {
        if (!data.isEmpty())
            m_showCache->storeImage(show.id, false, data);
        if (!m_settings.backdrops || show.backdropPath.isEmpty()) {
            completeShow(show);
            return;
        }
        m_client.download(m_settings.backdropSize, show.backdropPath, [this, show](const QByteArray &bd, const QString &) {
            if (!bd.isEmpty())
                m_showCache->storeImage(show.id, true, bd);
            completeShow(show);
        });
    });
}

void TmdbService::completeShow(const TmdbShow &show)
{
    m_showCache->store(show);
    emit showUpdated(show.id);
    const QList<QStringList> groups = m_waitingShows.take(show.id);
    for (const QStringList &fileIds : groups) {
        if (!fileIds.isEmpty())
            emit showMatched(fileIds, show.id);
        jobDone();
    }
}

void TmdbService::failShow(int tvId, const QString &error)
{
    const QList<QStringList> groups = m_waitingShows.take(tvId);
    for (const QStringList &fileIds : groups) {
        if (!fileIds.isEmpty())
            emit showMatchFailed(fileIds, error);
        jobDone();
    }
}

// ── Parsing ──────────────────────────────────────────────────────────────

TmdbShow TmdbService::showFromDetails(int id, const QJsonObject &d) const
{
    TmdbShow s;
    s.id = id;
    s.name = d.value("name").toString();
    s.originalName = d.value("original_name").toString();
    s.overview = d.value("overview").toString();
    s.tagline = d.value("tagline").toString();
    s.firstAirDate = d.value("first_air_date").toString();
    for (const QJsonValue &g : d.value("genres").toArray())
        s.genres << g.toObject().value("name").toString();
    for (const QJsonValue &c : d.value("created_by").toArray())
        s.creators << c.toObject().value("name").toString();
    s.voteAverage = d.value("vote_average").toDouble();
    s.voteCount = d.value("vote_count").toInt();
    for (const QJsonValue &c : d.value("credits").toObject().value("cast").toArray()) {
        if (s.cast.size() >= 10)
            break;
        s.cast.append({c.toObject().value("name").toString(), c.toObject().value("character").toString()});
    }
    const QJsonObject images = d.value("images").toObject();
    s.posterPath = pickImage(images.value("posters").toArray(), d.value("poster_path").toString(), false);
    s.backdropPath = pickImage(images.value("backdrops").toArray(), d.value("backdrop_path").toString(), true);
    s.language = m_settings.language;
    s.fetchedAt = QDateTime::currentDateTimeUtc();
    return s;
}

TmdbSeason TmdbService::seasonFromJson(const QJsonObject &json)
{
    TmdbSeason season;
    season.number = json.value("season_number").toInt();
    season.name = json.value("name").toString();
    for (const QJsonValue &v : json.value("episodes").toArray()) {
        const QJsonObject o = v.toObject();
        const TmdbEpisode e{o.value("episode_number").toInt(), o.value("name").toString(),
                            o.value("overview").toString(), o.value("air_date").toString(), o.value("runtime").toInt()};
        season.episodes.insert(e.number, e);
    }
    return season;
}

bool TmdbService::isPlaceholderName(const QString &name)
{
    static const QRegularExpression placeholder(
        QStringLiteral("^(episode|folge|épisode|episodio|aflevering|avsnitt)\\s*\\d+$"),
        QRegularExpression::CaseInsensitiveOption);
    return name.trimmed().isEmpty() || placeholder.match(name.trimmed()).hasMatch();
}

bool TmdbService::needsEpisodeFallback(const TmdbSeason &season)
{
    for (const TmdbEpisode &e : season.episodes)
        if (isPlaceholderName(e.name) || e.overview.isEmpty())
            return true;
    return false;
}
