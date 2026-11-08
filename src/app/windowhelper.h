#pragma once

#include <QObject>
#include <QRect>
#include <QSize>
#include <QWindow>
#include <QtQml/qqmlregistration.h>

// Screen queries QML cannot do on its own (per-screen available geometry,
// physical resolution). Screens are addressed by QScreen::name(); an unknown
// or empty name means the primary screen.
class WindowHelper : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit WindowHelper(QObject *parent = nullptr);

    // Logical geometry excluding the taskbar / panels.
    Q_INVOKABLE QRect availableGeometry(const QString &screenName) const;
    Q_INVOKABLE QRect screenGeometry(const QString &screenName) const;
    // Resolution in device pixels (e.g. 3840x2160 even at 150 % scaling).
    Q_INVOKABLE QSize physicalSize(const QString &screenName) const;
    // Name of the screen containing the point, or "" if none does.
    Q_INVOKABLE QString screenAt(int x, int y) const;
    Q_INVOKABLE QString primaryScreenName() const;
    Q_INVOKABLE bool hasScreen(const QString &screenName) const;
    // Minimizes without making the window active. Qt's showMinimized() activates
    // it on Windows, which takes the focus from a just started full-screen
    // player and makes MPC-HC minimize itself too.
    Q_INVOKABLE void minimizeWithoutActivation(QWindow *window) const;
    // Counterpart after playback: un-minimizes and brings the window to the
    // front even though the player, not MatryoshkaV2, had the foreground last.
    Q_INVOKABLE void restoreToForeground(QWindow *window) const;
    // Readable name of a key press for the key test of About > Remote control,
    // e.g. "Ctrl+Shift+F9" or "Media Play"; "" for a lone modifier key.
    Q_INVOKABLE QString keyName(int key, int modifiers) const;
    // Play in the Media Center: the media keys, and Ctrl+P for receivers whose
    // remote profile sends that instead (FLIRC's Play and Pause buttons).
    Q_INVOKABLE bool isPlayKey(int key, int modifiers) const;

signals:
    void screensChanged();
};
