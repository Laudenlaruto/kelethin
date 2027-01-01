// Small accessors of srs/VITCPSocket2.

#include "vitcpsocket2.h"

extern "C" int sceInetPoll(void *, void *, sceInetPollFd *, int, int);

extern "C" void free(void *);
extern "C" char *__wrap_strdup(const char *);
extern "C" int sceInetRecv(void *, void *, int, void *, int, int *, int);

void VITCPSocket2::SetPort(int a0)
{
    port = a0;
}

int VITCPSocket2::IsConnected()
{
    return connected;
}

int VITCPSocket2::CanWrite()
{
    return id != -1;
}

int VITCPSocket2::CanRead()
{
    return id != -1;
}

int VITCPSocket2::Poll(sceInetPollFd *a0, int a1, int a2)
{
    return sceInetPoll(net, buffer, a0, a1, a2);
}

void VITCPSocket2::SetServer(const char *a0)
{
    if (server) {
        free(server);
        server = 0;
    }
    if (a0)
        server = __wrap_strdup(a0);
}

int VITCPSocket2::Recv(char *a0, int a1, int *a2, int a3)
{
    if (id == -1)
        return -1;
    return sceInetRecv(net, buffer, id, a0, a1, a2, a3);
}
