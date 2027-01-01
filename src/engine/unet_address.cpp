// srs/unet: internet addresses in the forms the library, the game and the wire have them.
#include "drdptypes.h"
#include "sceinet.h"

void sceaddr_to_ipaddress(const sceInetAddress *from, ipaddress_t *to)
{
    to->ip[0] = from->data[3];
    to->ip[1] = from->data[2];
    to->ip[2] = from->data[1];
    to->ip[3] = from->data[0];
}

void ipaddress_to_sceaddr(const ipaddress_t *from, sceInetAddress *to)
{
    to->data[3] = from->ip[0];
    to->data[2] = from->ip[1];
    to->data[1] = from->ip[2];
    to->data[0] = from->ip[3];
}

void ipaddress_write(const ipaddress_t *address, void *data)
{
    unsigned char *p = (unsigned char *)data;
    p[0] = address->ip[0];
    p[1] = address->ip[1];
    p[2] = address->ip[2];
    p[3] = address->ip[3];
    p[4] = address->port;
    p[5] = address->port >> 8;
}

void ipaddress_read(ipaddress_t *address, const void *data)
{
    const unsigned char *p = (const unsigned char *)data;
    address->ip[0] = p[0];
    address->ip[1] = p[1];
    address->ip[2] = p[2];
    address->ip[3] = p[3];
    address->port = p[5] << 8;
    address->port |= p[4];
}
