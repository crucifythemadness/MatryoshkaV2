#include "appconfig.h"

#include "jsonfile.h"
#include "libraryscanner.h"
#include "paths.h"
#include "playerprofile.h"
#include "tmdbservice.h"

#include <QHash>
#include <QJsonArray>
#include <QtGlobal>

namespace {
const QString kGeneral = QStringLiteral("general");
const QString kWindow = QStringLiteral("window");
const QString kLayout = QStringLiteral("layout");

QString layoutSetName(bool fullscreen)
{
    return fullscreen ? QStringLiteral("fullscreen") : QStringLiteral("windowed");
}
} // namespace

AppConfig::AppConfig(QObject *parent)
    : AppConfig(Paths::configFile(), parent)
{
}

AppConfig::AppConfig(const QString &filePath, QObject *parent)
    : QObject(parent)
    , m_filePath(filePath)
{
    load();
}

void AppConfig::load()
{
    m_root = JsonFile::readObject(m_filePath);
}

void AppConfig::save() const
{
    JsonFile::writeObject(m_filePath, m_root);
}

// ── General ──────────────────────────────────────────────────────────────

bool AppConfig::startFullscreen() const
{
    return m_root.value(kGeneral).toObject().value(QStringLiteral("startFullscreen")).toBool(true);
}

bool AppConfig::fullscreenKeepTaskbar() const
{
    return m_root.value(kGeneral).toObject().value(QStringLiteral("fullscreenKeepTaskbar")).toBool(true);
}

QString AppConfig::startMode() const
{
    const QString mode = m_root.value(kGeneral).toObject().value(QStringLiteral("startMode")).toString();
    return mode == QLatin1String("mediacenter") ? mode : QStringLiteral("library");
}

double AppConfig::fontScale() const
{
    const double v = m_root.value(kGeneral).toObject().value(QStringLiteral("fontScale")).toDouble(1.0);
    return qBound(kMinFontScale, v, kMaxFontScale);
}

void AppConfig::setStartFullscreen(bool value)
{
    if (value != startFullscreen())
        setGeneralValue(QStringLiteral("startFullscreen"), value);
}

void AppConfig::setFullscreenKeepTaskbar(bool value)
{
    if (value != fullscreenKeepTaskbar())
        setGeneralValue(QStringLiteral("fullscreenKeepTaskbar"), value);
}

void AppConfig::setStartMode(const QString &mode)
{
    const QString normalized = mode == QLatin1String("mediacenter") ? mode : QStringLiteral("library");
    if (normalized != startMode())
        setGeneralValue(QStringLiteral("startMode"), normalized);
}

void AppConfig::setFontScale(double scale)
{
    // Two decimals are plenty for a slider and keep the JSON readable.
    const double v = qRound(qBound(kMinFontScale, scale, kMaxFontScale) * 100.0) / 100.0;
    if (!qFuzzyCompare(v, fontScale()))
        setGeneralValue(QStringLiteral("fontScale"), v);
}

void AppConfig::setGeneralValue(const QString &key, const QJsonValue &value)
{
    QJsonObject general = m_root.value(kGeneral).toObject();
    general.insert(key, value);
    m_root.insert(kGeneral, general);
    save();
    emit generalChanged();
}

// ── Window geometry ──────────────────────────────────────────────────────

QVariantMap AppConfig::windowGeometry() const
{
    return m_root.value(kWindow).toObject().toVariantMap();
}

void AppConfig::saveWindowGeometry(int x, int y, int width, int height, const QString &screenName)
{
    const QJsonObject window{
        {QStringLiteral("x"), x},
        {QStringLiteral("y"), y},
        {QStringLiteral("width"), width},
        {QStringLiteral("height"), height},
        {QStringLiteral("screen"), screenName},
        {QStringLiteral("configured"), true},
    };
    if (window == m_root.value(kWindow).toObject())
        return;
    m_root.insert(kWindow, window);
    save();
    emit windowGeometryChanged();
}

// ── Layout sets ──────────────────────────────────────────────────────────

int AppConfig::layoutValue(bool fullscreen, const QString &key, int fallback) const
{
    const QJsonObject set = m_root.value(kLayout).toObject().value(layoutSetName(fullscreen)).toObject();
    const int v = set.value(key).toInt(0);
    return v > 0 ? v : fallback;
}

void AppConfig::setLayoutValue(bool fullscreen, const QString &key, int value)
{
    if (value <= 0 || layoutValue(fullscreen, key, 0) == value)
        return;
    QJsonObject layout = m_root.value(kLayout).toObject();
    QJsonObject set = layout.value(layoutSetName(fullscreen)).toObject();
    set.insert(key, value);
    layout.insert(layoutSetName(fullscreen), set);
    m_root.insert(kLayout, layout);
    save();
    emit layoutChanged();
}

// ── Sections / restore ───────────────────────────────────────────────────

QJsonObject AppConfig::defaultSection(const QString &name)
{
    static const QHash<QString, QJsonObject> defaults{
        {QStringLiteral("scan"),
         QJsonObject{{"autoScan", "manual"}, // "manual" | "startupAndOnline"
                     {"threads", 4},
                     {"networkThreads", 2},
                     {"pollSeconds", 5}, // drive online/offline check, 2–30 s
                     {"extensions", QJsonArray::fromStringList(defaultScanExtensions())}}},
        {QStringLiteral("mediainfo"),
         QJsonObject{{"parseSpeed", "normal"}, {"libraryPath", ""}, {"readTrackTitles", true}}},
        {QStringLiteral("library"),
         QJsonObject{{"viewMode", "table"}, // "table" | "grid" (M4) | "cards" (0.6.7)
                     {"sortKey", "title"},
                     {"sortAscending", true},
                     {"mediaType", "movie"}}}, // "movie" | "episode": the Movies / Series switch
        {QStringLiteral("player"), PlayerSettings().toJson()},
        {QStringLiteral("tmdb"), TmdbSettings().toJson()},
        {QStringLiteral("mediacenter"),
         QJsonObject{{"sortKey", "title"}, {"sortAscending", true}, {"mediaType", "movie"}}},
    };
    return defaults.value(name);
}

QJsonObject AppConfig::section(const QString &name) const
{
    QJsonObject merged = defaultSection(name);
    const QJsonObject stored = m_root.value(name).toObject();
    for (auto it = stored.constBegin(); it != stored.constEnd(); ++it)
        merged.insert(it.key(), it.value());
    return merged;
}

void AppConfig::setSection(const QString &name, const QJsonObject &object)
{
    if (m_root.value(name).toObject() == object)
        return;
    m_root.insert(name, object);
    save();
    ++m_revision;
    emit sectionChanged(name);
}

QVariant AppConfig::sectionValue(const QString &section, const QString &key) const
{
    return this->section(section).value(key).toVariant();
}

void AppConfig::setSectionValue(const QString &section, const QString &key, const QVariant &value)
{
    // A JS array from QML (scan.extensions) arrives as a QJSValue, which
    // QJsonValue::fromVariant turns into null. QtQml registers a converter to
    // QVariantList, so unwrap through it; core stays free of QML types.
    QVariant v = value;
    if (v.metaType().id() >= QMetaType::User && v.canConvert<QVariantList>())
        v = v.value<QVariantList>();
    QJsonObject stored = m_root.value(section).toObject();
    stored.insert(key, QJsonValue::fromVariant(v));
    setSection(section, stored);
}

void AppConfig::restoreFromJson(const QJsonObject &root)
{
    m_root = root;
    save();
    ++m_revision;
    emit generalChanged();
    emit windowGeometryChanged();
    emit layoutChanged();
    for (auto it = m_root.constBegin(); it != m_root.constEnd(); ++it)
        emit sectionChanged(it.key());
}

void AppConfig::resetOptions()
{
    // Window placement, panel sizes and the personal TMDB key are not options
    // anyone wants back at factory values; losing them would only hurt.
    QJsonObject root;
    for (const char *key : {"window", "layout"})
        if (m_root.contains(QLatin1String(key)))
            root.insert(QLatin1String(key), m_root.value(QLatin1String(key)));
    const QJsonObject tmdb = m_root.value("tmdb").toObject();
    if (tmdb.contains("apiKey"))
        root.insert("tmdb", QJsonObject{{"apiKey", tmdb.value("apiKey")}, {"enabled", tmdb.value("enabled")}});
    const QStringList oldSections = m_root.keys();
    restoreFromJson(root);
    for (const QString &name : oldSections)
        if (!root.contains(name))
            emit sectionChanged(name);
}
