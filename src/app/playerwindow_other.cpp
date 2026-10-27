#include "playerwindow.h"

// Other platforms: other programs' windows cannot be enumerated in general
// (Wayland forbids it). mpv is watched via its IPC channel instead; any other
// case falls back to PlayerController's timeout.
namespace PlayerWindow {

bool isVisible(const QString &)
{
    return false;
}

bool exists(const QString &)
{
    return false;
}

bool activate(const QString &)
{
    return false;
}

} // namespace PlayerWindow
