#pragma once

#include <QString>

// Detects whether an external player shows a window, so MatryoshkaV2 can step
// aside (minimize) exactly when the player is visible instead of after a
// guessed delay. Used for MPC-HC; mpv reports its window via IPC instead
// (MpvIpcWatcher), which also works on Wayland.
namespace PlayerWindow {

// true if a visible, normal top-level window belongs to a process whose
// executable file name is `exeFileName` (case-insensitive, e.g. "mpc-hc64.exe").
// Matching by name (not PID) also finds an already running player instance
// that took over the file. Always false where windows cannot be enumerated.
bool isVisible(const QString &exeFileName);

// Like isVisible(), but a minimized window counts too: the player is still open.
bool exists(const QString &exeFileName);

// Brings that window to the foreground (restoring it if it minimized itself).
// Called right after MatryoshkaV2 minimized, while it may still hand over the
// foreground. Returns false if no such window was found.
bool activate(const QString &exeFileName);

} // namespace PlayerWindow
