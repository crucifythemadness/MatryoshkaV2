#include "badgeclassifier.h"

namespace BadgeClassifier {

QString resolution(const VideoInfo &v)
{
    if (v.width <= 0 && v.height <= 0)
        return QString();
    if (v.width >= 3200 || v.height >= 1800)
        return QStringLiteral("4K");
    if (v.width >= 1800 || v.height >= 1000)
        return QStringLiteral("1080p");
    if (v.width >= 1200 || v.height >= 700)
        return QStringLiteral("720p");
    return QStringLiteral("SD");
}

QString codec(const VideoInfo &v)
{
    const QString f = v.format.trimmed();
    if (f.isEmpty())
        return QString();
    if (f.compare(QLatin1String("AVC"), Qt::CaseInsensitive) == 0)
        return QStringLiteral("H.264");
    if (f.compare(QLatin1String("HEVC"), Qt::CaseInsensitive) == 0)
        return QStringLiteral("HEVC");
    if (f.compare(QLatin1String("MPEG Video"), Qt::CaseInsensitive) == 0)
        return QStringLiteral("MPEG-2");
    if (f.startsWith(QLatin1String("VC-1"), Qt::CaseInsensitive))
        return QStringLiteral("VC-1");
    return f; // AV1, VP9, ... are already short
}

QString hdr(const VideoInfo &v)
{
    if (v.hdrFormat.isEmpty())
        return QString();
    if (v.hdrFormat.contains(QLatin1String("Dolby Vision"), Qt::CaseInsensitive))
        return QStringLiteral("DV");
    return QStringLiteral("HDR");
}

QString channelLayout(int channels)
{
    switch (channels) {
    case 0: return QString();
    case 1: return QStringLiteral("1.0");
    case 2: return QStringLiteral("2.0");
    case 6: return QStringLiteral("5.1");
    case 8: return QStringLiteral("7.1");
    default: return QStringLiteral("%1 ch").arg(channels);
    }
}

} // namespace BadgeClassifier
