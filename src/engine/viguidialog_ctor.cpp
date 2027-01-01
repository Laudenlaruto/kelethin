// VIGUIDialog constructor.
#include "viguidialog.h"

extern "C" void *memset(void *s, int c, __SIZE_TYPE__ n);

VIGUIDialog::VIGUIDialog()
{
    memset(action, 0, sizeof(action));
    waiting = 0;
    ticks = 0;
}
