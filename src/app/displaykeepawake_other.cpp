#include "displaykeepawake.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>

// freedesktop screensaver inhibition (GNOME, KDE, most desktops). The call
// is short and local; without a session bus or service nothing happens.
void DisplayKeepAwake::apply(bool on)
{
    QDBusInterface saver(QStringLiteral("org.freedesktop.ScreenSaver"), QStringLiteral("/org/freedesktop/ScreenSaver"),
                         QStringLiteral("org.freedesktop.ScreenSaver"), QDBusConnection::sessionBus());
    if (!saver.isValid())
        return;
    if (on) {
        const QDBusReply<quint32> reply = saver.call(QStringLiteral("Inhibit"), QStringLiteral("MatryoshkaV2"),
                                                     QStringLiteral("Playing a movie"));
        m_cookie = reply.isValid() ? reply.value() : 0;
    } else if (m_cookie != 0) {
        saver.call(QStringLiteral("UnInhibit"), m_cookie);
        m_cookie = 0;
    }
}

// No display-state notification here: displayOn stays true.
void DisplayKeepAwake::registerDisplayNotification() {}
void DisplayKeepAwake::unregisterDisplayNotification() {}
bool DisplayKeepAwake::nativeEventFilter(const QByteArray &, void *, qintptr *) { return false; }
