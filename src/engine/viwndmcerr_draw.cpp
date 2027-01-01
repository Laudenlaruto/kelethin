// VIWndMcErr::OnDrawSelf.
#include "viwndmcerr.h"

extern "C" int scePrintf(const char *format, ...);

void VIWndMcErr::OnDrawSelf()
{
    if (mScreen == 10)
        mScreen = 15;
    if (mScreen == 11)
        mScreen = 50;
    scePrintf("VIWndMcErr :: OnDrawSelf(mScreen = %d)\n", mScreen);
    ProcessScreen(0, 0, 0);
}
