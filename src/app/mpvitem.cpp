#include "mpvitem.h"

#include "mpvitem_p.h"

#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QQuickOpenGLUtils>
#include <QQuickWindow>

#include <mpv/render_gl.h>

// ── MpvHandle ────────────────────────────────────────────────────────────

MpvHandle::MpvHandle(const LibMpv::Api *a, mpv_handle *m)
    : api(a)
    , mpv(m)
    , notifier(new MpvNotifier)
{
}

MpvHandle::~MpvHandle()
{
    api->setWakeupCallback(mpv, nullptr, nullptr);
    api->terminateDestroy(mpv);
    qInfo("mpv: destroyed");
    // The last owner may be the render thread; the notifier lives on the GUI
    // thread, and pending queued calls to it are dropped when it is deleted.
    notifier->deleteLater();
}

// ── Renderer (scene graph render thread) ─────────────────────────────────

namespace {

void *getProcAddress(void *, const char *name)
{
    QOpenGLContext *ctx = QOpenGLContext::currentContext();
    return ctx ? reinterpret_cast<void *>(ctx->getProcAddress(QByteArray(name))) : nullptr;
}

void onFrameReady(void *ctx)
{
    QMetaObject::invokeMethod(static_cast<MpvNotifier *>(ctx), &MpvNotifier::frameReady, Qt::QueuedConnection);
}

class MpvRenderer : public QQuickFramebufferObject::Renderer
{
public:
    explicit MpvRenderer(std::shared_ptr<MpvHandle> handle) : m_handle(std::move(handle)) {}

    ~MpvRenderer() override
    {
        // Runs with the GL context current; must happen before mpv is destroyed,
        // which the shared handle guarantees.
        if (m_ctx)
            m_handle->api->renderFree(m_ctx);
        qInfo("mpv: render context freed");
    }

    QOpenGLFramebufferObject *createFramebufferObject(const QSize &size) override
    {
        QOpenGLFramebufferObjectFormat format;
        format.setAttachment(QOpenGLFramebufferObject::CombinedDepthStencil);
        return new QOpenGLFramebufferObject(size, format);
    }

    void render() override
    {
        if (!m_ctx && !createContext())
            return;
        QOpenGLFramebufferObject *fbo = framebufferObject();
        mpv_opengl_fbo target{int(fbo->handle()), fbo->width(), fbo->height(), 0};
        // The FBO is drawn as a texture in GL orientation (origin bottom left),
        // which is what mpv renders without flipping (checked with testsrc2).
        int flipY = 0;
        // Never wait inside mpv for the frame's display time: Qt swaps and
        // paces the frames. Waiting here blocked the render thread, and with
        // it the GUI thread, when the display was switched off (0.7.4).
        int block = 0;
        mpv_render_param params[] = {{MPV_RENDER_PARAM_OPENGL_FBO, &target},
                                     {MPV_RENDER_PARAM_FLIP_Y, &flipY},
                                     {MPV_RENDER_PARAM_BLOCK_FOR_TARGET_TIME, &block},
                                     {MPV_RENDER_PARAM_INVALID, nullptr}};
        m_handle->api->renderRender(m_ctx, params);
        // mpv changes GL state behind the scene graph's back.
        QQuickOpenGLUtils::resetOpenGLState();
    }

private:
    bool createContext()
    {
        mpv_opengl_init_params gl{getProcAddress, nullptr};
        const char *apiType = MPV_RENDER_API_TYPE_OPENGL;
        mpv_render_param params[] = {{MPV_RENDER_PARAM_API_TYPE, const_cast<char *>(apiType)},
                                     {MPV_RENDER_PARAM_OPENGL_INIT_PARAMS, &gl},
                                     {MPV_RENDER_PARAM_INVALID, nullptr}};
        if (m_handle->api->renderCreate(&m_ctx, m_handle->mpv, params) < 0) {
            qWarning("mpv: could not create the OpenGL render context");
            m_ctx = nullptr;
            return false;
        }
        m_handle->api->renderSetUpdateCallback(m_ctx, onFrameReady, m_handle->notifier);
        QMetaObject::invokeMethod(m_handle->notifier, &MpvNotifier::renderReady, Qt::QueuedConnection);
        return true;
    }

    std::shared_ptr<MpvHandle> m_handle;
    mpv_render_context *m_ctx = nullptr;
};

void onWakeup(void *ctx)
{
    QMetaObject::invokeMethod(static_cast<MpvNotifier *>(ctx), &MpvNotifier::eventsPending, Qt::QueuedConnection);
}

} // namespace

// ── MpvSurface ───────────────────────────────────────────────────────────

MpvSurface::MpvSurface(std::shared_ptr<MpvHandle> handle, QQuickItem *parent)
    : QQuickFramebufferObject(parent)
    , m_handle(std::move(handle))
{
}

QQuickFramebufferObject::Renderer *MpvSurface::createRenderer() const
{
    return new MpvRenderer(m_handle);
}

// ── MpvItem ──────────────────────────────────────────────────────────────

MpvItem::MpvItem(QQuickItem *parent)
    : QQuickItem(parent)
{
}

MpvItem::~MpvItem() = default;

void MpvItem::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);
    if (m_surface)
        m_surface->setSize(newGeometry.size());
}

bool MpvItem::ensureStarted()
{
    if (m_handle)
        return true;
    const LibMpv::Api *api = LibMpv::api();
    mpv_handle *mpv = api ? api->create() : nullptr;
    if (!mpv) {
        emit errorOccurred(tr("libmpv could not be loaded."));
        return false;
    }
    auto handle = std::make_shared<MpvHandle>(api, mpv);
    api->setOptionString(mpv, "vo", "libmpv");
    m_applied.clear();
    applyOptions(*handle);
    applyCarriedVolume(*handle);
    if (api->initialize(mpv) < 0) {
        emit errorOccurred(tr("mpv could not be started."));
        return false;   // the handle's destructor cleans up
    }
    api->observeProperty(mpv, PropTimePos, "time-pos", MPV_FORMAT_DOUBLE);
    api->observeProperty(mpv, PropDuration, "duration", MPV_FORMAT_DOUBLE);
    api->observeProperty(mpv, PropPause, "pause", MPV_FORMAT_FLAG);
    api->observeProperty(mpv, PropEofReached, "eof-reached", MPV_FORMAT_FLAG);
    api->observeProperty(mpv, PropTrackList, "track-list", MPV_FORMAT_NODE);
    api->observeProperty(mpv, PropVolume, "volume", MPV_FORMAT_DOUBLE);
    api->observeProperty(mpv, PropMute, "mute", MPV_FORMAT_FLAG);
    api->observeProperty(mpv, PropAudioOutFormat, "audio-out-params/format", MPV_FORMAT_STRING);
    connect(handle->notifier, &MpvNotifier::eventsPending, this, &MpvItem::drainEvents);
    auto *surface = new MpvSurface(handle, this);   // its first frame creates the render context
    surface->setSize(size());
    connect(handle->notifier, &MpvNotifier::frameReady, surface, &QQuickItem::update);
    connect(handle->notifier, &MpvNotifier::renderReady, this, [this]() {
        m_renderReady = true;
        if (!m_pendingFile.isEmpty())
            startPendingLoad();
    });
    api->setWakeupCallback(mpv, onWakeup, handle->notifier);
    m_handle = std::move(handle);
    m_surface = surface;
    qInfo("mpv: started");
    return true;
}

void MpvItem::applyCarriedVolume(const MpvHandle &h)
{
    if (m_carriedVolume < 0)
        return;
    // Settings › Audio & Video changed the volume since: the new value wins.
    if (m_applied.value(QStringLiteral("volume")) == m_carriedApplied.value(QStringLiteral("volume")))
        h.api->setOptionString(h.mpv, "volume", QByteArray::number(m_carriedVolume).constData());
    h.api->setOptionString(h.mpv, "mute", m_carriedMute ? "yes" : "no");
}

void MpvItem::releaseMpv()
{
    if (!m_handle)
        return;
    m_carriedApplied = m_applied;
    m_carriedVolume = m_volume;
    m_carriedMute = m_muted;
    disconnect(m_handle->notifier, nullptr, this, nullptr);
    m_handle.reset();
    m_renderReady = false;
    // The scene graph drops the surface's node and renderer at its next sync,
    // which frees the render context (render thread, GL current) and, as the
    // last owner of the handle, mpv itself.
    delete m_surface;
    setPassthroughFormat(QString());
    m_audioTracks.clear();
    m_subtitleTracks.clear();
    emit tracksChanged();
    qInfo("mpv: released");
}

void MpvItem::command(const QStringList &args)
{
    if (!m_handle)
        return;
    QList<QByteArray> utf8;
    QList<const char *> argv;
    for (const QString &a : args)
        utf8.append(a.toUtf8());
    for (const QByteArray &a : std::as_const(utf8))
        argv.append(a.constData());
    argv.append(nullptr);
    m_handle->api->commandAsync(m_handle->mpv, 0, argv.data());
}

void MpvItem::setPropertyString(const char *name, const QString &value)
{
    if (!m_handle)
        return;
    QByteArray v = value.toUtf8();
    char *data = v.data();
    m_handle->api->setPropertyAsync(m_handle->mpv, 0, name, MPV_FORMAT_STRING, &data);
}

bool MpvItem::applyOptions(const MpvHandle &h)
{
    // The last entry per name wins (extra arguments override the settings),
    // so a value overridden later is never set in between.
    QStringList order;
    QHash<QString, QString> wanted;
    for (const QVariant &opt : std::as_const(m_options)) {
        const QStringList kv = opt.toStringList();
        if (kv.size() != 2)
            continue;
        if (!wanted.contains(kv.at(0)))
            order << kv.at(0);
        wanted.insert(kv.at(0), kv.at(1));
    }
    // Only changed values are set: a volume picked with the keys stays for
    // the next movie unless Settings changed it. After mpv_initialize,
    // setting an option sets the property of the same name.
    bool audioChanged = false;
    for (const QString &name : std::as_const(order)) {
        const QString &value = wanted[name];
        if (m_applied.contains(name) && m_applied.value(name) == value)
            continue;
        if (h.api->setOptionString(h.mpv, name.toUtf8(), value.toUtf8()) < 0)
            qWarning("mpv: option %s=%s was rejected", qPrintable(name), qPrintable(value));
        m_applied.insert(name, value);
        audioChanged |= name.startsWith(QLatin1String("audio-"));
    }
    return audioChanged;
}

bool MpvItem::load(const QString &filePath, double startMs)
{
    const bool running = m_handle != nullptr;
    if (!ensureStarted())
        return false;
    // Settings > Audio & Video may have changed since the last movie. The
    // audio output is opened again so passthrough, device and exclusive mode
    // take effect.
    if (running && applyOptions(*m_handle))
        command({QStringLiteral("ao-reload")});
    resetState();
    m_pendingFile = filePath;
    m_pendingStartMs = startMs;
    m_active = true;
    emit activeChanged();
    // vo=libmpv fails ("nothing to play") without a render context, which the
    // renderer creates on its first frame; until then the file waits.
    if (m_renderReady)
        startPendingLoad();
    else if (m_surface)
        m_surface->update();
    return true;
}

void MpvItem::startPendingLoad()
{
    // "start" instead of loadfile's per-file options: the option syntax of
    // loadfile changed in mpv 0.38, and Ubuntu 24.04 ships 0.37.
    const QByteArray start = m_pendingStartMs > 0 ? QByteArray::number(m_pendingStartMs / 1000.0, 'f', 3)
                                                  : QByteArray("none");
    m_handle->api->setOptionString(m_handle->mpv, "start", start.constData());
    command({QStringLiteral("loadfile"), m_pendingFile, QStringLiteral("replace")});
    m_pendingFile.clear();
}

void MpvItem::resetState()
{
    m_finishedSent = false;
    m_positionMs = 0;
    m_ended = false;
    emit positionChanged();
    emit endedChanged();
}

void MpvItem::togglePause() { command({QStringLiteral("cycle"), QStringLiteral("pause")}); }
void MpvItem::play() { setPropertyString("pause", QStringLiteral("no")); }
void MpvItem::pause() { setPropertyString("pause", QStringLiteral("yes")); }

void MpvItem::seek(double relativeSeconds)
{
    command({QStringLiteral("seek"), QString::number(relativeSeconds), QStringLiteral("relative+exact")});
}

void MpvItem::seekTo(double seconds)
{
    command({QStringLiteral("seek"), QString::number(qMax(0.0, seconds)), QStringLiteral("absolute")});
}

void MpvItem::setAudio(int trackId) { setPropertyString("aid", QString::number(trackId)); }

void MpvItem::setSubtitle(int trackId)
{
    setPropertyString("sid", trackId > 0 ? QString::number(trackId) : QStringLiteral("no"));
}

void MpvItem::setVolume(int volume) { setPropertyString("volume", QString::number(qBound(0, volume, 100))); }
void MpvItem::toggleMute() { command({QStringLiteral("cycle"), QStringLiteral("mute")}); }

void MpvItem::stop()
{
    if (!m_active)
        return;
    m_pendingFile.clear();
    command({QStringLiteral("stop")});
    m_active = false;
    emit activeChanged();
    if (!m_finishedSent) {
        m_finishedSent = true;
        emit finished(m_positionMs, m_durationMs, m_ended);
    }
    releaseMpv();
}
