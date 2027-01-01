// VITCPSocket2 constructor and destructor.
#include "vitcpsocket2.h"

extern "C" int printf(const char *, ...);
extern "C" void *__wrap_memalign(int, int);
extern "C" void free(void *);
extern "C" void sceLibnetInitialize(void *, int, int, int);
extern "C" void sceLibnetTerminate(void *);

VITCPSocket2::VITCPSocket2(const char *newServer, int newPort)
{
    server = 0;
    port = -1;
    id = -1;
    connected = 0;
    printf("TCPSocket <%s:%i>\n");
    buffer = __wrap_memalign(0x40, 0x800);
    sceLibnetInitialize(net, 0x800, 0x2000, 0x20);
    SetServer(newServer);
    SetPort(newPort);
    hasAddress = 0;
}

VITCPSocket2::~VITCPSocket2()
{
    if (server) {
        free(server);
        server = 0;
    }
    if (buffer) {
        free(buffer);
        buffer = 0;
        sceLibnetTerminate(net);
    }
    port = -1;
    id = -1;
}

VITCPSocket2::VITCPSocket2(sceInetAddress newAddress, int newPort)
{
    address = newAddress;
    hasAddress = 1;
    connected = 0;
    port = -1;
    id = -1;
    server = 0;
    buffer = __wrap_memalign(0x40, 0x800);
    sceLibnetInitialize(net, 0x800, 0x2000, 0x20);
    SetPort(newPort);
}
