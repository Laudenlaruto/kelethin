// VIWnd default self draw: the memory card error window draws its own.
#include "viwndmcerr.h"

class VIWndMcErr;

extern VIWndMcErr sWndMcErr;

void VIWnd::OnDrawSelf()
{
    if (this == &sWndMcErr)
        return sWndMcErr.OnDrawSelf();
}
