#pragma once

#include <QString>
#include <QStringList>

#include <mpv/client.h>
#include <mpv/render.h>

// libmpv, loaded at run time (like MediaInfoLib): the integrated player is
// optional and MatryoshkaV2 must start without the library. The function types
// come from the vendored headers (third_party/mpv/include); nothing is linked.
namespace LibMpv {

struct Api
{
    decltype(&mpv_client_api_version) clientApiVersion = nullptr;
    decltype(&mpv_create) create = nullptr;
    decltype(&mpv_initialize) initialize = nullptr;
    decltype(&mpv_terminate_destroy) terminateDestroy = nullptr;
    decltype(&mpv_set_option_string) setOptionString = nullptr;
    decltype(&mpv_command) command = nullptr;
    decltype(&mpv_command_async) commandAsync = nullptr;
    decltype(&mpv_set_property) setProperty = nullptr;
    decltype(&mpv_set_property_async) setPropertyAsync = nullptr;
    decltype(&mpv_get_property) getProperty = nullptr;
    decltype(&mpv_observe_property) observeProperty = nullptr;
    decltype(&mpv_wait_event) waitEvent = nullptr;
    decltype(&mpv_set_wakeup_callback) setWakeupCallback = nullptr;
    decltype(&mpv_free) free = nullptr;
    decltype(&mpv_free_node_contents) freeNodeContents = nullptr;
    decltype(&mpv_error_string) errorString = nullptr;
    decltype(&mpv_render_context_create) renderCreate = nullptr;
    decltype(&mpv_render_context_free) renderFree = nullptr;
    decltype(&mpv_render_context_render) renderRender = nullptr;
    decltype(&mpv_render_context_set_update_callback) renderSetUpdateCallback = nullptr;
    decltype(&mpv_render_context_update) renderUpdate = nullptr;
    decltype(&mpv_render_context_report_swap) renderReportSwap = nullptr;
};

// The places searched, in order: next to the executable (and lib/ in the Linux
// bundle), then the system's library path.
QStringList candidatePaths();

// Loads the library once (thread-safe). nullptr if it is missing, cannot be
// loaded or is too old (client API major version 2 is required).
const Api *api();

bool isAvailable();
QString loadedFrom();
// "client API 2.6", empty if not loaded.
QString versionText();

struct AudioDevice
{
    QString name;          // mpv's --audio-device value, e.g. "wasapi/{…}"
    QString description;   // e.g. "Lautsprecher (NVIDIA High Definition Audio)"
};

// The audio outputs mpv can use ("auto" left out). Starts a short-lived mpv
// instance, so call it from a worker thread. Empty without libmpv.
QList<AudioDevice> audioDevices();

// For tests: loads from an explicit list of candidates instead of the default
// ones and reports why it failed. Does not touch the shared instance.
bool tryLoad(const QStringList &paths, QString *error);

} // namespace LibMpv
