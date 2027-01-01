// srs/VIWndMcErr.
#include "viwndmcerr.h"

extern "C" int scePrintf(const char *format, ...);

void VIWndMcErr::Free()
{
    scePrintf("VIWndMcErr::Free()\n");
}

int VIIsMcSameSession()
{
    scePrintf("VIIsMcSameSessionId()\n");
    return 1;
}
