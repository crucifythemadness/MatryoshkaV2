#include "displaykeepawake.h"

#include <windows.h>

// The execution state belongs to the calling thread; both calls come from
// the GUI thread (QML binding), so they pair up.
void DisplayKeepAwake::apply(bool on)
{
    SetThreadExecutionState(on ? ES_CONTINUOUS | ES_DISPLAY_REQUIRED | ES_SYSTEM_REQUIRED
                               : ES_CONTINUOUS);
}

// Windows sends the current state right after registering, then every change.
void DisplayKeepAwake::registerDisplayNotification()
{
    const HWND hwnd = reinterpret_cast<HWND>(m_window->winId());
    m_notification = RegisterPowerSettingNotification(hwnd, &GUID_CONSOLE_DISPLAY_STATE,
                                                      DEVICE_NOTIFY_WINDOW_HANDLE);
    if (!m_notification)
        qWarning("display: power notification not available (error %lu)", GetLastError());
}

void DisplayKeepAwake::unregisterDisplayNotification()
{
    if (m_notification)
        UnregisterPowerSettingNotification(static_cast<HPOWERNOTIFY>(m_notification));
    m_notification = nullptr;
}

bool DisplayKeepAwake::nativeEventFilter(const QByteArray &eventType, void *message, qintptr *)
{
    if (eventType != "windows_generic_MSG")
        return false;
    const MSG *msg = static_cast<const MSG *>(message);
    if (msg->message != WM_POWERBROADCAST || msg->wParam != PBT_POWERSETTINGCHANGE)
        return false;
    const auto *setting = reinterpret_cast<const POWERBROADCAST_SETTING *>(msg->lParam);
    if (setting && IsEqualGUID(setting->PowerSetting, GUID_CONSOLE_DISPLAY_STATE)
        && setting->DataLength >= sizeof(DWORD)) {
        // 0 = off, 1 = on, 2 = dimmed (still showing a picture).
        const DWORD state = *reinterpret_cast<const DWORD *>(setting->Data);
        qInfo("display: Windows reports state %lu", state);
        setDisplayOn(state != 0);
    }
    return false;   // Qt and others may want it too
}
