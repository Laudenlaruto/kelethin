// srs/VIUDPSocket: opening, sending and receiving.
#include "viudpsocket.h"

extern "C" {
void *memset(void *p, int c, __SIZE_TYPE__ size);
int printf(const char *format, ...);
int sceInetCreate(void *client, void *context, sceInetParam *parameters);
int sceInetOpen(void *client, void *context, int id, int timeout);
int sceInetSendTo(void *client, void *context, int id, const char *data, int size, int *flags, sceInetAddress *address, int port, int timeout);
int sceInetName2Address(void *client, void *context, int id, sceInetAddress *address, const char *name, int timeout, int retries);
int memcmp(const void *a, const void *b, __SIZE_TYPE__ size);
int sceInetRecvFrom(void *client, void *context, int id, char *data, int size, int *flags, sceInetAddress *address, int *port, int timeout);
}

// Expanded in this file.
inline int VIUDPSocket::GetInetAddress(VIInetAddress *address, const char *name, int timeout)
{
    memset(address, 0, sizeof(*address));
    int result = sceInetName2Address(client, context, 0, &address->address, name, timeout, 1);
    if (!result)
        address->known = 1;
    return result;
}

int VIUDPSocket::Open()
{
    sceInetParam parameters;
    memset(&parameters, 0, sizeof(parameters));
    parameters.type = 0;
    parameters.localPort = port;
    id = sceInetCreate(client, context, &parameters);
    if (id < 0)
        return -3;
    int result = sceInetOpen(client, context, id, 1);
    if (result == 0 || result == -500)
        return 0;
    printf("sceInetOpen failed\n");
    return -3;
}

int VIUDPSocket::SendTo(VIInetAddress to, int port, const char *data, int size, int *flags, int timeout)
{
    if (id == -1)
        return -1;
    printf("VIUDPSocket::SendTo(%d.%d.%d.%d) port=%d\n", to.address.data[3], to.address.data[2], to.address.data[1], to.address.data[0], port);
    return sceInetSendTo(client, context, id, data, size, flags, &to.address, port, timeout);
}

int VIUDPSocket::RecvFrom(VIInetAddress *from, int *port, char *data, int size, int *flags, int timeout)
{
    if (id == -1)
        return -1;
    int result = sceInetRecvFrom(client, context, id, data, size, flags, &from->address, port, timeout);
    if (result > 0)
        printf("VIUDPSocket::RecvFrom(%d.%d.%d.%d) port=%d\n", from->address.data[3], from->address.data[2], from->address.data[1], from->address.data[0], *port);
    from->known = 1;
    return result;
}

// A machine behind the same router has our address: it is reached by its own one there.
// Retail returns nothing in these two, although VIRealmInterface prints the result of one.
int VIUDPSocket::SendTo(VIInetAddress to, int port, VIInetAddress own, const char *internal, int internalPort, const char *data, int size, int *flags, int timeout)
{
    if (*internal && memcmp(&to, &own, sizeof(sceInetAddress)) == 0) {
        GetInetAddress(&to, internal, 1000);
        SendTo(to, internalPort, data, size, flags, timeout);
        printf("Sending to internal IP\n");
    } else {
        printf("Sending to external IP\n");
        SendTo(to, port, data, size, flags, timeout);
    }
#ifdef FAYDARK_PC
    return 0;                   // the original returns nothing
#endif
}

int VIUDPSocket::SendTo(VIInetAddress to, int port, VIInetAddress own, VIInetAddress internal, int internalPort, const char *data, int size, int *flags, int timeout)
{
    if (memcmp(&to, &own, sizeof(sceInetAddress)) == 0) {
        SendTo(internal, internalPort, data, size, flags, timeout);
        printf("Sending to internal IP\n");
    } else {
        SendTo(to, port, data, size, flags, timeout);
        printf("Sending to external IP\n");
    }
#ifdef FAYDARK_PC
    return 0;                   // the original returns nothing
#endif
}
