#pragma once

#include <QString>

// logs/matryoshka.log in the data folder: Qt's info, warning and error
// messages with a time stamp, plus the display / window / mpv events that
// matter when the Media Center PC hangs (0.7.5). Each line is flushed at once,
// so the log survives a freeze or a hard power-off. A new log per start; the
// previous one is kept as matryoshka.log.old. Messages still reach stderr.
namespace AppLog {

void install(const QString &logDir);

} // namespace AppLog
