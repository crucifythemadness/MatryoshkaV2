#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

// Keeps the display (and the machine) awake while `active` is true: the
// integrated player sets it while a movie plays. Without it Windows turned the
// display off after its usual 15 min in the middle of a movie, and the OpenGL
// player hung while the display was off (0.7.4). MPC-HC and the stand-alone
// mpv do the same for themselves.
// Windows: SetThreadExecutionState. Linux: org.freedesktop.ScreenSaver.Inhibit
// over D-Bus (nothing happens without such a service).
class DisplayKeepAwake : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)

public:
    explicit DisplayKeepAwake(QObject *parent = nullptr);
    ~DisplayKeepAwake() override;

    bool active() const { return m_active; }
    void setActive(bool active);

signals:
    void activeChanged();

private:
    // Platform part (displaykeepawake_win.cpp / _other.cpp).
    void apply(bool on);

    bool m_active = false;
    quint32 m_cookie = 0;   // D-Bus inhibit cookie (Linux)
};
