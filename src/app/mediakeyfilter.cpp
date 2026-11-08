#include "mediakeyfilter.h"

#ifdef Q_OS_WIN
#include <QGuiApplication>
#include <QKeyEvent>
#include <QWindow>

#include <windows.h>

namespace {
Qt::Key keyForAppCommand(int command)
{
    switch (command) {
    case APPCOMMAND_MEDIA_PLAY: return Qt::Key_MediaPlay;
    case APPCOMMAND_MEDIA_PAUSE: return Qt::Key_MediaPause;
    case APPCOMMAND_MEDIA_PLAY_PAUSE: return Qt::Key_MediaTogglePlayPause;
    case APPCOMMAND_MEDIA_STOP: return Qt::Key_MediaStop;
    default: return Qt::Key_unknown;   // volume etc. stay with Windows
    }
}
} // namespace

bool MediaKeyFilter::nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result)
{
    if (eventType != "windows_generic_MSG")
        return false;
    const MSG *msg = static_cast<const MSG *>(message);
    if (msg->message != WM_APPCOMMAND || GET_DEVICE_LPARAM(msg->lParam) == FAPPCOMMAND_MOUSE)
        return false;
    const Qt::Key key = keyForAppCommand(GET_APPCOMMAND_LPARAM(msg->lParam));
    QWindow *window = QGuiApplication::focusWindow();
    if (key == Qt::Key_unknown || !window)
        return false;

    QKeyEvent press(QEvent::KeyPress, key, Qt::NoModifier);
    QCoreApplication::sendEvent(window, &press);
    QKeyEvent release(QEvent::KeyRelease, key, Qt::NoModifier);
    QCoreApplication::sendEvent(window, &release);
    if (!press.isAccepted())
        return false;
    // Handled: Windows must not pass it on as well. A posted message comes
    // through the event dispatcher, which has no result to fill.
    if (result)
        *result = TRUE;
    return true;
}
#else
bool MediaKeyFilter::nativeEventFilter(const QByteArray &, void *, qintptr *)
{
    return false;
}
#endif
