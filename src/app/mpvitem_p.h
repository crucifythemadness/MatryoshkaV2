#pragma once

// Internals shared by mpvitem.cpp and mpvitem_events.cpp.
#include "libmpv.h"

#include <QObject>

// Receives mpv's callbacks (any thread) as queued signals on the GUI thread.
class MpvNotifier : public QObject
{
    Q_OBJECT
signals:
    void eventsPending();   // mpv_set_wakeup_callback
    void frameReady();      // mpv_render_context_set_update_callback
    void renderReady();     // the render context exists: video output can start
};

// One mpv instance. Owned jointly by the item (GUI thread) and its renderer
// (render thread): the renderer frees the render context first, the last
// owner then destroys mpv.
struct MpvHandle
{
    const LibMpv::Api *api = nullptr;
    mpv_handle *mpv = nullptr;
    MpvNotifier *notifier = nullptr;   // GUI thread object, freed with deleteLater()

    MpvHandle(const LibMpv::Api *a, mpv_handle *m);
    ~MpvHandle();
    MpvHandle(const MpvHandle &) = delete;
    MpvHandle &operator=(const MpvHandle &) = delete;
};

// Property ids for mpv_observe_property (reply_userdata).
enum MpvProperty : quint64 {
    PropTimePos = 1,
    PropDuration,
    PropPause,
    PropEofReached,
    PropTrackList,
    PropVolume,
    PropMute,
    PropAudioOutFormat,
};
