#include "appinfo.h"

#include "version.h"

#include <QSysInfo>
#include <QtGlobal>

const char *matryoshkaBuildDate(); // generated: buildinfo.cpp

namespace AppInfo {

QString name()
{
    return QStringLiteral("MatryoshkaV2");
}

QString tagline()
{
    return QStringLiteral("Your movie library and media center");
}

QString version()
{
    return QStringLiteral(MATRYOSHKA_VERSION);
}

QString buildDate()
{
    return QString::fromLatin1(matryoshkaBuildDate());
}

QString qtRuntimeVersion()
{
    return QString::fromLatin1(qVersion());
}

QString qtBuildVersion()
{
    return QStringLiteral(QT_VERSION_STR);
}

QString compiler()
{
#if defined(__clang__)
    return QStringLiteral("Clang %1.%2.%3").arg(__clang_major__).arg(__clang_minor__).arg(__clang_patchlevel__);
#elif defined(__GNUC__)
    return QStringLiteral("GCC %1.%2.%3").arg(__GNUC__).arg(__GNUC_MINOR__).arg(__GNUC_PATCHLEVEL__);
#elif defined(_MSC_VER)
    return QStringLiteral("MSVC %1").arg(_MSC_VER);
#else
    return QStringLiteral("unknown compiler");
#endif
}

QString platform()
{
    return QStringLiteral("%1 (%2)").arg(QSysInfo::prettyProductName(),
                                         QSysInfo::currentCpuArchitecture());
}

QString license()
{
    return QStringLiteral("GNU General Public License v3.0");
}

} // namespace AppInfo
