// VITCPSocket2: looking up the server and opening the connection.
#include "vitcpsocket2.h"

extern "C" {
int printf(const char *format, ...);
void *memset(void *to, int value, __SIZE_TYPE__ size);
int sceInetName2Address(void *net, void *buffer, int flags, sceInetAddress *address, const char *name, int timeout, int retry);
int sceInetCreate(void *net, void *buffer, sceInetParam *parameters);
int sceInetOpen(void *net, void *buffer, int id, int timeout);
}

int VITCPSocket2::Open()
{
    sceInetParam parameters;
    printf("Socket open\n");
    memset(&parameters, 0, sizeof(parameters));
    parameters.type = 1;
    parameters.localPort = -1;
    printf("Socket open 2\n");
    if (hasAddress) {
        parameters.remoteAddress = address;
    } else {
        if (sceInetName2Address(net, buffer, 0, &parameters.remoteAddress, server, 5000, 1) != 0) {
            printf("DNS lookup failed\n");
            return -2;
        }
    }
    printf("Socket open 3\n");
    parameters.remotePort = port;
    id = sceInetCreate(net, buffer, &parameters);
    printf("Socket open 4\n");
    int result = sceInetOpen(net, buffer, id, 1);
    if (result != 0 && result != -500) {
        printf("sceInetOpen failed\n");
        return -3;
    }
    printf("Socket opened succesfully\n");
    printf("Socket open 6\n");
    connected = 1;
    return 0;
}
