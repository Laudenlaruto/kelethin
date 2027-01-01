// srs/VIWndSplash.
#include "viwndsplash.h"

void VIWndSplash::RestartConnect()
{
    connect.EndConnect();
    connect.SetVisible(false);
    message.SetVisible(false);
    options.SetVisible(false);
}
