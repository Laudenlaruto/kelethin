// Small accessors of srs/VIWnd.
#pragma implementation "viwnd.h"
#include "viwnd.h"

void VIWnd::SetAppPtr(void * a0)
{
    app = a0;
}

void *VIWnd::GetAppPtr()
{
    return app;
}
