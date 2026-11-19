// MpvItem: mpv's event queue (GUI thread) - properties, tracks, end of file.
#include "mpvitem.h"

#include "mpvitem_p.h"

#include <QVariantMap>

namespace {

QVariant nodeToVariant(const mpv_node &node)
{
    switch (node.format) {
    case MPV_FORMAT_STRING: return QString::fromUtf8(node.u.string);
    case MPV_FORMAT_FLAG: return bool(node.u.flag);
    case MPV_FORMAT_INT64: return qlonglong(node.u.int64);
    case MPV_FORMAT_DOUBLE: return node.u.double_;
    case MPV_FORMAT_NODE_ARRAY: {
        QVariantList list;
        for (int i = 0; i < node.u.list->num; ++i)
            list.append(nodeToVariant(node.u.list->values[i]));
        return list;
    }
    case MPV_FORMAT_NODE_MAP: {
        QVariantMap map;
        for (int i = 0; i < node.u.list->num; ++i)
            map.insert(QString::fromUtf8(node.u.list->keys[i]), nodeToVariant(node.u.list->values[i]));
        return map;
    }
    default: return {};
    }
}

// A chip label: "English · DTS-HD MA 5.1" / "Deutsch (forced)".
QVariantMap trackEntry(const QVariantMap &t)
{
    const QString lang = t.value("lang").toString();
    const QString title = t.value("title").toString();
    QString label = !title.isEmpty() ? title : !lang.isEmpty() ? lang.toUpper() : QStringLiteral("#%1").arg(t.value("id").toInt());
    if (!title.isEmpty() && !lang.isEmpty())
        label = lang.toUpper() + QStringLiteral(" · ") + title;
    if (t.value("forced").toBool())
        label += QStringLiteral(" (forced)");
    return {{"id", t.value("id").toInt()}, {"label", label}, {"lang", lang}, {"selected", t.value("selected").toBool()}};
}

} // namespace

void MpvItem::drainEvents()
{
    if (!m_handle)
        return;
    for (;;) {
        const mpv_event *ev = m_handle->api->waitEvent(m_handle->mpv, 0);
        if (ev->event_id == MPV_EVENT_NONE)
            break;
        switch (ev->event_id) {
        case MPV_EVENT_PROPERTY_CHANGE: handlePropertyChange(ev); break;
        case MPV_EVENT_END_FILE: handleEndFile(ev->data); break;
        default: break;
        }
    }
}

void MpvItem::handlePropertyChange(const void *eventData)
{
    const auto *ev = static_cast<const mpv_event *>(eventData);
    const auto *prop = static_cast<const mpv_event_property *>(ev->data);
    if (!prop->data)
        return;   // property unavailable (no file loaded yet)
    switch (ev->reply_userdata) {
    case PropTimePos:
        m_positionMs = *static_cast<double *>(prop->data) * 1000.0;
        emit positionChanged();
        break;
    case PropDuration:
        m_durationMs = *static_cast<double *>(prop->data) * 1000.0;
        emit durationChanged();
        break;
    case PropPause:
        m_paused = *static_cast<int *>(prop->data) != 0;
        emit pausedChanged();
        break;
    case PropEofReached:
        m_ended = *static_cast<int *>(prop->data) != 0;
        emit endedChanged();
        if (m_ended && m_active && !m_finishedSent) {
            m_finishedSent = true;
            emit finished(m_durationMs > 0 ? m_durationMs : m_positionMs, m_durationMs, true);
        }
        break;
    case PropTrackList:
        setTracks(nodeToVariant(*static_cast<mpv_node *>(prop->data)).toList());
        break;
    case PropVolume:
        m_volume = qRound(*static_cast<double *>(prop->data));
        emit volumeChanged();
        break;
    case PropMute:
        m_muted = *static_cast<int *>(prop->data) != 0;
        emit volumeChanged();
        break;
    default:
        break;
    }
}

void MpvItem::setTracks(const QVariantList &tracks)
{
    QVariantList audio, subs;
    for (const QVariant &v : tracks) {
        const QVariantMap t = v.toMap();
        const QString type = t.value("type").toString();
        if (type == QLatin1String("audio"))
            audio.append(trackEntry(t));
        else if (type == QLatin1String("sub"))
            subs.append(trackEntry(t));
    }
    m_audioTracks = audio;
    m_subtitleTracks = subs;
    emit tracksChanged();
}

void MpvItem::handleEndFile(const void *eventData)
{
    const auto *end = static_cast<const mpv_event_end_file *>(eventData);
    if (end->reason != MPV_END_FILE_REASON_ERROR)
        return;   // stop / eof are handled by stop() and eof-reached
    emit errorOccurred(tr("The file could not be played: %1")
                           .arg(QString::fromUtf8(m_handle->api->errorString(end->error))));
    if (m_active) {
        m_active = false;
        emit activeChanged();
    }
}
