// srs/VIUDPSocket.

extern "C" int sceInetAddress2String(void *client, void *context, char *buffer, int size, void *address);
extern "C" int printf(const char *format, ...);

#include "viudpsocket.h"

int VIUDPSocket::GetStringAddress(VIInetAddress *address, char *buffer)
{
    int result = sceInetAddress2String(client, context, buffer, 0x20, address);
    printf("My address: %s\n", buffer);
    return result;
}
