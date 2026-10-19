#pragma once

#include "mediafile.h"

#include <QString>

// Short labels shown as badges and used by the search ("4k", "hevc", "hdr").
namespace BadgeClassifier {

// "4K" | "1080p" | "720p" | "SD" | "" (no video info). Width-first, so a
// 1920x800 scope film is still 1080p.
QString resolution(const VideoInfo &video);

// "H.264" | "HEVC" | "AV1" | "VP9" | "MPEG-2" | "VC-1" | raw format | "".
QString codec(const VideoInfo &video);

// "DV" (Dolby Vision) | "HDR" (HDR10, HDR10+, HLG, ...) | "" (SDR).
QString hdr(const VideoInfo &video);

// "7.1", "5.1", "2.0", "1.0" or "" from a channel count.
QString channelLayout(int channels);

} // namespace BadgeClassifier
