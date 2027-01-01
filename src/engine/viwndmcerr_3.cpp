// srs/VIWndMcErr.
#include "viwndmcerr.h"

extern "C" int scePrintf(const char *format, ...);

int VIWndMcErr::Init()
{
    scePrintf("VIWndMcErr::Init()\n");
    answer = 0;
    return 0;
}
