#pragma once

// Registers core classes (which stay QML-free for testability) as QML types.
#include "appconfig.h"
#include "instancechannel.h"

#include <QJSEngine>
#include <QQmlEngine>
#include <QtQml/qqmlregistration.h>

struct AppConfigForeign
{
    Q_GADGET
    QML_FOREIGN(AppConfig)
    QML_NAMED_ELEMENT(AppConfig)
};

// The single-instance channel is created in main.cpp before the engine (it
// decides whether this process runs at all); QML gets that same object.
struct InstanceChannelForeign
{
    Q_GADGET
    QML_FOREIGN(InstanceChannel)
    QML_SINGLETON
    QML_NAMED_ELEMENT(InstanceChannel)

public:
    inline static InstanceChannel *s_singletonInstance = nullptr;

    static InstanceChannel *create(QQmlEngine *, QJSEngine *engine)
    {
        Q_ASSERT(s_singletonInstance);
        Q_ASSERT(engine->thread() == s_singletonInstance->thread());
        QJSEngine::setObjectOwnership(s_singletonInstance, QJSEngine::CppOwnership);
        return s_singletonInstance;
    }
};
