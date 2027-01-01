// Constructors of windows that embed UI windows.
#include "viwndsplash.h"
#include "viwndpatcher.h"
#include "viwnddnas.h"
#include "viwndeula.h"

VIWndEula::VIWndEula()
{
    text = 0;
}

VIWndSplash::VIWndSplash()
{
}

VIWndDnas::VIWndDnas()
{
}

VIWndPatcher::VIWndPatcher()
{
}

VIWndOptions::VIWndOptions()
{
    child = 0;
}

VIWndMessage::VIWndMessage()
{
}

VIWndReadMessage::VIWndReadMessage()
{
    unknown198 = 0;
    changed = 1;
}
