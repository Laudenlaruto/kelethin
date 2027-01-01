// srs/VINetworkStatus: starting the network library and asking for an interface that is up.
#include "vinetworkstatus.h"

extern "C" {
int printf(const char *format, ...);
void free(void *p);
void *__wrap_memalign(unsigned int alignment, unsigned int size);
int sceLibnetInitialize(void *net, int size, int stack, int priority);
int sceInetGetInterfaceList(void *net, void *buffer, int *interfaces, int count);
int sceInetCtlGetState(void *net, void *buffer, int interface, int *state);
}

int VINetworkStatus::Initialize()
{
    printf("aa\n");
    if (sceLibnetInitialize(net, 2048, 8192, 32) != 0)
        return -1;
    if (buffer)
        free(buffer);
    buffer = (char *)__wrap_memalign(64, 2048);
    printf("bb\n");
    if (!buffer)
        return -1;
    printf("cc\n");
    interfaceCount = sceInetGetInterfaceList(net, buffer, interfaces, 10);
    printf("dd\n");
    if (interfaceCount < 0) {
        interfaceCount = 0;
        return -1;
    }
    return 0;
}

// 0: up, 1: none is up, 2: not started.
int VINetworkStatus::CheckNetwork()
{
    if (!buffer)
        return 2;
    for (int i = 0; i < interfaceCount; i++) {
        int state;
        printf("whob?\n");
        state = 0;
        if (sceInetCtlGetState(net, buffer, interfaces[i], &state) == 0 && state == 3)
            return 0;
    }
    return 1;
}
