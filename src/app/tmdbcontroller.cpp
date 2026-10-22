#include "tmdbcontroller.h"

#include "paths.h"

#include <QTimer>

TmdbController::TmdbController(QObject *parent)
    : QObject(parent)
    , m_cache(Paths::tmdbDir(), Paths::coversDir())
    , m_showCache(Paths::tmdbDir() + QStringLiteral("/tv"), Paths::coversDir() + QStringLiteral("/tv"))
    , m_service(&m_cache, &m_showCache)
{
    m_cache.loadAll();
    m_showCache.loadAll();
    // Development/test override (local fake TMDB); unset = the real TMDB.
    const QString apiBase = qEnvironmentVariable("MATRYOSHKA_TMDB_API_BASE");
    const QString imageBase = qEnvironmentVariable("MATRYOSHKA_TMDB_IMAGE_BASE");
    if (!apiBase.isEmpty() && !imageBase.isEmpty())
        m_service.client().setBaseUrls(apiBase, imageBase);
    connect(&m_service, &TmdbService::matched, this, &TmdbController::onMatched);
    connect(&m_service, &TmdbService::notFound, this, [this](const QString &fileId) {
        if (m_library)
            m_library->markTmdbChecked(fileId);
    });
    connect(&m_service, &TmdbService::movieUpdated, this, [this](int tmdbId) {
        if (m_library)
            m_library->refreshTmdb(tmdbId);
    });
    connect(&m_service, &TmdbService::failed, this, [this](const QString &text) {
        m_keyRejected = true; // no further requests until the key is changed
        emit message(text, true);
    });
    // Automatic matches are simply retried later; a manual choice must say so.
    connect(&m_service, &TmdbService::matchFailed, this, [this](const QString &fileId, const QString &error) {
        if (m_manualPending.remove(fileId))
            emit message(tr("The chosen TMDB movie could not be loaded: %1").arg(error), true);
    });
    connect(&m_service, &TmdbService::progressChanged, this, &TmdbController::onBatchProgress);
    connectShowSignals();
}

// TV: results arrive per show, for all its files at once.
void TmdbController::connectShowSignals()
{
    connect(&m_service, &TmdbService::showMatched, this, [this](const QStringList &fileIds, int tvId) {
        if (m_library)
            m_library->setTmdbShowMatch(fileIds, tvId, m_manualPending.remove(fileIds.value(0)));
    });
    connect(&m_service, &TmdbService::showNotFound, this, [this](const QStringList &fileIds) {
        if (m_library)
            m_library->markTmdbShowChecked(fileIds);
    });
    connect(&m_service, &TmdbService::showUpdated, this, [this](int tvId) {
        if (m_library)
            m_library->refreshTmdbShow(tvId);
    });
    connect(&m_service, &TmdbService::showMatchFailed, this, [this](const QStringList &fileIds, const QString &error) {
        if (m_manualPending.remove(fileIds.value(0)))
            emit message(tr("The chosen TMDB show could not be loaded: %1").arg(error), true);
    });
}

QHash<int, QList<int>> TmdbController::showsToRefresh() const
{
    QHash<int, QList<int>> result = m_library->tmdbShowSeasons(true);   // seasons not cached yet
    const QHash<int, QList<int>> inUse = m_library->tmdbShowSeasons(false);
    for (const int id : m_showCache.idsNeedingRefresh())
        if (inUse.contains(id))
            result.insert(id, inUse.value(id));
    return result;
}

void TmdbController::setAppConfig(AppConfig *config)
{
    if (m_config == config)
        return;
    if (m_config)
        disconnect(m_config, nullptr, this, nullptr);
    m_config = config;
    if (m_config)
        connect(m_config, &AppConfig::sectionChanged, this, [this](const QString &name) {
            if (name == QLatin1String("tmdb"))
                applySettings();
        });
    applySettings();
    startUp();
    emit wiringChanged();
}

void TmdbController::setLibrary(LibraryModel *library)
{
    if (m_library == library)
        return;
    if (m_library)
        disconnect(m_library, nullptr, this, nullptr);
    m_library = library;
    if (m_library) {
        m_library->setTmdbCache(&m_cache);
        m_library->setTmdbShowCache(&m_showCache);
        // After every scan: match the new files (if enabled).
        connect(m_library, &LibraryModel::filesReplaced, this, [this]() {
            if (m_settings.usable() && m_settings.autoMatch)
                matchMissing();
        });
    }
    startUp();
    emit wiringChanged();
}

void TmdbController::applySettings()
{
    const bool wasUsable = m_settings.usable();
    const QString oldKey = m_settings.apiKey;
    m_settings = m_config ? TmdbSettings::fromJson(m_config->section(QStringLiteral("tmdb"))) : TmdbSettings();
    if (m_settings.apiKey != oldKey)
        m_keyRejected = false;
    m_service.setSettings(m_settings);
    emit settingsChanged();
    if (!wasUsable && m_settings.usable() && m_started && m_settings.autoMatch)
        matchMissing(); // TMDB was just switched on / a key entered
}

// Once both config and library are wired: refresh data older than 150 days
// and match files that were never tried.
void TmdbController::startUp()
{
    if (m_started || !m_config || !m_library)
        return;
    m_started = true;
    QTimer::singleShot(1500, this, [this]() { // let the window appear first
        if (!m_settings.usable() || m_keyRejected)
            return;
        m_service.refresh(m_cache.idsNeedingRefresh());
        m_service.refreshShows(showsToRefresh());
        if (m_settings.autoMatch)
            matchMissing();
    });
}

// ── Actions ──────────────────────────────────────────────────────────────

// Also completes matched shows with seasons that were scanned after the match.
void TmdbController::matchMissing()
{
    if (!m_library || !m_settings.usable() || m_keyRejected)
        return;
    m_service.match(m_library->tmdbCandidates(false));
    m_service.matchShows(m_library->tmdbShowCandidates(false));
    m_service.refreshShows(m_library->tmdbShowSeasons(true));
}

void TmdbController::matchAllAgain()
{
    if (!m_library || !m_settings.usable() || m_keyRejected)
        return;
    m_service.match(m_library->tmdbCandidates(true));
    m_service.matchShows(m_library->tmdbShowCandidates(true));
}

void TmdbController::refreshAll()
{
    if (!m_library || !m_settings.usable() || m_keyRejected)
        return;
    m_service.refresh(m_library->tmdbIdsInUse());
    m_service.refreshShows(m_library->tmdbShowSeasons(false));
}

void TmdbController::fixMatch(const QString &fileId, int tmdbId, const QString &kind)
{
    if (!m_settings.usable() || !m_library)
        return;
    const bool isEpisode = m_library->details(fileId).value(QStringLiteral("isEpisode")).toBool();
    if (kind == QLatin1String("tv")) {
        if (!isEpisode)
            m_library->setMediaType({fileId}, QStringLiteral("episode"));
        fixShowMatch(fileId, tmdbId);
        return;
    }
    if (isEpisode)
        m_library->setMediaType({fileId}, QStringLiteral("movie"));
    m_manualPending.insert(fileId);
    ++m_batchManual;
    m_service.assign(fileId, tmdbId);
}

// The chosen show applies to every episode file of the file's show.
void TmdbController::fixShowMatch(const QString &fileId, int tvId)
{
    const QStringList ids = m_library->showFileIds(fileId);
    QList<int> seasons;
    for (const QString &id : ids) {
        const int season = m_library->details(id).value(QStringLiteral("season")).toInt();
        if (!seasons.contains(season))
            seasons.append(season);
    }
    m_manualPending.insert(ids.value(0));
    ++m_batchManual;
    m_service.assignShow(ids, tvId, seasons);
}

void TmdbController::clearMatch(const QString &fileId)
{
    if (!m_library)
        return;
    if (m_library->details(fileId).value(QStringLiteral("isEpisode")).toBool())
        m_library->setTmdbShowMatch(m_library->showFileIds(fileId), 0, true);
    else
        m_library->setTmdbMatch(fileId, 0, true);
}

void TmdbController::search(const QString &query, int year, const QString &kind)
{
    auto finished = [this](const QList<TmdbSearchResult> &results, const QString &error) {
        QVariantList list;
        for (const TmdbSearchResult &r : results)
            list.append(QVariantMap{{"id", r.id}, {"title", r.title}, {"originalTitle", r.originalTitle},
                                    {"year", r.year()}, {"overview", r.overview},
                                    {"posterUrl", imageUrl(r.posterPath, QStringLiteral("w154"))}});
        emit searchFinished(list, error);
    };
    if (kind == QLatin1String("tv"))
        m_service.searchTv(query, year, finished);
    else
        m_service.search(query, year, finished);
}

void TmdbController::verifyKey()
{
    m_service.verifyKey([this](bool ok, const QString &text) { emit keyVerified(ok, text); });
}

void TmdbController::cancel()
{
    m_service.cancelAll();
}

QString TmdbController::imageUrl(const QString &path, const QString &size) const
{
    return path.isEmpty() ? QString() : QStringLiteral("%1/%2%3").arg(m_service.client().imageBase(), size, path);
}

// ── Service feedback ─────────────────────────────────────────────────────

void TmdbController::onMatched(const QString &fileId, int tmdbId)
{
    if (!m_library)
        return;
    const bool manual = m_manualPending.remove(fileId);
    m_library->setTmdbMatch(fileId, tmdbId, manual);
}

// A summary toast after automatic batches. A batch made only of "Fix match"
// choices gets none: the movie appears at once, or an error was shown.
void TmdbController::onBatchProgress()
{
    emit progressChanged();
    if (m_service.busy() || m_service.total() == 0) {
        if (m_service.busy())
            m_summaryShown = false;
        return;
    }
    const int automatic = m_service.total() - m_batchManual;
    if (!m_summaryShown && automatic > 0)
        emit message(tr("TMDB: %n movie(s) or show(s) processed.", nullptr, automatic), false);
    m_summaryShown = true;
    m_batchManual = 0;
}
