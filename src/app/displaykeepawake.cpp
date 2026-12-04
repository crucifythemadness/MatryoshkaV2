#include "displaykeepawake.h"

DisplayKeepAwake::DisplayKeepAwake(QObject *parent)
    : QObject(parent)
{
}

DisplayKeepAwake::~DisplayKeepAwake()
{
    // Quitting during playback must not leave the request behind.
    if (m_active)
        apply(false);
}

void DisplayKeepAwake::setActive(bool active)
{
    if (active == m_active)
        return;
    m_active = active;
    apply(active);
    emit activeChanged();
}
