#include "playercontroller.h"

#include "libmpv.h"
#include "playerwindow.h"

#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QScreen>
#include <QUrl>

PlayerController::PlayerController(QObject *parent)
    : QObject(parent)
{
    connect(&m_watchPoll, &QTimer::timeout, this, &PlayerController::onWatchTick);
    connect(&m_exitPoll, &QTimer::timeout, this, &PlayerController::onExitPollTick);
    m_settle.setSingleShot(true);
    connect(&m_settle, &QTimer::timeout, this, [this]() {
        stopMinimizeWatch();
        emit minimizeRequested();
        // Make sure MPC-HC is in front once MatryoshkaV2 has stepped aside.
        if (!m_watchExe.isEmpty())
            QTimer::singleShot(0, this, [exe = m_watchExe]() { PlayerWindow::activate(exe); });
    });
}

PlayerController::~PlayerController()
{
    // QProcess kills its child when destroyed; the movie must keep playing
    // after MatryoshkaV2 closes, so the running process object is let go.
    if (m_process && m_process->state() != QProcess::NotRunning) {
        m_process->disconnect(this);
        m_process->setParent(nullptr);
        m_process = nullptr;
    }
}

PlayerSettings PlayerController::settings() const
{
    return m_config ? PlayerSettings::fromJson(m_config->section(QStringLiteral("player"))) : PlayerSettings();
}

// 1-based position of the screen in the system's monitor list (Windows
// enumerates monitors in the same order Qt lists them).
int PlayerController::monitorIndex(const QString &screenName)
{
    const QList<QScreen *> screens = QGuiApplication::screens();
    for (int i = 0; i < screens.size(); ++i)
        if (screens.at(i)->name() == screenName)
            return i + 1;
    return 0;
}

bool PlayerController::checkPlayable(const QString &fileId, QString *file)
{
    if (!m_library)
        return false;
    if (!m_library->isOnlineById(fileId)) {
        emit message(tr("This file is on \"%1\", which is offline.").arg(m_library->volumeNameById(fileId)), true);
        return false;
    }
    *file = m_library->filePathById(fileId);
    if (!QFileInfo::exists(*file)) {
        emit message(tr("The file was not found – rescan its folder.\n%1").arg(*file), true);
        return false;
    }
    return true;
}

bool PlayerController::playEmbedded(const QString &fileId, const QString &file, qint64 startMs)
{
    if (!LibMpv::isAvailable()) {
        emit message(tr("The integrated player needs libmpv, which was not found. Reinstall MatryoshkaV2 or choose another player in Settings › Player."), true);
        return false;
    }
    if (!embeddedReady()) {
        emit message(tr("Restart MatryoshkaV2 to use the integrated player (Settings › Player)."), true);
        return false;
    }
    m_library->markPlayed(fileId);
    emit playbackStarted(fileId);
    emit embeddedPlayRequested(fileId, file, m_library->details(fileId).value("title").toString(),
                               double(qMax<qint64>(0, startMs)));
    return true;
}

bool PlayerController::play(const QString &fileId, const QString &screenName, double startMs)
{
    QString file;
    if (!checkPlayable(fileId, &file))
        return false;
    const PlayerSettings s = settings();
    if (s.kind == PlayerSettings::Kind::MpvEmbedded)
        return playEmbedded(fileId, file, qint64(startMs));
    // A configured path that no longer exists is an error - never silently
    // start a different player than the one the user chose.
    if (!s.executable.isEmpty() && !QFileInfo(s.executable).isFile()) {
        emit message(tr("The player \"%1\" was not found. Check Settings › Player.").arg(s.executable), true);
        return false;
    }
    const QString exe = PlayerProfile::findExecutable(s);
    if (exe.isEmpty()) {
        emit message(tr("%1 was not found. Set its location in Settings › Player.")
                         .arg(PlayerProfile::displayName(s.kind)), true);
        return false;
    }

    // mpv always gets the IPC channel: it tells where playback stopped
    // (resume) and when the window is up (minimize while playing).
    const bool isMpv = s.kind == PlayerSettings::Kind::Mpv;
    const QString ipcServer = isMpv && !PlayerProfile::hasOwnIpcServer(s) ? MpvIpcWatcher::uniqueServerPath()
                                                                          : QString();
    m_exitPoll.stop();
    m_playerExe = s.kind == PlayerSettings::Kind::MpcHc ? QFileInfo(exe).fileName() : QString();
    const qint64 start = isMpv ? qint64(startMs) : 0;
    if (!startProcess(exe, PlayerProfile::arguments(s, file, monitorIndex(screenName), ipcServer, start)))
        return false;

    m_library->markPlayed(fileId);
    MpvIpcWatcher *ipc = ipcServer.isEmpty() ? nullptr : startResumeWatch(fileId, ipcServer);
    emit playingChanged();
    emit playbackStarted(fileId);
    if (s.minimizeWhilePlaying)
        startMinimizeWatch(s.kind == PlayerSettings::Kind::MpcHc ? QFileInfo(exe).fileName() : QString(), ipc);
    return true;
}

bool PlayerController::startProcess(const QString &exe, const QStringList &args)
{
    if (m_process && m_process->state() != QProcess::NotRunning) {
        m_process->disconnect(this); // a second movie: let the first player run on
        m_process->setParent(nullptr);
    }
    m_process = new QProcess(this);
    m_process->setProgram(exe);
    m_process->setArguments(args);
    m_process->setWorkingDirectory(QFileInfo(exe).absolutePath());
    connect(m_process, &QProcess::finished, this, &PlayerController::onFinished);
    connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            stopMinimizeWatch();
            emit message(tr("The player could not be started."), true);
        }
    });
    m_process->start();
    if (!m_process->waitForStarted(5000))
        return false;
    m_runTime.start();
    return true;
}

// ── Minimize watch ───────────────────────────────────────────────────────
// Minimizes as soon as the player's window is up instead of after a guessed
// delay: MPC-HC by enumerating windows (Windows), mpv via its IPC channel
// ("vo-configured", works on X11, Wayland and Windows). Fallback: timeout.

void PlayerController::startMinimizeWatch(const QString &exeFileName, MpvIpcWatcher *ipc)
{
    stopMinimizeWatch();
    m_watching = true;
    m_watchExe = exeFileName;
    m_watchClock.start();
    m_ipc = ipc;
    if (m_ipc)
        connect(m_ipc, &MpvIpcWatcher::windowReady, this, &PlayerController::onPlayerWindowSeen);
    m_watchPoll.start(kWatchPollMs);
}

void PlayerController::onWatchTick()
{
    if (!m_watching || m_settle.isActive())
        return;
    if (!m_watchExe.isEmpty() && PlayerWindow::isVisible(m_watchExe))
        onPlayerWindowSeen();
    else if (m_watchClock.elapsed() >= kWatchTimeoutMs)
        m_settle.start(0); // nothing detected: minimize anyway
}

void PlayerController::onPlayerWindowSeen()
{
    if (m_watching && !m_settle.isActive())
        m_settle.start(kSettleMs);
}

void PlayerController::stopMinimizeWatch()
{
    m_watching = false;
    m_watchPoll.stop();
    m_settle.stop();
    // The watcher itself lives on until mpv quits (resume position).
    if (m_ipc)
        disconnect(m_ipc, &MpvIpcWatcher::windowReady, this, &PlayerController::onPlayerWindowSeen);
    m_ipc = nullptr;
}

// Before 0.6.9 a run under 5 s was always taken as "handed over to a running
// instance" and MatryoshkaV2 stayed minimized for good, also when the user
// simply quit the player right away. MPC-HC now asks the window list instead:
// a window of the same player left after our process ended is the instance
// that took over the file, and MatryoshkaV2 comes back once it is closed.
// mpv (no window enumeration) keeps the time rule.
// A player quit before its window was seen must not minimize MatryoshkaV2
// afterwards via the watch timeout; a taken-over instance keeps the watch.
void PlayerController::onFinished()
{
    emit playingChanged();
    if (!m_playerExe.isEmpty()) {
        if (PlayerWindow::exists(m_playerExe)) {
            m_exitPoll.start(kWatchPollMs * 4);
            return;
        }
        stopMinimizeWatch();
        emit playbackFinished();
    } else if (m_runTime.elapsed() >= kHandOverSeconds * 1000) {
        stopMinimizeWatch();
        emit playbackFinished();
    }
}

void PlayerController::onExitPollTick()
{
    if (PlayerWindow::exists(m_playerExe))
        return;
    m_exitPoll.stop();
    stopMinimizeWatch();
    emit playbackFinished();
}

QString PlayerController::detectedExecutable() const
{
    return PlayerProfile::findExecutable(settings());
}

QString PlayerController::playerName() const
{
    return PlayerProfile::displayName(settings().kind);
}

QString PlayerController::commandPreview(const QString &screenName) const
{
    const PlayerSettings s = settings();
    if (s.kind == PlayerSettings::Kind::MpvEmbedded)
        return QString();   // no command line
    const QString exe = PlayerProfile::findExecutable(s);
#ifdef Q_OS_WIN
    const QString sample = QStringLiteral("D:\\Movies\\Heat (1995)\\Heat.mkv");
#else
    const QString sample = QStringLiteral("/media/movies/Heat (1995)/Heat.mkv");
#endif
    QStringList parts{exe.isEmpty() ? PlayerProfile::displayName(s.kind) : QFileInfo(exe).fileName()};
    // The real IPC channel name is unique per start; show a placeholder.
    const QString ipc = s.kind == PlayerSettings::Kind::Mpv ? QStringLiteral("<ipc-channel>") : QString();
    for (const QString &arg : PlayerProfile::arguments(s, sample, monitorIndex(screenName), ipc))
        parts << (arg.contains(QLatin1Char(' ')) ? QLatin1Char('"') + arg + QLatin1Char('"') : arg);
    return parts.join(QLatin1Char(' '));
}

QString PlayerController::localPath(const QUrl &url) const
{
    return QDir::toNativeSeparators(url.isLocalFile() ? url.toLocalFile() : url.toString());
}
