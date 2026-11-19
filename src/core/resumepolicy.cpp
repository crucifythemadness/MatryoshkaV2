#include "resumepolicy.h"

namespace ResumePolicy {

qint64 positionToStore(qint64 positionMs, qint64 durationMs)
{
    if (positionMs < kMinPositionMs)
        return 0;
    if (durationMs > 0) {
        if (positionMs >= durationMs - kEndMarginMs || positionMs >= qint64(durationMs * kEndFraction))
            return 0;
    }
    return positionMs;
}

bool shouldOffer(qint64 resumeMs, qint64 durationMs)
{
    // The same rule as storing: a position saved with an unknown length is
    // still dropped once the length is known and it lies in the credits.
    return positionToStore(resumeMs, durationMs) > 0;
}

QString formatTime(qint64 ms)
{
    const qint64 total = qMax<qint64>(0, ms / 1000);
    const qint64 h = total / 3600, m = (total / 60) % 60, s = total % 60;
    const auto two = [](qint64 v) { return QString::number(v).rightJustified(2, QLatin1Char('0')); };
    return h > 0 ? QStringLiteral("%1:%2:%3").arg(h).arg(two(m), two(s))
                 : QStringLiteral("%1:%2").arg(m).arg(two(s));
}

} // namespace ResumePolicy
