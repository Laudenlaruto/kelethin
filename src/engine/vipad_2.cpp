// srs/VIPad.
#include "vipad.h"

extern "C" int scePadPortClose(int port, int slot);

void VIPad::Close()
{
    if (open) {
        open = 0;
        scePadPortClose(port, slot);
    }
}
