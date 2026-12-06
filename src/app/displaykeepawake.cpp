#include "displaykeepawake.h"

#include <QCoreApplication>
#include <QTimer>

DisplayKeepAwake::DisplayKeepAwake(QObject *parent)
    : QObject(parent)
{
    QCoreApplication::instance()->installNativeEventFilter(this);
    const int testMs = qEnvironmentVariableIntValue("MATRYOSHKA_TEST_DISPLAY_OFF_MS");
    if (testMs > 0) {
        QTimer::singleShot(testMs, this, [this]() { setDisplayOn(false); });
        QTimer::singleShot(2 * testMs, this, [this]() { setDisplayOn(true); });
    }
}

DisplayKeepAwake::~DisplayKeepAwake()
{
    // Quitting during playback must not leave the request behind.
    if (m_active)
        apply(false);
    unregisterDisplayNotification();
    QCoreApplication::instance()->removeNativeEventFilter(this);
}

void DisplayKeepAwake::setActive(bool active)
{
    if (active == m_active)
        return;
    m_active = active;
    apply(active);
    emit activeChanged();
}

void DisplayKeepAwake::setWindow(QWindow *window)
{
    if (window == m_window)
        return;
    unregisterDisplayNotification();
    m_window = window;
    if (m_window)
        registerDisplayNotification();
    emit windowChanged();
}

void DisplayKeepAwake::setDisplayOn(bool on)
{
    if (on == m_displayOn)
        return;
    m_displayOn = on;
    qInfo("display: %s", on ? "on" : "off");
    emit displayOnChanged();
}
