// Small window Free overrides.
#include "viwndconnect.h"
#include "viwnddnas.h"

void VIWndConnect::Free()
{
    RemoveChild(&message);
    message.Free();
}

void VIWndDnas::Free()
{
    RemoveChild(&message);
    message.Free();
}
