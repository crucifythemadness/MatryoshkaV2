// PlayerController: resume positions (external mpv via IPC, the integrated
// player via embeddedStopped) and the integrated player's settings helpers.
#include "playercontroller.h"

#include "libmpv.h"
#include "paths.h"
#include "resumepolicy.h"

#include <QDir>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QtConcurrent>

MpvIpcWatcher *PlayerController::startResumeWatch(const QString &fileId, const QString &ipcServer)
{
    // Parented to the controller: if MatryoshkaV2 closes first, mpv plays on
    // and that position is simply not recorded.
    auto *watcher = new MpvIpcWatcher(ipcServer, this);
    connect(watcher, &MpvIpcWatcher::stopped, this, [this, watcher, fileId](qint64 pos, qint64 dur) {
        if (pos >= 0)   // -1: mpv quit before it ever reported a position
            storeResume(fileId, pos, dur);
        watcher->deleteLater();
    });
    watcher->start();
    return watcher;
}

void PlayerController::storeResume(const QString &fileId, qint64 positionMs, qint64 durationMs)
{
    if (!m_library)
        return;
    // mpv knows the exact length; the library's (MediaInfo) is the fallback.
    const qint64 duration = durationMs > 0 ? durationMs : m_library->durationById(fileId);
    m_library->setResumePosition(fileId, ResumePolicy::positionToStore(positionMs, duration));
}

void PlayerController::embeddedStopped(const QString &fileId, double positionMs, double durationMs)
{
    storeResume(fileId, qint64(positionMs), qint64(durationMs));
}

QVariantMap PlayerController::resumeOffer(const QString &fileId) const
{
    const PlayerSettings s = settings();
    const qint64 resume = m_library ? m_library->resumePosition(fileId) : 0;
    const bool mpvKind = s.kind != PlayerSettings::Kind::MpcHc;
    const bool offer = mpvKind && m_library && ResumePolicy::shouldOffer(resume, m_library->durationById(fileId));
    return {{"offer", offer}, {"resumeMs", double(resume)}, {"time", ResumePolicy::formatTime(resume)}};
}

QString PlayerController::libmpvVersion() const
{
    return LibMpv::versionText();
}

bool PlayerController::embeddedReady() const
{
    return QQuickWindow::graphicsApi() == QSGRendererInterface::OpenGL;
}

QVariantList PlayerController::embeddedOptions() const
{
    QVariantList list;
    // mpv's own log, overwritten each start: if the player ever hangs again,
    // it shows what mpv did last (audio output, hwdec, dropped frames).
    // First, so extra arguments (log-file=…) can still override it.
    const QString logDir = Paths::dataDir() + QStringLiteral("/logs");
    if (QDir().mkpath(logDir))
        list.append(QVariant(QStringList{QStringLiteral("log-file"),
                                         QDir::toNativeSeparators(logDir + QStringLiteral("/mpv-embedded.log"))}));
    const auto opts = PlayerProfile::embeddedOptions(settings());
    for (const auto &opt : opts)
        list.append(QVariant(QStringList{opt.first, opt.second}));
    return list;
}

QStringList PlayerController::ignoredEmbeddedArguments() const
{
    QStringList ignored;
    PlayerProfile::embeddedOptions(settings(), &ignored);
    return ignored;
}

void PlayerController::refreshAudioDevices()
{
    // Starting mpv opens the audio system (WASAPI / PipeWire), which can take
    // a moment, so it never runs on the GUI thread.
    if (m_audioDevicesPending || !LibMpv::isAvailable())
        return;
    m_audioDevicesPending = true;
    QtConcurrent::run(&LibMpv::audioDevices).then(this, [this](const QList<LibMpv::AudioDevice> &devices) {
        m_audioDevicesPending = false;
        QVariantList list;
        for (const LibMpv::AudioDevice &d : devices)
            list.append(QVariantMap{{"name", d.name}, {"description", d.description}});
        m_audioDevices = list;
        emit audioDevicesChanged();
    });
}
