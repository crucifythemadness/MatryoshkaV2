#pragma once

#include <QString>

// Language codes as reported by MediaInfo ("de", "ger", "de-CH", "German").
namespace Languages {

// Lower-case ISO 639-1 code where one exists ("ger" -> "de", "de-CH" -> "de"),
// otherwise the lower-cased input; "" for unknown/undetermined ("und", "zxx").
QString normalize(const QString &code);

// English display name ("de" -> "German"); the code itself if unknown.
QString displayName(const QString &code);

} // namespace Languages
