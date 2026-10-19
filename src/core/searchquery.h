#pragma once

#include "libraryentry.h"

#include <QList>
#include <QString>

// Search text -> filter. All terms must match (AND). Recognised terms:
//   4k 2160p 1080p 720p sd            resolution
//   hevc h265 x265 / h264 avc x264 / av1 / vp9 / mpeg2      video codec
//   hdr dv                            HDR (dv = Dolby Vision only)
//   audio:de  sub:en                  track language (ISO code or name)
//   online offline dup                availability / duplicates
//   year:2023 or a bare 4-digit year
// Anything else (or "quoted text") is matched as a substring of the title,
// file/folder name and drive name.
class SearchQuery
{
public:
    explicit SearchQuery(const QString &text = QString());

    bool isEmpty() const { return m_terms.isEmpty(); }
    bool matches(const LibraryEntry &entry, bool online) const;

private:
    enum class Kind { Text, Resolution, Codec, Hdr, DolbyVision, Audio, Subtitle, Online, Offline, Duplicate, Year };
    struct Term
    {
        Kind kind;
        QString value;
        int year = 0;
    };

    static QStringList tokenize(const QString &text);
    static Term classify(const QString &token);
    bool termMatches(const Term &term, const LibraryEntry &entry, bool online) const;

    QList<Term> m_terms;
};
