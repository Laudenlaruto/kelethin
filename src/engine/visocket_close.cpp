// srs/VITCPSocket2 and srs/VIUDPSocket: opening the library's part and closing.
#include "vitcpsocket2.h"
#include "viudpsocket.h"

extern "C" {
void *memset(void *to, int value, __SIZE_TYPE__ size);
int printf(const char *format, ...);
void *__wrap_memalign(int align, int size);
int sceLibnetInitialize(void *net, int size, int heap, int priority);
int sceInetClose(void *net, void *buffer, int id, int flags);
int sceInetPoll(void *net, void *buffer, sceInetPollFd *polls, int count, int timeout);
}

VITCPSocket2::VITCPSocket2()
{
    server = 0;
    port = -1;
    id = -1;
    connected = 0;
    buffer = __wrap_memalign(64, 2048);
    sceLibnetInitialize(net, 2048, 8192, 32);
}

int VITCPSocket2::CheckPendingConnection()
{
    sceInetPollFd poll;
    memset(&poll, 0, sizeof(poll));
    poll.id = id;
    poll.events |= 4;
    if (sceInetPoll(net, buffer, &poll, 1, 0) > 0 && (poll.revents & 4))
        return 0;
    return 1;
}

int VITCPSocket2::Close()
{
    printf("Socket close\n");
    if (id == -1)
        return -1;
    int result = sceInetClose(net, buffer, id, 0);
    id = -1;
    connected = 0;
    return result;
}

int VIUDPSocket::Close()
{
    printf("Socket close\n");
    if (id == -1)
        return -1;
    int result = sceInetClose(client, context, id, 0);
    id = -1;
    return result;
}
