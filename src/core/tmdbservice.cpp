#include "tmdbservice.h"

#include <QJsonArray>
#include <QRegularExpression>

// ── TmdbSettings ─────────────────────────────────────────────────────────

TmdbSettings TmdbSettings::fromJson(const QJsonObject &o)
{
    TmdbSettings s;
    s.enabled = o.value("enabled").toBool(s.enabled);
    s.apiKey = o.value("apiKey").toString();
    s.language = o.value("language").toString(s.language);
    s.fallbackLanguage = o.value("fallbackLanguage").toString(s.fallbackLanguage);
    s.region = o.value("region").toString(s.region);
    s.posterSize = o.value("posterSize").toString(s.posterSize);
    s.backdrops = o.value("backdrops").toBool(s.backdrops);
    s.backdropSize = o.value("backdropSize").toString(s.backdropSize);
    s.cast = o.value("cast").toBool(s.cast);
    s.autoMatch = o.value("autoMatch").toBool(s.autoMatch);
    return s;
}

QJsonObject TmdbSettings::toJson() const
{
    return {{"enabled", enabled}, {"apiKey", apiKey}, {"language", language},
            {"fallbackLanguage", fallbackLanguage}, {"region", region}, {"posterSize", posterSize},
            {"backdrops", backdrops}, {"backdropSize", backdropSize}, {"cast", cast},
            {"autoMatch", autoMatch}};
}

// ── TmdbService ──────────────────────────────────────────────────────────

TmdbService::TmdbService(TmdbCache *cache, TmdbShowCache *showCache, QObject *parent)
    : QObject(parent)
    , m_cache(cache)
    , m_showCache(showCache)
{
    auto finishedFile = [this](const QString &fileId) { m_inProgress.remove(fileId); };
    connect(this, &TmdbService::matched, this, finishedFile);
    connect(this, &TmdbService::notFound, this, finishedFile);
    connect(this, &TmdbService::matchFailed, this, finishedFile);
    connect(this, &TmdbService::showMatched, this, &TmdbService::finishShowFiles);
    connect(this, &TmdbService::showNotFound, this, &TmdbService::finishShowFiles);
    connect(this, &TmdbService::showMatchFailed, this, &TmdbService::finishShowFiles);
}

void TmdbService::setSettings(const TmdbSettings &settings)
{
    m_settings = settings;
    m_client.setApiKey(settings.apiKey);
}

void TmdbService::addJobs(int count)
{
    if (!busy())
        m_total = m_done = 0; // a new batch
    m_total += count;
    emit progressChanged();
}

void TmdbService::jobDone()
{
    m_done = qMin(m_done + 1, m_total);
    emit progressChanged();
}

void TmdbService::cancelAll()
{
    m_client.cancelAll();
    m_waiting.clear();
    m_waitingShows.clear();
    m_inProgress.clear();
    m_total = m_done = 0;
    emit progressChanged();
}

// "de-DE" + "en-US" -> "de,en,null" (null = textless images)
QString TmdbService::imageLanguages() const
{
    QStringList langs{m_settings.language.left(2), m_settings.fallbackLanguage.left(2)};
    langs.removeDuplicates();
    return langs.join(QLatin1Char(',')) + QStringLiteral(",null");
}

bool TmdbService::handleHttpError(int status, const QString &error)
{
    if (status == 401) {
        cancelAll();
        emit failed(tr("TMDB rejected the API key. Check Settings › TMDB."));
        return true;
    }
    return !error.isEmpty() || status >= 400;
}

// ── Matching ─────────────────────────────────────────────────────────────

// Files already being matched are skipped: start-up matching and the
// post-scan matching may ask for the same new files at almost the same time.
void TmdbService::match(const QList<TmdbMatchRequest> &requests)
{
    if (!m_settings.usable())
        return;
    QList<TmdbMatchRequest> fresh;
    for (const TmdbMatchRequest &r : requests)
        if (!m_inProgress.contains(r.fileId))
            fresh.append(r);
    if (fresh.isEmpty())
        return;
    addJobs(int(fresh.size()));
    for (const TmdbMatchRequest &r : std::as_const(fresh)) {
        m_inProgress.insert(r.fileId);
        searchFor(r, 0);
    }
}

QString TmdbService::searchText(const QString &title, int attempt)
{
    return attempt == 2 ? title.section(QRegularExpression(QStringLiteral("\\s[-–:]\\s|:\\s")), 0, 0) : title;
}

int TmdbService::followingAttempt(const QString &title, int year, int attempt)
{
    if (attempt == 0 && year > 0)
        return 1;
    const bool hasSubtitle = title.contains(QLatin1String(" - ")) || title.contains(QLatin1String(" – "))
                             || title.contains(QLatin1Char(':'));
    return attempt < 2 && hasSubtitle ? 2 : -1;
}

// Attempts: 0 = title + year, 1 = title only, 2 = part before " - " / ":".
void TmdbService::searchFor(const TmdbMatchRequest &request, int attempt)
{
    const QString query = searchText(request.title, attempt);
    QUrlQuery q{{"query", query}, {"language", m_settings.language}, {"region", m_settings.region},
                {"include_adult", "false"}};
    if (attempt != 1 && request.year > 0)
        q.addQueryItem(QStringLiteral("year"), QString::number(request.year));
    m_client.get(QStringLiteral("/search/movie"), q, [this, request, attempt](const QJsonObject &json, int status, const QString &error) {
        if (handleHttpError(status, error)) {
            if (status != 401) {
                emit matchFailed(request.fileId, error);
                jobDone();
            }
            return;
        }
        const QList<TmdbSearchResult> results = TmdbSearchResult::fromSearchJson(json.value("results").toArray());
        const int best = TmdbMatcher::bestMatch(results, request.title, request.year);
        if (best >= 0)
            ensureMovie(results.at(best).id, request.fileId);
        else if (!nextAttempt(request, attempt)) {
            emit notFound(request.fileId);
            jobDone();
        }
    });
}

bool TmdbService::nextAttempt(const TmdbMatchRequest &request, int attempt)
{
    const int next = followingAttempt(request.title, request.year, attempt);
    if (next < 0)
        return false;
    searchFor(request, next);
    return true;
}

void TmdbService::assign(const QString &fileId, int tmdbId)
{
    if (tmdbId <= 0 || !m_settings.usable())
        return;
    addJobs(1);
    ensureMovie(tmdbId, fileId);
}

void TmdbService::refresh(const QList<int> &tmdbIds)
{
    if (tmdbIds.isEmpty() || !m_settings.usable())
        return;
    addJobs(int(tmdbIds.size()));
    for (int id : tmdbIds) {
        const bool alreadyFetching = m_waiting.contains(id);
        m_waiting[id].append(QString()); // "" = refresh, no file to report
        if (!alreadyFetching)
            fetchDetails(id);
    }
}

void TmdbService::search(const QString &query, int year,
                         std::function<void(const QList<TmdbSearchResult> &, const QString &)> callback)
{
    QUrlQuery q{{"query", query}, {"language", m_settings.language}, {"include_adult", "false"}};
    if (year > 0)
        q.addQueryItem(QStringLiteral("year"), QString::number(year));
    m_client.get(QStringLiteral("/search/movie"), q, [callback](const QJsonObject &json, int status, const QString &error) {
        if (status == 401)
            callback({}, tr("TMDB rejected the API key."));
        else
            callback(TmdbSearchResult::fromSearchJson(json.value("results").toArray()), error);
    });
}

void TmdbService::verifyKey(std::function<void(bool, const QString &)> callback)
{
    m_client.get(QStringLiteral("/configuration"), {}, [callback](const QJsonObject &, int status, const QString &error) {
        if (status == 200)
            callback(true, tr("The API key works."));
        else if (status == 401)
            callback(false, tr("TMDB rejected the API key."));
        else
            callback(false, error.isEmpty() ? tr("TMDB answered with HTTP %1.").arg(status) : error);
    });
}
