#include "playerwindow.h"

#include <QFileInfo>

#include <windows.h>

namespace PlayerWindow {

namespace {

struct Search
{
    QString exeFileName;
    HWND hwnd = nullptr;
};

// Only real application windows count: visible, not owned (dialogs/tooltips),
// no tool windows and not tiny (hidden helper windows are often 0x0).
bool isCandidate(HWND hwnd)
{
    if (!IsWindowVisible(hwnd) || GetWindow(hwnd, GW_OWNER) != nullptr)
        return false;
    if (GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_TOOLWINDOW)
        return false;
    if (IsIconic(hwnd)) // minimized windows shrink to a small caption bar
        return true;
    RECT r;
    return GetWindowRect(hwnd, &r) && (r.right - r.left) >= 64 && (r.bottom - r.top) >= 64;
}

QString processFileName(HWND hwnd)
{
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process)
        return QString();
    wchar_t path[MAX_PATH + 1];
    DWORD size = MAX_PATH;
    const bool ok = QueryFullProcessImageNameW(process, 0, path, &size);
    CloseHandle(process);
    return ok ? QFileInfo(QString::fromWCharArray(path, int(size))).fileName() : QString();
}

BOOL CALLBACK visitWindow(HWND hwnd, LPARAM param)
{
    auto *search = reinterpret_cast<Search *>(param);
    if (isCandidate(hwnd)
        && processFileName(hwnd).compare(search->exeFileName, Qt::CaseInsensitive) == 0) {
        search->hwnd = hwnd;
        return FALSE; // stop enumerating
    }
    return TRUE;
}

HWND findWindow(const QString &exeFileName)
{
    if (exeFileName.isEmpty())
        return nullptr;
    Search search{exeFileName};
    EnumWindows(visitWindow, reinterpret_cast<LPARAM>(&search));
    return search.hwnd;
}

} // namespace

bool isVisible(const QString &exeFileName)
{
    HWND hwnd = findWindow(exeFileName);
    return hwnd && !IsIconic(hwnd);
}

bool exists(const QString &exeFileName)
{
    return findWindow(exeFileName) != nullptr;
}

bool activate(const QString &exeFileName)
{
    HWND hwnd = findWindow(exeFileName);
    if (!hwnd)
        return false;
    if (IsIconic(hwnd))
        ShowWindow(hwnd, SW_RESTORE);
    if (GetForegroundWindow() != hwnd)
        SetForegroundWindow(hwnd);
    return true;
}

} // namespace PlayerWindow
