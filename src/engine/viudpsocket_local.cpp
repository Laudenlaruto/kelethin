// VIUDPSocket::GetLocalAddress.

extern "C" void *memset(void *s, int c, __SIZE_TYPE__ n);

#include "viudpsocket.h"

extern "C" int sceLibnetWaitGetAddress(void *client, void *context, int *ids, int count, VIInetAddress *address, int flags);

int VIUDPSocket::GetLocalAddress(VIInetAddress *address)
{
    int ids[4];

    memset(address, 0, sizeof(VIInetAddress));
    int result = sceLibnetWaitGetAddress(client, context, ids, 1, address, 2);
    if (result == 0) {
        address->known = 1;
    }
    return result;
}
