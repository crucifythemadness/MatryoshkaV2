#include "mediainforeader.h"

#include "languages.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QLibrary>
#include <QMutex>

namespace MediaInfoReader {

namespace {

// C API of MediaInfoLib (MediaInfoDLL.h); enums are plain ints.
enum StreamKind { StreamGeneral = 0, StreamVideo = 1, StreamAudio = 2, StreamText = 3 };
constexpr int kInfoText = 1;
constexpr int kInfoName = 0;

using FnNew = void *(*)();
using FnDelete = void (*)(void *);
using FnOpen = size_t (*)(void *, const wchar_t *);
using FnClose = void (*)(void *);
using FnGet = const wchar_t *(*)(void *, int, size_t, const wchar_t *, int, int);
using FnOption = const wchar_t *(*)(void *, const wchar_t *, const wchar_t *);
using FnCount = size_t (*)(void *, int, size_t);

struct Api
{
    QLibrary library;
    FnNew create = nullptr;
    FnDelete destroy = nullptr;
    FnOpen open = nullptr;
    FnClose close = nullptr;
    FnGet get = nullptr;
    FnOption option = nullptr;
    FnCount count = nullptr;
    QString version;
    bool ok = false;
    bool attempted = false;       // a failed search is not repeated per file
    QString attemptedConfig;
};

Api &api()
{
    static Api instance;
    return instance;
}

QMutex &loadMutex()
{
    static QMutex mutex;
    return mutex;
}

bool resolveAll(Api &a)
{
    a.create = reinterpret_cast<FnNew>(a.library.resolve("MediaInfo_New"));
    a.destroy = reinterpret_cast<FnDelete>(a.library.resolve("MediaInfo_Delete"));
    a.open = reinterpret_cast<FnOpen>(a.library.resolve("MediaInfo_Open"));
    a.close = reinterpret_cast<FnClose>(a.library.resolve("MediaInfo_Close"));
    a.get = reinterpret_cast<FnGet>(a.library.resolve("MediaInfo_Get"));
    a.option = reinterpret_cast<FnOption>(a.library.resolve("MediaInfo_Option"));
    a.count = reinterpret_cast<FnCount>(a.library.resolve("MediaInfo_Count_Get"));
    return a.create && a.destroy && a.open && a.close && a.get && a.option && a.count;
}

bool tryLoad(Api &a, const QString &path)
{
    a.library.setFileName(path);
    if (!a.library.load())
        return false;
    if (!resolveAll(a)) {
        a.library.unload();
        return false;
    }
    a.version = QString::fromWCharArray(a.option(nullptr, L"Info_Version", L""));
    return true;
}

// Thin RAII wrapper around one MediaInfo handle.
class Handle
{
public:
    explicit Handle(const Api &a) : m_api(a), m_h(a.create()) {}
    ~Handle()
    {
        if (m_h) {
            m_api.close(m_h);
            m_api.destroy(m_h);
        }
    }
    Handle(const Handle &) = delete;
    Handle &operator=(const Handle &) = delete;

    bool open(const QString &path) { return m_h && m_api.open(m_h, QDir::toNativeSeparators(path).toStdWString().c_str()) != 0; }
    void option(const wchar_t *name, const QString &value) { m_api.option(m_h, name, value.toStdWString().c_str()); }
    int count(StreamKind kind) const { return int(m_api.count(m_h, kind, size_t(-1))); }
    QString get(StreamKind kind, int index, const wchar_t *param) const
    {
        return QString::fromWCharArray(m_api.get(m_h, kind, size_t(index), param, kInfoText, kInfoName)).trimmed();
    }
    qint64 getInt(StreamKind kind, int index, const wchar_t *param) const
    {
        return qint64(get(kind, index, param).section(QLatin1Char(' '), 0, 0).toDouble());
    }
    bool getYes(StreamKind kind, int index, const wchar_t *param) const
    {
        return get(kind, index, param).compare(QLatin1String("Yes"), Qt::CaseInsensitive) == 0;
    }

private:
    const Api &m_api;
    void *m_h;
};

QString parseSpeedValue(ParseSpeed speed)
{
    switch (speed) {
    case ParseSpeed::Fast: return QStringLiteral("0.0");
    case ParseSpeed::Thorough: return QStringLiteral("1.0");
    case ParseSpeed::Normal: break;
    }
    return QStringLiteral("0.5");
}

VideoInfo readVideo(const Handle &h)
{
    VideoInfo v;
    if (h.count(StreamVideo) == 0)
        return v;
    v.width = int(h.getInt(StreamVideo, 0, L"Width"));
    v.height = int(h.getInt(StreamVideo, 0, L"Height"));
    v.format = h.get(StreamVideo, 0, L"Format");
    v.profile = h.get(StreamVideo, 0, L"Format_Profile");
    v.hdrFormat = h.get(StreamVideo, 0, L"HDR_Format");
    v.scanType = h.get(StreamVideo, 0, L"ScanType");
    v.bitDepth = int(h.getInt(StreamVideo, 0, L"BitDepth"));
    v.frameRate = h.get(StreamVideo, 0, L"FrameRate").toDouble();
    v.displayAspect = h.get(StreamVideo, 0, L"DisplayAspectRatio").toDouble();
    v.bitRate = h.getInt(StreamVideo, 0, L"BitRate");
    return v;
}

QList<AudioTrack> readAudio(const Handle &h, bool withTitles)
{
    QList<AudioTrack> tracks;
    const int n = h.count(StreamAudio);
    for (int i = 0; i < n; ++i) {
        AudioTrack a;
        a.language = Languages::normalize(h.get(StreamAudio, i, L"Language"));
        a.format = h.get(StreamAudio, i, L"Format_Commercial_IfAny");
        if (a.format.isEmpty())
            a.format = h.get(StreamAudio, i, L"Format");
        a.title = withTitles ? h.get(StreamAudio, i, L"Title") : QString();
        a.channels = int(h.getInt(StreamAudio, i, L"Channel(s)"));
        a.bitRate = h.getInt(StreamAudio, i, L"BitRate");
        a.isDefault = h.getYes(StreamAudio, i, L"Default");
        a.forced = h.getYes(StreamAudio, i, L"Forced");
        tracks.append(a);
    }
    return tracks;
}

QList<SubtitleTrack> readSubtitles(const Handle &h, bool withTitles)
{
    QList<SubtitleTrack> tracks;
    const int n = h.count(StreamText);
    for (int i = 0; i < n; ++i) {
        SubtitleTrack s;
        s.language = Languages::normalize(h.get(StreamText, i, L"Language"));
        s.format = h.get(StreamText, i, L"Format");
        s.title = withTitles ? h.get(StreamText, i, L"Title") : QString();
        s.isDefault = h.getYes(StreamText, i, L"Default");
        s.forced = h.getYes(StreamText, i, L"Forced");
        tracks.append(s);
    }
    return tracks;
}

} // namespace

QStringList candidatePaths(const QString &configuredPath)
{
    QStringList paths;
    const QString appDir = QCoreApplication::applicationDirPath();
#ifdef Q_OS_WIN
    paths << appDir + QStringLiteral("/MediaInfo.dll");
    if (!configuredPath.isEmpty())
        paths << configuredPath;
    paths << QStringLiteral("C:/Program Files/MPC-HC/mediainfo.dll")
          << QStringLiteral("C:/Program Files (x86)/MPC-HC/mediainfo.dll");
#else
    // The Linux package keeps the binary in bin/ and the libraries in lib/.
    paths << appDir + QStringLiteral("/../lib/libmediainfo.so.0")
          << appDir + QStringLiteral("/lib/libmediainfo.so.0")
          << appDir + QStringLiteral("/libmediainfo.so.0");
    if (!configuredPath.isEmpty())
        paths << configuredPath;
    paths << QStringLiteral("libmediainfo.so.0") << QStringLiteral("libmediainfo.so");
#endif
    return paths;
}

bool load(const QString &configuredPath)
{
    QMutexLocker lock(&loadMutex());
    Api &a = api();
    if (a.ok)
        return true;
    if (a.attempted && (configuredPath.isEmpty() || configuredPath == a.attemptedConfig))
        return false;
    a.attempted = true;
    a.attemptedConfig = configuredPath;
    for (const QString &path : candidatePaths(configuredPath)) {
        if (path.contains(QLatin1Char('/')) && !QFileInfo::exists(path))
            continue;
        if (tryLoad(a, path)) {
            a.ok = true;
            return true;
        }
    }
    return false;
}

bool isAvailable()
{
    return load();
}

QString version()
{
    return isAvailable() ? api().version : QString();
}

QString loadedFrom()
{
    return isAvailable() ? QDir::toNativeSeparators(api().library.fileName()) : QString();
}

std::optional<MediaFile> read(const QString &absolutePath, const Options &options)
{
    if (!isAvailable())
        return std::nullopt;
    Handle h(api());
    h.option(L"ParseSpeed", parseSpeedValue(options.parseSpeed));
    if (!h.open(absolutePath))
        return std::nullopt;

    MediaFile f;
    f.durationMs = h.getInt(StreamGeneral, 0, L"Duration");
    f.overallBitRate = h.getInt(StreamGeneral, 0, L"OverallBitRate");
    f.video = readVideo(h);
    f.audio = readAudio(h, options.readTrackTitles);
    f.subtitles = readSubtitles(h, options.readTrackTitles);
    f.hasMediaInfo = true;
    return f;
}

QString parseSpeedName(ParseSpeed speed)
{
    switch (speed) {
    case ParseSpeed::Fast: return QStringLiteral("fast");
    case ParseSpeed::Thorough: return QStringLiteral("thorough");
    case ParseSpeed::Normal: break;
    }
    return QStringLiteral("normal");
}

ParseSpeed parseSpeedFromName(const QString &name)
{
    if (name == QLatin1String("fast"))
        return ParseSpeed::Fast;
    if (name == QLatin1String("thorough"))
        return ParseSpeed::Thorough;
    return ParseSpeed::Normal;
}

} // namespace MediaInfoReader
