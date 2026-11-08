#include "pointerhider.h"

#include <QCursor>
#include <QGuiApplication>
#include <QMouseEvent>
#include <QWindow>

namespace {
constexpr int kIdleMs = 3000;
}

PointerHider::PointerHider(QObject *parent)
    : QObject(parent)
{
    m_idle.setSingleShot(true);
    m_idle.setInterval(kIdleMs);
    connect(&m_idle, &QTimer::timeout, this, &PointerHider::hide);
    // Back in the foreground (e.g. after playback): count from zero again.
    // In the background the pointer belongs to the player or the desktop.
    connect(qApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        if (state == Qt::ApplicationActive) m_idle.start();
        else { m_idle.stop(); show(); }
    });
    m_lastPos = QCursor::pos();
    m_idle.start();
}

bool PointerHider::eventFilter(QObject *watched, QEvent *event)
{
    // Every input event passes the window first; looking only there sees each once.
    if (!watched->isWindowType())
        return false;
    switch (event->type()) {
    case QEvent::MouseMove: {
        // Windows also sends a move when the window under a resting pointer
        // changes; only a real change of position counts.
        const QPoint pos = static_cast<QMouseEvent *>(event)->globalPosition().toPoint();
        if (pos == m_lastPos) break;
        m_lastPos = pos;
        show();
        m_idle.start();
        break;
    }
    case QEvent::MouseButtonPress: case QEvent::Wheel:
        show();
        m_idle.start();
        break;
    case QEvent::KeyPress:
        m_idle.stop();
        hide();
        break;
    default:
        break;
    }
    return false;
}

void PointerHider::hide()
{
    // Not while a native dialog (folder picker) is in front: it is no Qt window.
    if (m_hidden || !QGuiApplication::focusWindow())
        return;
    m_hidden = true;
    m_lastPos = QCursor::pos();
    QGuiApplication::setOverrideCursor(Qt::BlankCursor);
    // A Leave makes Qt Quick drop all hover states and forget the pointer
    // position, so nothing gets hovered again until the mouse really moves.
    for (QWindow *window : QGuiApplication::topLevelWindows()) {
        QEvent leave(QEvent::Leave);
        QCoreApplication::sendEvent(window, &leave);
    }
}

void PointerHider::show()
{
    if (!m_hidden)
        return;
    m_hidden = false;
    QGuiApplication::restoreOverrideCursor();
}
