#pragma once

#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QVariantMap>

// Application options, persisted as JSON (Paths::configFile()). Every setter
// saves immediately. The whole document is kept in memory, so sections added by
// later versions (or unknown keys) survive a load/save round trip.
//
// Schema (excerpt):
// {
//   "general": { "startFullscreen": true, "fullscreenKeepTaskbar": true,
//                "startMode": "library", "fontScale": 1.0 },
//   "window":  { "x":..., "y":..., "width":..., "height":..., "screen": "...", "configured": true },
//   "layout":  { "windowed":   { "foldersPanel": 340, "detailsPane": 420, ... },
//                "fullscreen": { "foldersPanel": 380, "detailsPane": 480, ... } }
// }
class AppConfig : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool startFullscreen READ startFullscreen NOTIFY generalChanged)
    Q_PROPERTY(bool fullscreenKeepTaskbar READ fullscreenKeepTaskbar NOTIFY generalChanged)
    Q_PROPERTY(QString startMode READ startMode NOTIFY generalChanged)
    Q_PROPERTY(double fontScale READ fontScale NOTIFY generalChanged)
    Q_PROPERTY(QVariantMap windowGeometry READ windowGeometry NOTIFY windowGeometryChanged)
    Q_PROPERTY(int revision READ revision NOTIFY sectionChanged)

public:
    static constexpr double kMinFontScale = 0.8;
    static constexpr double kMaxFontScale = 1.6;

    explicit AppConfig(QObject *parent = nullptr);            // uses Paths::configFile()
    AppConfig(const QString &filePath, QObject *parent = nullptr);

    QString filePath() const { return m_filePath; }

    bool startFullscreen() const;
    // true: full screen covers the available area, so the taskbar stays
    // reachable; false: the whole display.
    bool fullscreenKeepTaskbar() const;
    QString startMode() const;   // "library" | "mediacenter"
    double fontScale() const;
    QVariantMap windowGeometry() const;

    Q_INVOKABLE void setStartFullscreen(bool value);
    Q_INVOKABLE void setFullscreenKeepTaskbar(bool value);
    Q_INVOKABLE void setStartMode(const QString &mode);
    Q_INVOKABLE void setFontScale(double scale);
    Q_INVOKABLE void saveWindowGeometry(int x, int y, int width, int height, const QString &screenName);

    // One layout set per display mode; `key` names a resizable GUI element.
    Q_INVOKABLE int layoutValue(bool fullscreen, const QString &key, int fallback) const;
    Q_INVOKABLE void setLayoutValue(bool fullscreen, const QString &key, int value);

    // Generic section access for feature areas (scan, mediainfo, library,
    // player, tmdb, ...). section() returns the stored values merged over the
    // built-in defaults (defaultSection), so defaults live in one place.
    QJsonObject section(const QString &name) const;
    void setSection(const QString &name, const QJsonObject &object);
    static QJsonObject defaultSection(const QString &name);

    // For QML settings pages; bind through `revision` to get updates.
    Q_INVOKABLE QVariant sectionValue(const QString &section, const QString &key) const;
    Q_INVOKABLE void setSectionValue(const QString &section, const QString &key, const QVariant &value);
    int revision() const { return m_revision; }

    QJsonObject toJson() const { return m_root; }
    void restoreFromJson(const QJsonObject &root);

    // Settings › General › "Reset all settings". Keeps the window placement,
    // the panel sizes and the TMDB key (with TMDB on/off).
    Q_INVOKABLE void resetOptions();

signals:
    void generalChanged();
    void windowGeometryChanged();
    void layoutChanged();
    void sectionChanged(const QString &name);

private:
    void load();
    void save() const;
    void setGeneralValue(const QString &key, const QJsonValue &value);

    QString m_filePath;
    QJsonObject m_root;
    int m_revision = 0;
};
