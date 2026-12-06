#pragma once

#include <QAbstractNativeEventFilter>
#include <QObject>
#include <QPointer>
#include <QWindow>
#include <QtQml/qqmlregistration.h>

// The display's power state, both ways.
//
// `active`: keeps the display (and the machine) awake; the integrated player
// sets it while a movie plays. Without it Windows turned the display off after
// its usual 15 min in the middle of a movie, and the OpenGL player hung while
// the display was off (0.7.4). MPC-HC and the stand-alone mpv do the same for
// themselves. Windows: SetThreadExecutionState. Linux:
// org.freedesktop.ScreenSaver.Inhibit over D-Bus (nothing happens without
// such a service).
//
// `displayOn`: false while Windows has the display switched off
// (GUID_CONSOLE_DISPLAY_STATE, registered on `window`). Main.qml steps aside
// (minimizes) meanwhile, so nothing is drawn while the HDMI link through the
// receiver drops: the idle app froze the Media Center PC with the display off
// (0.7.5). Always true on Linux.
//
// MATRYOSHKA_TEST_DISPLAY_OFF_MS=<n> simulates "off" after n ms and "on" n ms
// later (tests only).
class DisplayKeepAwake : public QObject, public QAbstractNativeEventFilter
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(QWindow *window READ window WRITE setWindow NOTIFY windowChanged)
    Q_PROPERTY(bool displayOn READ displayOn NOTIFY displayOnChanged)

public:
    explicit DisplayKeepAwake(QObject *parent = nullptr);
    ~DisplayKeepAwake() override;

    bool active() const { return m_active; }
    void setActive(bool active);
    QWindow *window() const { return m_window; }
    void setWindow(QWindow *window);
    bool displayOn() const { return m_displayOn; }

    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override;

signals:
    void activeChanged();
    void windowChanged();
    void displayOnChanged();

private:
    void setDisplayOn(bool on);
    // Platform part (displaykeepawake_win.cpp / _other.cpp).
    void apply(bool on);
    void registerDisplayNotification();
    void unregisterDisplayNotification();

    bool m_active = false;
    bool m_displayOn = true;
    QPointer<QWindow> m_window;
    quint32 m_cookie = 0;               // D-Bus inhibit cookie (Linux)
    void *m_notification = nullptr;     // HPOWERNOTIFY (Windows)
};
