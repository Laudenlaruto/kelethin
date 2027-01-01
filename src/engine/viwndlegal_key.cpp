// Key handling of srs/VIWndLegal: after five seconds, a press of the accept button cuts the
// remaining display time short.
#include "viwndlegal.h"
#include "vitimer.h"

void VIWndLegal::OnKeyDown(int key)
{
    if (key == 0x90) {
        if ((int)(VITimer::GetTime() - shownAt) > 5000)
            shownAt = VITimer::GetTime() - 7000;
    }
}
