// srs/VIUDPSocket.
#include "viudpsocket.h"

extern "C" void *__wrap_memalign(int align, int size);
extern "C" int sceLibnetInitialize(void *data, int a, int b, int c);

VIUDPSocket::VIUDPSocket(int p)
{
    port = p;
    id = -1;
    context = __wrap_memalign(0x40, 0x5000);
    sceLibnetInitialize(client, 0x800, 0x2000, 0x20);
}
