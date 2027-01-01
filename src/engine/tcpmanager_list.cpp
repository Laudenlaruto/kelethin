// TcpManager's list of connections.
#include "tcpmanager.h"
#include "vitcpsocket2.h"

extern "C" {
void *__wrap_memalign(unsigned int alignment, unsigned int size);
void free(void *p);
int close(int file);
int printf(const char *format, ...);
int sceInetPoll(void *net, void *buffer, struct sceInetPollFd *polls, int count, int timeout);
int sceLibnetInitialize(void *net, int size, int stack, int priority);
int sceLibnetTerminate(void *net);
int sceInetName2Address(void *client, void *buffer, int flags, sceInetAddress *address, const char *name, int retries, int timeout);
}

#ifndef FAYDARK_PC
void *operator new(__SIZE_TYPE__ size) throw();
#endif

extern int dnsFailed;

TcpManager::TcpParams::TcpParams()
{
    port = 0;
    f44 = 10;
    f4C = f48 = 0x10000;
    f50 = 8192;
    f54 = 16;
    maxMessage = 1024;
}

TcpManager::TcpParams::TcpParams(const TcpParams &other)
{
    port = other.port;
    f44 = other.f44;
    f48 = other.f48;
    f4C = other.f4C;
    f50 = other.f50;
    f54 = other.f54;
    maxMessage = other.maxMessage;
}

TcpConnection *TcpManager::EstablishConnection(const char *host, unsigned short port, unsigned int timeout)
{
    if (open)
        return 0;
    if ((unsigned int)count >= (unsigned int)params.f44)
        return 0;
    if (dnsFailed)
        return 0;
    sceInetAddress found;
    if (sceInetName2Address(net, buffer, 0, &found, host, 2000, 1) == 0) {
        printf("sceInetName2Address succeeded\n");
    } else {
        printf("DNS lookup failed\n");
        dnsFailed = 1;
        return 0;
    }
    IPAddress address(found);
    TcpConnection *connection = new TcpConnection(this, &allocator, params, address, port, timeout);
    connection->AddRef();
    addNewConnection(connection);
    return connection;
}

TcpManager::TcpManager(const TcpParams &newParams) : handler(0), params(newParams), references(1), connections(0), count(0), socket(-1), open(false), allocator(newParams.f50, newParams.f54)
{
    buffer = (char *)__wrap_memalign(64, 2048);
    sceLibnetInitialize(net, 2048, 8192, 32);
    dnsFailed = 0;
}

TcpManager::~TcpManager()
{
    if (open)
        close(socket);
    while (connections) {
        TcpConnection *connection = connections;
        connections = connection->next;
        connection->Release();
        count--;
    }
    if (buffer) {
        free(buffer);
        buffer = 0;
        sceLibnetTerminate(net);
    }
}

void TcpManager::Release()
{
    if (--references == 0)
        delete this;
}

// One more than the highest socket in use, for select().
int TcpManager::getMaxFD()
{
    int highest = 0;
    if (open)
        highest = socket + 1;
    TcpConnection *next;
    for (TcpConnection *connection = connections; connection; connection = next) {
        next = connection->next;
        if (connection->state != TcpConnection::CLOSED) {
            if (highest < connection->socket->id)
                highest = connection->socket->id + 1;
        }
    }
    return highest;
}

TcpConnection *TcpManager::getConnection(int fd)
{
    TcpConnection *next;
    for (TcpConnection *connection = connections; connection; connection = next) {
        next = connection->next;
        if (connection->socket->id == fd)
            return connection;
    }
    return 0;
}

// Sends what waits, then receives what is there. 1: something was received.
int TcpManager::GiveTime(unsigned int acceptTime, unsigned int sendTime, unsigned int receiveTime)
{
    int result = 0;
    if (!acceptTime && !sendTime && !receiveTime)
        return 0;
    AddRef();
    if (count && sendTime) {
        TcpConnection *next = 0;
        TcpConnection *connection = connections;
        while (connection) {
            connection->AddRef();
            if (next)
                next->Release();
            next = connection->next;
            if (next)
                next->AddRef();
            if (connection->state == TcpConnection::CONNECTED) {
                Clock clock;
                clock.start();
                while (!clock.isDone(sendTime)) {
                    int sent = connection->processOutgoing();
                    if (sent > 0)
                        break;
                    if (sent < 0)
                        break;
                }
                connection->Release();
            } else if (connection->state == TcpConnection::CONNECTING) {
                connection->finishConnect();
                connection->Release();
            } else {
                removeConnection(connection);
                connection->Release();
            }
            connection = next;
        }
    }
    if ((open && acceptTime) || (count && receiveTime)) {
        int number = count;
        int i = 0;
        if (open) {
            number++;
            i = 1;
        }
        sceInetPollFd polls[number];
        if (open) {
            polls[0].id = socket;
            polls[0].events |= 1;
        }
        TcpConnection *next;
        for (TcpConnection *connection = connections; connection; connection = next) {
            next = connection->next;
            polls[i].events |= 0x11;
            polls[i].id = connection->socket->id;
            i++;
        }
        int ready = 0;
        if (number != -1)
            ready = sceInetPoll(net, buffer, polls, number, 0);
        if (ready != -1) {
            if (ready > 0) for (i = 0; i < number; i++) {
                TcpConnection *connection = getConnection(polls[i].id);
                if (polls[i].revents & 1) {
                    if (connection) {
                        Clock clock;
                        clock.start();
                        while (!clock.isDone(receiveTime)) {
                            connection->AddRef();
                            int received = connection->processIncoming();
                            connection->Release();
                            if (received >= 0)
                                result = 1;
                            if (received > 0)
                                break;
                            if (received < 0)
                                break;
                        }
                    }
                } else if (polls[i].revents & 0x10) {
                    if (connection) {
                        printf("!!Disconnect\n");
                        connection->AddRef();
                        connection->Disconnect(true);
                        connection->Release();
                    }
                }
            }
        }
    }
    Release();
    return result;
}

void TcpManager::addNewConnection(TcpConnection *connection)
{
    connection->AddRef();
    connection->next = connections;
    connection->previous = 0;
    if (connections)
        connections->previous = connection;
    connections = connection;
    count++;
}

void TcpManager::removeConnection(TcpConnection *connection)
{
    if (connection->removed)
        return;
    count--;
    connection->removed = true;
    if (connection->previous)
        connection->previous->next = connection->next;
    if (connection->next)
        connection->next->previous = connection->previous;
    if (connections == connection)
        connections = connection->next;
    connection->next = 0;
    connection->previous = 0;
    connection->Release();
}
