#pragma once

#include <QString>
#include <QtGlobal>

// When a stopped movie gets a resume position, and when Play offers it.
// Used by the integrated player and by the external mpv (IPC position).
namespace ResumePolicy {

constexpr qint64 kMinPositionMs = 60 * 1000;        // the first minute is not worth resuming
constexpr qint64 kEndMarginMs = 2 * 60 * 1000;      // closing credits count as "watched to the end"
constexpr double kEndFraction = 0.95;               // short clips: last 5 %

// Position to keep after the player stopped at `positionMs`; 0 = none (too
// early, or close enough to the end). `durationMs` <= 0 = unknown length.
qint64 positionToStore(qint64 positionMs, qint64 durationMs);

// true if Play should ask "Resume at … / Start over".
bool shouldOffer(qint64 resumeMs, qint64 durationMs);

// "1:12:05" / "12:05".
QString formatTime(qint64 ms);

} // namespace ResumePolicy
