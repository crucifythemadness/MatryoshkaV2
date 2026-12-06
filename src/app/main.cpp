#include "appinfo.h"
#include "applog.h"
#include "backuparchive.h"
#include "backuprestorecontroller.h"
#include "instancechannel.h"
#include "mediakeyfilter.h"
#include "pointerhider.h"
#include "paths.h"
#include "playerprofile.h"
#include "qmlforeign.h"

#include <QFontDatabase>
#include <QGuiApplication>
#include <QIcon>
#include <QLockFile>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QScreen>

namespace {
const QString kResourceRoot = QStringLiteral(":/qt/qml/MatryoshkaV2/resources/");

// Theme.qml names Manrope (headlines), Inter (body) and JetBrains Mono; all
// three are bundled (SIL Open Font License) so the look does not depend on
// what is installed on the machine.
void loadBundledFonts()
{
    const QStringList fonts{QStringLiteral("manrope.ttf"), QStringLiteral("inter.ttf"),
                            QStringLiteral("jetbrainsmono.ttf")};
    for (const QString &font : fonts) {
        if (QFontDatabase::addApplicationFont(kResourceRoot + QStringLiteral("fonts/") + font) < 0)
            qWarning("Could not load bundled font %s", qPrintable(font));
    }
}

// A restore unpacked by the previous instance is put in place before anything
// reads the data folder. After "Restore and restart" the old instance may
// still be saving, so the new one waits for its instance lock first.
void applyPendingRestore(QLockFile &lock, bool afterRestart)
{
    lock.setStaleLockTime(0);   // stale only when the owning process is gone
    if (!lock.tryLock(afterRestart ? 20000 : 0)) {
        if (PendingRestore::isPending(Paths::dataDir()))
            qWarning("Another MatryoshkaV2 is running; the restore is applied at the next start.");
        return;
    }
    QString error;
    if (PendingRestore::isPending(Paths::dataDir()) && !PendingRestore::apply(Paths::dataDir(), &error))
        qWarning("%s", qPrintable(error));
}

// Read after a pending restore is applied: the restored config decides.
bool embeddedPlayerConfigured()
{
    const AppConfig config(Paths::configFile());
    return PlayerSettings::fromJson(config.section(QStringLiteral("player"))).kind
           == PlayerSettings::Kind::MpvEmbedded;
}
// With the HDMI link through a receiver, a display switched off can take the
// screen away; the log shows when (0.7.5).
void logScreenChanges(QGuiApplication &app)
{
    qInfo("%s %s started", qPrintable(AppInfo::name()), qPrintable(AppInfo::version()));
    QObject::connect(&app, &QGuiApplication::screenAdded, &app,
                     [](QScreen *s) { qInfo("screen: added %s", qPrintable(s->name())); });
    QObject::connect(&app, &QGuiApplication::screenRemoved, &app,
                     [](QScreen *s) { qInfo("screen: removed %s", qPrintable(s->name())); });
}
} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    // Pins the data folder (%LOCALAPPDATA%\MatryoshkaV2, ~/.local/share/MatryoshkaV2)
    // independent of the executable's file name.
    app.setApplicationName(AppInfo::name());
    app.setApplicationVersion(AppInfo::version());
    // Separate Play / Pause buttons of a remote arrive as WM_APPCOMMAND only.
    MediaKeyFilter mediaKeys;
    app.installNativeEventFilter(&mediaKeys);
    // Remote in charge: no pointer, no hover highlights (see pointerhider.h).
    PointerHider pointerHider;
    app.installEventFilter(&pointerHider);
#ifndef Q_OS_WIN
    // Windows takes the icon from app.rc; Linux needs it at run time.
    app.setWindowIcon(QIcon(kResourceRoot + QStringLiteral("icons/matryoshka.png")));
    app.setDesktopFileName(QStringLiteral("matryoshkav2"));
#endif

    // Declared before the engine: released only after everything has saved.
    QLockFile instanceLock(Paths::dataDir() + QStringLiteral("/instance.lock"));
    const bool afterRestore = app.arguments().contains(BackupRestoreController::kFinishRestoreArg);
    applyPendingRestore(instanceLock, afterRestore);

    // One instance per data folder: a second start (e.g. the remote's hotkey
    // pressed again) brings the running one to the front and ends here. After
    // "Restore and restart" the old instance is quitting, so never hand over to
    // it. If the running instance does not answer (hung, or a version before
    // 0.6.12), start anyway as before.
    InstanceChannel channel(Paths::dataDir(), app.arguments());
    if (instanceLock.isLocked())
        channel.listen();
    else if (!afterRestore && channel.forwardToRunning())
        return 0;
    InstanceChannelForeign::s_singletonInstance = &channel;
    // Only the instance owning the data folder: another one would replace the
    // log of the running instance.
    if (instanceLock.isLocked()) {
        AppLog::install(Paths::dataDir() + QStringLiteral("/logs"));
        logScreenChanges(app);
    }

    // The integrated player renders through libmpv's OpenGL API, so the scene
    // graph must use OpenGL. Only then: Direct3D stays the default on Windows
    // for everyone else. The graphics API is fixed per process, hence the
    // restart when the player kind changes (Settings › Player).
    if (embeddedPlayerConfigured())
        QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);

    loadBundledFonts();
    // "Basic" is the most customisable style: every control is themed via Theme.qml.
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("MatryoshkaV2", "Main");
    return app.exec();
}
