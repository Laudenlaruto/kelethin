// The structures of Sony's network library (sceInet), as far as they are used here.
#ifndef SCEINET_H
#define SCEINET_H

struct sceInetAddress {
    int reserved;               // 0x00
    unsigned char data[12];     // 0x04
};

struct sceInetPollFd {
    int id;                     // 0x00
    short events;               // 0x04
    short revents;              // 0x06
};

// For sceInetCreate.
struct sceInetParam {
    int type;                   // 0x00: 1 for a stream
    int localPort;              // 0x04: -1 for any
    sceInetAddress remoteAddress;   // 0x08
    int remotePort;             // 0x18
    int reserved[9];
};

// From sceInetControl.
struct sceInetInfo {
    int unknown0[4];
    sceInetAddress localAddress;    // 0x10
    int localPort;              // 0x20
    int unknown24[10];
};

#endif
