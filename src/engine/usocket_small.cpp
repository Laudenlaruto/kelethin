// srs/usocket: the small functions of the engine's sockets.
#include "drdptypes.h"
#include "viusocketmessage.h"

extern "C" {
void *malloc(__SIZE_TYPE__ size);
void free(void *p);
int memcmp(const void *a, const void *b, __SIZE_TYPE__ size);
int sceInetClose(void *net, void *buffer, int id, int flags);
}
void ipaddress_read(ipaddress_t *address, const void *data);
void VIFreeUSocketEx(usocket_t *socket);
int usocket_sendto_addr(usocket_t *socket, const ipaddress_t *address, const void *data, int size, int a, int b, int c);

extern char cd_0118E740[];
extern void *net_buf;
extern VIUSocketMessage *sMessagePool;
extern llist sFreeMessages;
extern llist sUsedMessages;

int usocket_is_valid(usocket_t *socket)
{
    return memcmp(socket->magic.text, "SOCKET", 4) == 0;
}

// The address stands in front of the data.
int usocket_sendto(usocket_t *socket, const void *data, int size, int a, int b, int c)
{
    ipaddress_t address;
    ipaddress_read(&address, data);
    return usocket_sendto_addr(socket, &address, (const char *)data + 6, size - 6, a, b, c);
}

void VIInitUSocketExApi()
{
    sMessagePool = (VIUSocketMessage *)malloc(16 * sizeof(VIUSocketMessage));
    ll_init(&sFreeMessages);
    ll_init(&sUsedMessages);
    for (int i = 0; i < 16; i++)
        ll_add_tail(&sFreeMessages, &sMessagePool[i]);
}
