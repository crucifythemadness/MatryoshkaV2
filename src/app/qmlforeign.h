#pragma once

// Registers core classes (which stay QML-free for testability) as QML types.
#include "appconfig.h"

#include <QtQml/qqmlregistration.h>

struct AppConfigForeign
{
    Q_GADGET
    QML_FOREIGN(AppConfig)
    QML_NAMED_ELEMENT(AppConfig)
};
