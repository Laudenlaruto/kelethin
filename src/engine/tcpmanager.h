// TcpManager and its TcpConnections: messages with their length in front, over VITCPSocket2.
#ifndef TCPMANAGER_H
#define TCPMANAGER_H

#include "ipaddress.h"

class TcpConnection;
class VITCPSocket2;

// Bytes that wait to be sent.
struct data_block {
    unsigned int used;          // 0x00
    unsigned int sent;          // 0x04
    unsigned int size;          // 0x08
    char *data;                 // 0x0C
    data_block *next;           // 0x10
};

// The pool of data blocks the connections share. (Base::BlockAllocator is another class.)
class BlockAllocator {
public:
    BlockAllocator(unsigned int newSize, unsigned int newLimit);
    void realloc();
    ~BlockAllocator();
    data_block *getBlock();
    void returnBlock(data_block *block);

    data_block *head;           // 0x00
    unsigned int limit;         // 0x04
    unsigned int size;          // 0x08: of a block
    unsigned int count;         // 0x0C
};

// A stop watch.
class Clock {
public:
    Clock();
    static long getCurTime();
    long getElapsedSinceLastStart();
    void start();
    void stop();
    bool isDone(unsigned int milliseconds);
    void reset();

    long started;               // 0x00
    unsigned int elapsed;       // 0x08
};

class TcpManagerHandler {
public:
    virtual void OnConnect(TcpConnection *connection);
};

class TcpConnectionHandler {
public:
    virtual void OnReceive(TcpConnection *connection, const char *data, int size);
    virtual void OnClose(TcpConnection *connection);
};

class TcpManager {
public:
    struct TcpParams {
        TcpParams();
        TcpParams(const TcpParams &other);

        unsigned short port;    // 0x00
        char address[66];       // 0x02: to listen on
        int f44;                // 0x44
        int f48;                // 0x48
        int f4C;                // 0x4C
        int f50;                // 0x50
        int f54;                // 0x54
        unsigned int maxMessage;    // 0x58: 0 for no limit
        int unknown5C[2];
    };

    TcpManager(const TcpParams &newParams);
    int GiveTime(unsigned int acceptTime, unsigned int sendTime, unsigned int receiveTime);
    TcpConnection *EstablishConnection(const char *host, unsigned short port, unsigned int timeout);
    void Release();
    ~TcpManager();
    int BindAsServer();
    int acceptClient();
    void SetHandler(TcpManagerHandler *newHandler);
    int getMaxFD();
    TcpConnection *getConnection(int fd);
    void addNewConnection(TcpConnection *connection);
    void removeConnection(TcpConnection *connection);
    void AddRef();

    TcpManagerHandler *handler; // 0x00
    TcpParams params;           // 0x04
    int references;             // 0x68
    TcpConnection *connections; // 0x6C
    int count;                  // 0x70
    int socket;                 // 0x74
    bool open;                  // 0x78
    BlockAllocator allocator;   // 0x7C
    char *buffer;               // 0x8C
    char net[60];               // 0x90: a sceSifClientData
};

class TcpConnection {
public:
    TcpConnection(TcpManager *newManager, BlockAllocator *newAllocator, TcpManager::TcpParams &newParams, const IPAddress &newAddress, int newPort, unsigned int timeout);
    int finishConnect();
    void Send(const char *data, unsigned int size);
    void Release();
    int processIncoming();
    int processOutgoing();
    int translateRecvSocketEror();
    void setOptions();
    ~TcpConnection();
    void Disconnect(bool tell);
    void AddRef();

    TcpConnection *next;        // 0x00
    TcpConnection *previous;    // 0x04
    VITCPSocket2 *socket;       // 0x08
    TcpManager *manager;        // 0x0C
    enum { CONNECTING, CONNECTED, CLOSED } state;   // 0x10
    TcpConnectionHandler *handler;  // 0x14
    IPAddress address;          // 0x18
    int port;                   // 0x28
    int references;             // 0x2C
    BlockAllocator *allocator;  // 0x30
    data_block *block;          // 0x34: the first to send
    data_block *lastBlock;      // 0x38
    unsigned int received;      // 0x3C: of the message, with its length
    unsigned int length;        // 0x40: of the message, with these four bytes
    TcpManager::TcpParams params;   // 0x44
    char *buffer;               // 0xA8
    unsigned int connectTime;   // 0xAC: 0 for no limit
    Clock clock;                // 0xB0
    bool removed;               // 0xC0
};

#endif
