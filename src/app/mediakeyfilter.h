#pragma once

#include <QAbstractNativeEventFilter>

// Windows delivers some remote / keyboard media buttons not as key presses but
// as WM_APPCOMMAND only: separate Play and Pause buttons (a FLIRC receiver
// sends them for RC6 remotes), and Stop. Qt drops those, so QML never sees
// them. This filter turns them into ordinary key events (Qt::Key_MediaPlay,
// Key_MediaPause, ...) for the focused window. Commands nobody accepts go on to
// Windows unchanged. Does nothing on other platforms, where Qt maps the keys.
class MediaKeyFilter : public QAbstractNativeEventFilter
{
public:
    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override;
};
