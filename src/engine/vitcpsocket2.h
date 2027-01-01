// VITCPSocket2: a connection of Sony's network library (sceInet).
#ifndef VITCPSOCKET2_H
#define VITCPSOCKET2_H

#include "sceinet.h"

class VITCPSocket2 {
public:
    VITCPSocket2(const char *newServer, int newPort);
    VITCPSocket2(sceInetAddress newAddress, int newPort);
    VITCPSocket2();
    int Open();
    ~VITCPSocket2();
    void SetServer(const char *newServer);
    void SetPort(int newPort);
    int CheckPendingConnection();
    int CanWrite();
#ifdef VITCPSOCKET2_CANREAD     // vitcpsocket2_send.cpp, where retail expands it; the function itself is in vitcpsocket2.cpp
    int CanRead() { return id != -1; }
#else
    int CanRead();
#endif
    int Send(const char *data, int size, int *flags, int timeout);
    int Recv(char *data, int size, int *flags, int timeout);
    int Close();
    int Poll(sceInetPollFd *polls, int count, int timeout);
    int IsConnected();

    char *server;               // 0x00: a name to look up
    int port;                   // 0x04
    int connected;              // 0x08
    void *buffer;               // 0x0C: for the library, which copies its answers there
    char net[60];               // 0x10: a sceSifClientData
    int id;                     // 0x4C: -1 for none
    sceInetAddress address;     // 0x50
    int hasAddress;             // 0x60: no name to look up
};

#endif
