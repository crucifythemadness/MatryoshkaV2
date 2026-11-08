#include "windowhelper.h"

#include <QGuiApplication>
#include <QKeySequence>
#include <QScreen>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace {
QScreen *findScreen(const QString &name)
{
    const QList<QScreen *> screens = QGuiApplication::screens();
    for (QScreen *s : screens)
        if (s->name() == name)
            return s;
    return QGuiApplication::primaryScreen();
}
} // namespace

WindowHelper::WindowHelper(QObject *parent)
    : QObject(parent)
{
    auto hook = [this](QScreen *screen) {
        connect(screen, &QScreen::availableGeometryChanged, this, &WindowHelper::screensChanged);
        emit screensChanged();
    };
    connect(qApp, &QGuiApplication::screenAdded, this, hook);
    connect(qApp, &QGuiApplication::screenRemoved, this, &WindowHelper::screensChanged);
    const QList<QScreen *> screens = QGuiApplication::screens();
    for (QScreen *s : screens)
        connect(s, &QScreen::availableGeometryChanged, this, &WindowHelper::screensChanged);
}

QRect WindowHelper::availableGeometry(const QString &screenName) const
{
    QScreen *s = findScreen(screenName);
    return s ? s->availableGeometry() : QRect();
}

QRect WindowHelper::screenGeometry(const QString &screenName) const
{
    QScreen *s = findScreen(screenName);
    return s ? s->geometry() : QRect();
}

QSize WindowHelper::physicalSize(const QString &screenName) const
{
    QScreen *s = findScreen(screenName);
    if (!s)
        return {};
    return (QSizeF(s->size()) * s->devicePixelRatio()).toSize();
}

QString WindowHelper::screenAt(int x, int y) const
{
    QScreen *s = QGuiApplication::screenAt(QPoint(x, y));
    return s ? s->name() : QString();
}

QString WindowHelper::primaryScreenName() const
{
    QScreen *s = QGuiApplication::primaryScreen();
    return s ? s->name() : QString();
}

bool WindowHelper::hasScreen(const QString &screenName) const
{
    const QList<QScreen *> screens = QGuiApplication::screens();
    for (QScreen *s : screens)
        if (s->name() == screenName)
            return true;
    return false;
}

void WindowHelper::minimizeWithoutActivation(QWindow *window) const
{
    if (!window)
        return;
#ifdef Q_OS_WIN
    // Qt notices the state change through WM_SIZE, as with the taskbar button.
    ShowWindow(reinterpret_cast<HWND>(window->winId()), SW_SHOWMINNOACTIVE);
#else
    window->showMinimized();
#endif
}

void WindowHelper::restoreToForeground(QWindow *window) const
{
    if (!window)
        return;
#ifdef Q_OS_WIN
    // The window was minimized with raw ShowWindow, so restore it the same way.
    // Windows may refuse SetForegroundWindow to a background process; joining
    // the input queue of the current foreground thread lifts that lock.
    const HWND hwnd = reinterpret_cast<HWND>(window->winId());
    if (IsIconic(hwnd))
        ShowWindow(hwnd, SW_RESTORE);
    const HWND foreground = GetForegroundWindow();
    if (foreground == hwnd)
        return;
    const DWORD foregroundThread = foreground ? GetWindowThreadProcessId(foreground, nullptr) : 0;
    const DWORD ownThread = GetCurrentThreadId();
    const bool attached = foregroundThread && foregroundThread != ownThread
                          && AttachThreadInput(ownThread, foregroundThread, TRUE);
    BringWindowToTop(hwnd);
    SetForegroundWindow(hwnd);
    if (attached)
        AttachThreadInput(ownThread, foregroundThread, FALSE);
#else
    window->showNormal();
    window->raise();
    window->requestActivate();
#endif
}

QString WindowHelper::keyName(int key, int modifiers) const
{
    switch (key) {
    case Qt::Key_Control: case Qt::Key_Shift: case Qt::Key_Alt: case Qt::Key_Meta:
    case Qt::Key_AltGr: case Qt::Key_unknown: case 0:
        return {};
    default:
        break;
    }
    // Keypad is not a modifier anyone teaches a remote; it would only add noise.
    const auto mods = Qt::KeyboardModifiers(modifiers) & ~Qt::KeypadModifier;
    const QString name = QKeySequence(QKeyCombination(mods, Qt::Key(key))).toString(QKeySequence::NativeText);
    return name.isEmpty() ? QStringLiteral("0x%1").arg(key, 0, 16) : name;
}

bool WindowHelper::isPlayKey(int key, int modifiers) const
{
    switch (key) {
    case Qt::Key_MediaPlay: case Qt::Key_MediaTogglePlayPause: case Qt::Key_Play:
        return true;
    case Qt::Key_P:
        return (Qt::KeyboardModifiers(modifiers) & ~Qt::KeypadModifier) == Qt::ControlModifier;
    default:
        return false;
    }
}
