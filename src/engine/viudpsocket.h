// VIUDPSocket: a socket of Sony's network library (sceInet).
#ifndef VIUDPSOCKET_H
#define VIUDPSOCKET_H

#include "sceinet.h"

struct VIInetAddress {
    sceInetAddress address;     // 0x00
    int known;                  // 0x10
};

class VIUDPSocket {
public:
    VIUDPSocket(int port);
    ~VIUDPSocket();
    int Open();
    int Close();
    bool IsConnected();
    int GetInetAddress(VIInetAddress *address, const char *host, int port);
    int GetLocalAddress(VIInetAddress *address);
    int GetStringAddress(VIInetAddress *address, char *text);
    int SendTo(VIInetAddress to, int port, const char *data, int size, int *sent, int flags);
    int SendTo(VIInetAddress to, int port, VIInetAddress own, const char *internal, int internalPort, const char *data, int size, int *sent, int flags);
    int SendTo(VIInetAddress to, int port, VIInetAddress own, VIInetAddress internal, int internalPort, const char *data, int size, int *sent, int flags);
    int RecvFrom(VIInetAddress *from, int *port, char *data, int size, int *received, int flags);

    int port;                   // 0x00
    void *context;              // 0x04: for the library, which copies its answers there
    char client[60];            // 0x08: a sceSifClientData
    int id;                     // 0x44: of the connection
};

#endif
