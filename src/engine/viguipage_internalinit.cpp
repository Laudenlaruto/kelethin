// VIGUIPage::InternalInit.
#include "viguipage.h"

extern "C" void *memset(void *s, int c, __SIZE_TYPE__ n);

void VIGUIPage::InternalInit()
{
    memset(name, 0, 0x40);      // not `this`: on a PC the pointer to the virtual functions comes first
    renderer = 0;
    selector = 0;
    selectorX = -1;
    selectorY = -1;
    alpha = 1.0f;
    alphaStep = 0.03f;
}
