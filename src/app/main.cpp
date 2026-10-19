#include "appinfo.h"
#include "backuparchive.h"
#include "backuprestorecontroller.h"
#include "paths.h"

#include <QFontDatabase>
#include <QGuiApplication>
#include <QIcon>
#include <QLockFile>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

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
} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    // Pins the data folder (%LOCALAPPDATA%\MatryoshkaV2, ~/.local/share/MatryoshkaV2)
    // independent of the executable's file name.
    app.setApplicationName(AppInfo::name());
    app.setApplicationVersion(AppInfo::version());
#ifndef Q_OS_WIN
    // Windows takes the icon from app.rc; Linux needs it at run time.
    app.setWindowIcon(QIcon(kResourceRoot + QStringLiteral("icons/matryoshka.png")));
    app.setDesktopFileName(QStringLiteral("matryoshkav2"));
#endif

    // Declared before the engine: released only after everything has saved.
    QLockFile instanceLock(Paths::dataDir() + QStringLiteral("/instance.lock"));
    applyPendingRestore(instanceLock, app.arguments().contains(BackupRestoreController::kFinishRestoreArg));

    loadBundledFonts();
    // "Basic" is the most customisable style: every control is themed via Theme.qml.
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("MatryoshkaV2", "Main");
    return app.exec();
}
