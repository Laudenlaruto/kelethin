// VIWndLegal::OnDrawSelf.
#include "viwndlegal.h"
#include "vitimer.h"

// Retail's frame is 0x30 (0x010BF8A8) and nothing touches sp+0 to sp+31: a local that is not used. Only its size is known, not its type.
void VIWndLegal::OnDrawSelf()
{
    unsigned short text[16];
    VITimer::GetTime();
    SetFocus(0, true);
}
