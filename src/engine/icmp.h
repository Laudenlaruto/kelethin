// What an ICMP message says about a packet that did not arrive.
#ifndef ICMP_H
#define ICMP_H

#include "drdptypes.h"

struct icmp_info_t {
    unsigned char type;         // 0x00
    unsigned char code;         // 0x01
    ipaddress_t from;           // 0x02
    ipaddress_t to;             // 0x08
};

int icmp_parse(const void *data, int size, icmp_info_t *info);

#endif
