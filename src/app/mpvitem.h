#pragma once

#include <QHash>
#include <QPointer>
#include <QQuickItem>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <memory>

struct MpvHandle;

// The integrated player's video surface (QML type MpvItem). libmpv decodes
// and renders into an OpenGL framebuffer (MpvSurface, a child item) through its render API;
// PlayerView.qml draws the controls on top. Needs the OpenGL scene graph,
// which main.cpp selects when "mpv integrated" is the configured player.
//
// Threads: the item lives on the GUI thread, its renderer on the scene graph's
// render thread. Both share one MpvHandle, so mpv is destroyed only after the
// render context is gone. mpv's callbacks arrive on its own threads and are
// queued to the GUI thread (MpvNotifier).
//
// mpv runs only while a movie plays: stop() releases it (render context,
// hardware decoder, audio output), and the next load() starts a new one. An
// idle mpv kept GPU resources and an OpenGL context busy while the display
// went off, and the Media Center PC froze (0.7.5).
class MpvItem : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT
    // [[name, value], ...] applied before mpv starts (PlayerController::embeddedOptions).
    Q_PROPERTY(QVariantList options MEMBER m_options NOTIFY optionsChanged)
    Q_PROPERTY(bool active READ active NOTIFY activeChanged)          // a file is loaded
    Q_PROPERTY(double position READ position NOTIFY positionChanged)  // ms
    Q_PROPERTY(double duration READ duration NOTIFY durationChanged)  // ms, 0 = unknown
    Q_PROPERTY(bool paused READ paused NOTIFY pausedChanged)
    Q_PROPERTY(bool ended READ ended NOTIFY endedChanged)             // at the end (keep-open)
    Q_PROPERTY(QVariantList audioTracks READ audioTracks NOTIFY tracksChanged)
    Q_PROPERTY(QVariantList subtitleTracks READ subtitleTracks NOTIFY tracksChanged)
    Q_PROPERTY(int volume READ volume NOTIFY volumeChanged)
    Q_PROPERTY(bool muted READ muted NOTIFY volumeChanged)
    // "DTS-HD", "Dolby TrueHD", ... while audio goes to the receiver untouched
    // (mpv's volume has no effect then); "" when mpv decodes.
    Q_PROPERTY(QString passthrough READ passthrough NOTIFY passthroughChanged)

public:
    explicit MpvItem(QQuickItem *parent = nullptr);
    ~MpvItem() override;

    bool active() const { return m_active; }
    double position() const { return m_positionMs; }
    double duration() const { return m_durationMs; }
    bool paused() const { return m_paused; }
    bool ended() const { return m_ended; }
    QVariantList audioTracks() const { return m_audioTracks; }
    QVariantList subtitleTracks() const { return m_subtitleTracks; }
    int volume() const { return m_volume; }
    bool muted() const { return m_muted; }
    QString passthrough() const { return m_passthrough; }

    // Starts mpv on first use. false (and errorOccurred) if libmpv is missing.
    Q_INVOKABLE bool load(const QString &filePath, double startMs);
    Q_INVOKABLE void togglePause();
    Q_INVOKABLE void play();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void seek(double relativeSeconds);
    Q_INVOKABLE void seekTo(double seconds);
    Q_INVOKABLE void setAudio(int trackId);
    Q_INVOKABLE void setSubtitle(int trackId);    // 0 = off
    Q_INVOKABLE void setVolume(int volume);       // 0..100
    Q_INVOKABLE void toggleMute();
    // Ends playback and emits finished() with the position it stopped at.
    Q_INVOKABLE void stop();

protected:
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;

signals:
    void optionsChanged();
    void activeChanged();
    void positionChanged();
    void durationChanged();
    void pausedChanged();
    void endedChanged();
    void tracksChanged();
    void volumeChanged();
    void passthroughChanged();
    // Playback is over: Stop, or the end of the file was reached.
    void finished(double positionMs, double durationMs, bool reachedEnd);
    void errorOccurred(const QString &text);

private:
    bool ensureStarted();
    void releaseMpv();
    // Volume / mute picked with the keys carry over to the next mpv.
    void applyCarriedVolume(const MpvHandle &handle);
    // Sets the entries of m_options that differ from m_applied; true if an
    // audio-* option changed.
    bool applyOptions(const MpvHandle &handle);
    void command(const QStringList &args);
    void setPropertyString(const char *name, const QString &value);
    void drainEvents();                                     // mpvitem_events.cpp
    void handlePropertyChange(const void *eventData);       // mpvitem_events.cpp
    void handleEndFile(const void *eventData);              // mpvitem_events.cpp
    void setTracks(const QVariantList &tracks);             // mpvitem_events.cpp
    void setPassthroughFormat(const QString &format);       // mpvitem_events.cpp
    void resetState();
    void startPendingLoad();

    QVariantList m_options;
    QHash<QString, QString> m_applied;   // options as last set on the running mpv
    // Of the last mpv: its applied options, volume and mute (releaseMpv()).
    QHash<QString, QString> m_carriedApplied;
    int m_carriedVolume = -1;            // -1 = nothing to carry over
    bool m_carriedMute = false;
    bool m_renderReady = false;
    QString m_pendingFile;          // waits for the render context
    double m_pendingStartMs = 0;
    std::shared_ptr<MpvHandle> m_handle;
    QPointer<QQuickItem> m_surface;      // MpvSurface while mpv runs
    bool m_active = false;
    bool m_finishedSent = false;
    double m_positionMs = 0;
    double m_durationMs = 0;
    bool m_paused = false;
    bool m_ended = false;
    QVariantList m_audioTracks;
    QVariantList m_subtitleTracks;
    int m_volume = 100;
    bool m_muted = false;
    QString m_passthrough;
};
