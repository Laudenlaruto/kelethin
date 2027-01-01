// VIUDPSocket::GetInetAddress.
#include "viudpsocket.h"
#include "sceinet.h"

extern "C" void *memset(void *s, int c, __SIZE_TYPE__ n);
extern "C" int sceInetName2Address(void *client, void *context, int flags, sceInetAddress *address, const char *name, int timeout, int retries);

int VIUDPSocket::GetInetAddress(VIInetAddress *address, const char *name, int timeout)
{
    memset(address, 0, sizeof(*address));
    int result = sceInetName2Address(client, context, 0, &address->address, name, timeout, 1);
    if (!result)
        address->known = 1;
    return result;
}
