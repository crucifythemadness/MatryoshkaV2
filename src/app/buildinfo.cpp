#include "buildinfo.h"

#include "appinfo.h"

QString BuildInfo::name() const { return AppInfo::name(); }
QString BuildInfo::tagline() const { return AppInfo::tagline(); }
QString BuildInfo::version() const { return AppInfo::version(); }
QString BuildInfo::buildDate() const { return AppInfo::buildDate(); }
QString BuildInfo::compiler() const { return AppInfo::compiler(); }
QString BuildInfo::platform() const { return AppInfo::platform(); }
QString BuildInfo::license() const { return AppInfo::license(); }
QString BuildInfo::qtRuntimeVersion() const { return AppInfo::qtRuntimeVersion(); }

QString BuildInfo::qtVersion() const
{
    return QStringLiteral("%1 (built with %2)").arg(AppInfo::qtRuntimeVersion(), AppInfo::qtBuildVersion());
}
