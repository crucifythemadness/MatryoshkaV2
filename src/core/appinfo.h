#pragma once

#include <QString>

// Static application metadata shown in the About dialog and in logs.
namespace AppInfo {

QString name();
QString tagline();
QString version();
QString buildDate();
QString qtRuntimeVersion();
QString qtBuildVersion();
QString compiler();
QString platform();
QString license();

} // namespace AppInfo
