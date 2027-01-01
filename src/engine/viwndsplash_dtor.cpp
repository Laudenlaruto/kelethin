// Destructors of windows that embed UI windows.
#pragma implementation "viwndconnect.h"
#pragma implementation "viwndoptions.h"
#pragma implementation "viwndsplash.h"
#pragma implementation "viwndpatcher.h"
#pragma implementation "viwnddnas.h"
#pragma implementation "viwndeula.h"
#include "viwndsplash.h"
#include "viwndpatcher.h"
#include "viwnddnas.h"
#include "viwndeula.h"

VIWndSplash::~VIWndSplash()
{
}

VIWndDnas::~VIWndDnas()
{
}

VIWndConnect::~VIWndConnect()
{
    if (child) {
        RemoveChild(child);
        child = 0;
    }
}

VIWndOptions::~VIWndOptions()
{
    if (child) {
        RemoveChild(child);
        child = 0;
    }
}

VIWndPatcher::~VIWndPatcher()
{
}

VIWndEula::~VIWndEula()
{
    Free();
}
