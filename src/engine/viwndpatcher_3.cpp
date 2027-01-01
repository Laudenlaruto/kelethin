// srs/VIWndPatcher.
#include "viwndpatcher.h"

void VIWndPatcher::Free()
{
    RemoveChild(&readMessage);
    RemoveChild(&message);
    message.Free();
}
