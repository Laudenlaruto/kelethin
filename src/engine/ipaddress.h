// IPAddress: an address of the network library.
#ifndef IPADDRESS_H
#define IPADDRESS_H

#include "sceinet.h"

class IPAddress {
public:
    IPAddress(sceInetAddress newAddress);
    char *GetAddress(char *text) const;
    operator sceInetAddress() const { return address; }

    sceInetAddress address;     // 0x00
};

#endif
