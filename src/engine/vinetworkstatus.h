// VINetworkStatus: starts the network library and asks for an interface that is up.
#ifndef VINETWORKSTATUS_H
#define VINETWORKSTATUS_H

class VINetworkStatus {
public:
    VINetworkStatus();
    ~VINetworkStatus();
    int Initialize();
    int CheckNetwork();         // 0: up, 1: none is up, 2: not started

    char net[60];               // 0x00
    char *buffer;               // 0x3C
    int interfaces[10];         // 0x40
    int interfaceCount;         // 0x68
};

#endif
