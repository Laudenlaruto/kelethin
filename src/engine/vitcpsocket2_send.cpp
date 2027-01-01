// VITCPSocket2: Send.
#define VITCPSOCKET2_CANREAD
#include "vitcpsocket2.h"

extern "C" {
int printf(const char *format, ...);
int sceInetSend(void *client, void *context, int id, const char *data, int size, int *flags, int timeout);
}

// Twice the same test, as in retail (0x101e1f0, 0x101e1f8).
int VITCPSocket2::Send(const char *data, int size, int *flags, int timeout)
{
    if (id == -1)
        return -1;
    if (!CanRead())
        return -1;
    printf("In send\n");
    int result = sceInetSend(net, buffer, id, data, size, flags, timeout);
    printf("!!Send returned %i\n", result);
    return result;
}
