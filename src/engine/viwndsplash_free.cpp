// VIWndSplash: Free.
#include "viwndsplash.h"

void VIWndSplash::Free()
{
    RemoveChild(&options);
    options.Free();
    RemoveChild(&message);
    message.Free();
    RemoveChild(&connect);
    connect.Free();
}
