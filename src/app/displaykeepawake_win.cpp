#include "displaykeepawake.h"

#include <windows.h>

// The execution state belongs to the calling thread; both calls come from
// the GUI thread (QML binding), so they pair up.
void DisplayKeepAwake::apply(bool on)
{
    SetThreadExecutionState(on ? ES_CONTINUOUS | ES_DISPLAY_REQUIRED | ES_SYSTEM_REQUIRED
                               : ES_CONTINUOUS);
}
