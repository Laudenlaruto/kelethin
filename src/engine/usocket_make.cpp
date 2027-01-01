// srs/usocket: opening, sending and what the network answers.
#include "sceinet.h"
#include "drdptypes.h"

enum { USOCKET_TYPE_UDP, USOCKET_TYPE_ICMP, USOCKET_TYPE_TCP_CONNECT, USOCKET_TYPE_TCP_LISTEN };

extern "C" {
void *malloc(__SIZE_TYPE__ size);
void free(void *p);
int rand(void);
void *memset(void *to, int value, __SIZE_TYPE__ size);
void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);
int sceLibnetHtons(int port);
int sceInetCreate(void *net, void *buffer, sceInetParam *parameters);
int sceInetOpen(void *net, void *buffer, int id, int timeout);
int sceInetClose(void *net, void *buffer, int id, int timeout);
int sceInetControl(void *net, void *buffer, int id, int code, void *data, int size);
void _uassert(const char *expression, const char *file, int line);
}
void unet_startup();
void usocket_destroy(usocket_t *socket);
int usocket_create_socket(int *out, int type, ipaddress_t *local, const ipaddress_t *remote);
int VIUSocketSend(usocket_t *socket, const void *data, int size, int flags, sceInetAddress *address, int port);
int VIUSocketRecv(usocket_t *socket, void *data, int size, int *flags, sceInetAddress *address, int *port);
int uerror_remap_os_error_code(int error);
void uerror_get_net_error(int error);
void ipaddress_to_sceaddr(const ipaddress_t *address, sceInetAddress *to);
void sceaddr_to_ipaddress(const sceInetAddress *address, ipaddress_t *to);

extern char cd_0118E740[];
extern void *net_buf;
extern ipaddress_t forward;

int VIInitUSocketEx(usocket_t *socket);
void VIFreeUSocketEx(usocket_t *socket);

int usocket_create_socket(int *out, int type, ipaddress_t *local, const ipaddress_t *remote)
{
    sceInetParam parameters;
    int id = -1;
    int result = -1;
    memset(&parameters, 0, sizeof(parameters));
    switch (type) {
    case USOCKET_TYPE_ICMP:
        parameters.type = 3;
        break;
    case USOCKET_TYPE_UDP:
        parameters.type = 0;
        parameters.localPort = local->port;
        if (parameters.localPort == 0)
            parameters.localPort = -1;
        break;
    case USOCKET_TYPE_TCP_LISTEN:
        parameters.type = 1;
        parameters.localPort = local->port;
        if (parameters.localPort == 0)
            parameters.localPort = -1;
        break;
    case USOCKET_TYPE_TCP_CONNECT:
        parameters.type = 2;
        parameters.localPort = local->port;
        if (parameters.localPort == 0)
            parameters.localPort = -1;
        break;
    }
    result = sceInetCreate(cd_0118E740, net_buf, &parameters);
    if (result <= 0) {
        result = -1;
    } else {
        id = result;
        result = -1;
        if (sceInetOpen(cd_0118E740, net_buf, id, -1) == 0) {
            if (type == USOCKET_TYPE_UDP || type == USOCKET_TYPE_TCP_CONNECT || type == USOCKET_TYPE_TCP_LISTEN) {
                sceInetInfo info;
                if (sceInetControl(cd_0118E740, net_buf, id, 1, &info, sizeof(info)) != 1) {
                    result = -1;
                    goto done;
                }
                memcpy(local->ip, info.localAddress.data, sizeof(local->ip));
                local->port = info.localPort;
            }
            *out = id;
            id = -1;
            result = 0;
        }
    }
done:
    if (id != -1)
        sceInetClose(cd_0118E740, net_buf, id, -1);
    return result;
}

int usocket_create_internal(usocket_t **out, int type, int id)
{
    int result;
    usocket_t *socket = 0;
    if ((unsigned int)type >= 4) {
        result = -1;
        goto done;
    }
    socket = (usocket_t *)malloc(sizeof(usocket_t));
    if (!socket) {
        result = -2;
        goto done;
    }
    socket->magic = *(const magic_t *)"SOCKET";
    socket->type = type;
    socket->f9 = 0;
    socket->flags = 0;
    socket->id = id;
    result = VIInitUSocketEx(socket);
    if (result)
        goto done;
    *out = socket;
    socket = 0;
done:
    if (socket)
        usocket_destroy(socket);
    return result;
}

int usocket_create(usocket_t **out, int type, ipaddress_t *local, const ipaddress_t *remote)
{
    int id = -1;
    usocket_t *socket = 0;
    unet_startup();
    int result = usocket_create_socket(&id, type, local, remote);
    if (result == 0) {
        result = usocket_create_internal(&socket, type, id);
        if (result == 0) {
            id = -1;
            *out = socket;
            socket = 0;
        }
    }
    if (id != -1)
        sceInetClose(cd_0118E740, net_buf, id, -1);
    if (socket)
        usocket_destroy(socket);
    return result;
}

void usocket_destroy(usocket_t *socket)
{
    socket->magic = *(const magic_t *)"NULL";
    VIFreeUSocketEx(socket);
    if (socket->id != -1) {
        sceInetClose(cd_0118E740, net_buf, socket->id, -1);
        socket->id = -1;
    }
    free(socket);
}

// Never finished: it stops here, and what follows has no socket to take.
int usocket_accept(usocket_t *socket, usocket_t **out)
{
    int id = -1;
    usocket_t *accepted = 0;
    if (!(!"usocket_accept: not implemented"))
        _uassert("!\"usocket_accept: not implemented\"", "../drdp/usocket.cpp", 1116);
    int result = usocket_create_internal(&accepted, USOCKET_TYPE_TCP_LISTEN, id);
    if (result == 0) {
        id = -1;
        *out = accepted;
        accepted = 0;
    }
    if (id != -1)
        sceInetClose(cd_0118E740, net_buf, id, -1);
    if (accepted)
        usocket_destroy(accepted);
    if (result)
        socket->flags &= ~1;
    return result;
}

// Loses packets and holds them back, when a test asks for it: they go to the forwarder, with the address behind them.
void usocket_sendto_addr(usocket_t *socket, const ipaddress_t *address, const void *data, int size, int loss, int delay, int jitter)
{
    if ((int)(rand() * 100.0 / 2147483648.0) < loss)
        return;
    int latency = delay + (int)((float)jitter * rand() / 2147483648.0);
    if (latency != 0) {
        char *packet = (char *)data;
        unsigned short port = sceLibnetHtons(address->port);
        memcpy(packet, data, size);
        memcpy(packet + size, address->ip, 4);
        size += 4;
        memcpy(packet + size, &port, 2);
        size += 2;
        packet[size++] = (latency >> 5) < 256 ? (latency >> 5) : 255;
        packet[size++] = 0;
        address = &forward;
    }
    if (socket->type != USOCKET_TYPE_UDP)
        _uassert("usocket->type == USOCKET_TYPE_UDP", "../drdp/usocket.cpp", 553);
    sceInetAddress to;
    memset(&to, 0, sizeof(to));
    ipaddress_to_sceaddr(address, &to);
    int result = VIUSocketSend(socket, data, size < 1985 ? size : 1984, 0, &to, address->port);
    if (result != size) {
        uerror_get_net_error(result);
        socket->flags &= ~2;
    }
}

int usocket_recvfrom_addr_internal(usocket_t *socket, ipaddress_t *address, void *data, int size, int *received)
{
    int result;
    if (!(socket->type == USOCKET_TYPE_ICMP || socket->type == USOCKET_TYPE_UDP))
        _uassert("usocket->type == USOCKET_TYPE_ICMP || usocket->type == USOCKET_TYPE_UDP", "../drdp/usocket.cpp", 729);
    if (socket->type == USOCKET_TYPE_ICMP) {
        int flags = 0;
        sceInetAddress from;
        int port;
        result = VIUSocketRecv(socket, data, size < 1985 ? size : 1984, &flags, &from, &port);
        if (result < 0) {
            result = uerror_remap_os_error_code(result);
        } else {
            memset(address, 0, 6);
            *received = result;
            result = 0;
        }
    } else {
        int flags = 0;
        int port;
        sceInetAddress from;
        memset(&from, 0, sizeof(from));
        result = VIUSocketRecv(socket, data, size < 1985 ? size : 1984, &flags, &from, &port);
        if (result < 0) {
            result = uerror_remap_os_error_code(result);
        } else {
            sceaddr_to_ipaddress(&from, address);
            switch (socket->type) {
            case USOCKET_TYPE_UDP:
                address->port = port;
                break;
            case USOCKET_TYPE_ICMP:
                address->port = 0;
                break;
            }
            *received = result;
            result = 0;
        }
    }
    if (result != 0)
        socket->flags &= ~1;
    return result;
}
