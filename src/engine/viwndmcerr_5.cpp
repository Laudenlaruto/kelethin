// srs/VIWndMcErr.
#include "viwndmcerr.h"

extern "C" int scePrintf(const char *format, ...);

void VIWndMcErr::OnKeyDown(int key)
{
    scePrintf("VIWndMcErr::OnKeyDown(KeyCode = %d)\n", key);
    ProcessScreen(3, key, 0);
}

void VIWndMcErr::OnKeyUp(int key)
{
    scePrintf("VIWndMcErr::OnKeyUp(KeyCode = %d)\n", key);
    ProcessScreen(4, key, 0);
}
