#pragma once

#include <QObject>
#include <QPoint>
#include <QTimer>

// Hides the mouse pointer while the user works with the keyboard or a remote:
// after 3 s without mouse movement, or at once on a key press. Hiding also
// clears every hover highlight, so a pointer resting over a poster (or a wall
// scrolling under it) does not mark anything while the remote is in charge.
// Real movement, a click or the wheel shows the pointer again. Installed on the
// application as an event filter (main.cpp); QML needs nothing.
class PointerHider : public QObject
{
    Q_OBJECT

public:
    explicit PointerHider(QObject *parent = nullptr);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void hide();
    void show();

    QTimer m_idle;
    QPoint m_lastPos;
    bool m_hidden = false;
};
