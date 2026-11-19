#include "libmpv.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QLibrary>
#include <QMutex>

namespace LibMpv {

namespace {

struct Loaded
{
    QLibrary library;
    Api api;
    bool ok = false;
};

template <typename Fn>
bool resolveOne(QLibrary &lib, Fn &fn, const char *name)
{
    fn = reinterpret_cast<Fn>(lib.resolve(name));
    return fn != nullptr;
}

bool resolveAll(QLibrary &lib, Api &a)
{
    bool ok = true;
    ok &= resolveOne(lib, a.clientApiVersion, "mpv_client_api_version");
    ok &= resolveOne(lib, a.create, "mpv_create");
    ok &= resolveOne(lib, a.initialize, "mpv_initialize");
    ok &= resolveOne(lib, a.terminateDestroy, "mpv_terminate_destroy");
    ok &= resolveOne(lib, a.setOptionString, "mpv_set_option_string");
    ok &= resolveOne(lib, a.command, "mpv_command");
    ok &= resolveOne(lib, a.commandAsync, "mpv_command_async");
    ok &= resolveOne(lib, a.setProperty, "mpv_set_property");
    ok &= resolveOne(lib, a.setPropertyAsync, "mpv_set_property_async");
    ok &= resolveOne(lib, a.getProperty, "mpv_get_property");
    ok &= resolveOne(lib, a.observeProperty, "mpv_observe_property");
    ok &= resolveOne(lib, a.waitEvent, "mpv_wait_event");
    ok &= resolveOne(lib, a.setWakeupCallback, "mpv_set_wakeup_callback");
    ok &= resolveOne(lib, a.free, "mpv_free");
    ok &= resolveOne(lib, a.freeNodeContents, "mpv_free_node_contents");
    ok &= resolveOne(lib, a.errorString, "mpv_error_string");
    ok &= resolveOne(lib, a.renderCreate, "mpv_render_context_create");
    ok &= resolveOne(lib, a.renderFree, "mpv_render_context_free");
    ok &= resolveOne(lib, a.renderRender, "mpv_render_context_render");
    ok &= resolveOne(lib, a.renderSetUpdateCallback, "mpv_render_context_set_update_callback");
    ok &= resolveOne(lib, a.renderUpdate, "mpv_render_context_update");
    ok &= resolveOne(lib, a.renderReportSwap, "mpv_render_context_report_swap");
    return ok;
}

bool loadInto(Loaded &l, const QStringList &paths, QString *error)
{
    QStringList tried;
    for (const QString &path : paths) {
        if (path.contains(QLatin1Char('/')) && !QFileInfo::exists(path))
            continue;
        l.library.setFileName(path);
        if (!l.library.load()) {
            tried << l.library.errorString();
            continue;
        }
        if (!resolveAll(l.library, l.api)) {
            tried << QStringLiteral("%1: not a libmpv with the render API").arg(path);
            l.library.unload();
            continue;
        }
        // The headers are API 2.x; an older major version has other symbols.
        if ((l.api.clientApiVersion() >> 16) != (MPV_CLIENT_API_VERSION >> 16)) {
            tried << QStringLiteral("%1: libmpv client API %2 is not supported")
                         .arg(path).arg(l.api.clientApiVersion() >> 16);
            l.library.unload();
            continue;
        }
        l.ok = true;
        return true;
    }
    if (error)
        *error = tried.isEmpty() ? QStringLiteral("libmpv was not found") : tried.join(QLatin1Char('\n'));
    return false;
}

Loaded &shared()
{
    static Loaded instance;
    return instance;
}

} // namespace

QStringList candidatePaths()
{
    const QString appDir = QCoreApplication::applicationDirPath();
    QStringList paths;
#ifdef Q_OS_WIN
    paths << appDir + QStringLiteral("/libmpv-2.dll") << QStringLiteral("libmpv-2.dll");
#else
    paths << appDir + QStringLiteral("/../lib/libmpv.so.2") << appDir + QStringLiteral("/lib/libmpv.so.2")
          << appDir + QStringLiteral("/libmpv.so.2") << QStringLiteral("libmpv.so.2");
#endif
    return paths;
}

const Api *api()
{
    static QMutex mutex;
    static bool attempted = false;
    QMutexLocker lock(&mutex);
    Loaded &l = shared();
    if (!attempted) {
        attempted = true;   // a missing library is not searched again per movie
        QString error;
        if (!loadInto(l, candidatePaths(), &error))
            qWarning("Integrated player unavailable: %s", qPrintable(error));
    }
    return l.ok ? &l.api : nullptr;
}

bool isAvailable()
{
    return api() != nullptr;
}

QString loadedFrom()
{
    return isAvailable() ? QDir::toNativeSeparators(shared().library.fileName()) : QString();
}

QString versionText()
{
    const Api *a = api();
    if (!a)
        return {};
    const unsigned long v = a->clientApiVersion();
    return QStringLiteral("client API %1.%2").arg(v >> 16).arg(v & 0xffff);
}

bool tryLoad(const QStringList &paths, QString *error)
{
    Loaded probe;
    const bool ok = loadInto(probe, paths, error);
    if (ok)
        probe.library.unload();
    return ok;
}

} // namespace LibMpv
