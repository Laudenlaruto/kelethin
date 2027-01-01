// srs/VIWndLegal.
#include "../ptrint.h"
#include "viwndlegal.h"
#include "vitimer.h"

class VIWnd;

void VIWndLegal::OnMessage(VIWnd *sender, int message, ptrint param1, ptrint param2)
{
    if (message == 0x127 && param2 == (ptrint)this)
        shownAt = VITimer::GetTime();
}
