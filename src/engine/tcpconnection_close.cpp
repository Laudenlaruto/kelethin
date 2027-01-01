// srs/TcpConnection: opening and closing a connection, sending and receiving. 
#include "tcpmanager.h"
#include "vitcpsocket2.h"

#ifndef FAYDARK_PC
void *operator new[](__SIZE_TYPE__ size) throw();
void *operator new(__SIZE_TYPE__ size) throw();
#endif

extern "C" {
int *__errno(void);
void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);
unsigned int sceLibnetHtonl(unsigned int value);
}

int TcpConnection::finishConnect()
{
    AddRef();
    int result = 0;
    switch (state) {
    case CLOSED:
        Disconnect(false);
        result = -1;
        break;
    case CONNECTING: {
        int pending = socket->CheckPendingConnection();
        if (pending == 2) {
            Disconnect(false);
            result = -1;
        } else if (pending != 1) {
            state = CONNECTED;
            result = 1;
        }
        break;
    }
    case CONNECTED:
        Disconnect(true);
        result = -1;
        break;
    }
    if (result == 0 && connectTime && clock.isDone(connectTime)) {
        Disconnect(false);
        result = -1;
    } else if (result == 1 && manager->handler) {
        manager->handler->OnConnect(this);
    }
    Release();
    return result;
}

TcpConnection::~TcpConnection()
{
    if (buffer)
        delete[] buffer;
    if (socket) {
        socket->Close();
        delete socket;
    }
    while (block) {
        data_block *old = block;
        block = old->next;
        allocator->returnBlock(old);
    }
}

void TcpConnection::Disconnect(bool tell)
{
    AddRef();
    state = CLOSED;
    if (!removed) {
        manager->removeConnection(this);
        removed = true;
    }
    if (socket) {
        socket->Close();
        delete socket;
        socket = 0;
    }
    if (tell && handler)
        handler->OnClose(this);
    Release();
}

void TcpConnection::AddRef()
{
    references++;
}

// 1: the connection is closed; 0: only nothing to read.
int TcpConnection::translateRecvSocketEror()
{
    int result;
    switch (*__errno()) {
    case 4:                     // interrupted
    case 11:                    // nothing there
    case 105:                   // no buffers
    case 116:                   // timed out
        result = 0;
        break;
    // Retail's table reaches from 4 to 128, which takes 13 cases or more. Which ones went to the default is not known.
    case 9:                     // no such descriptor
    case 14:                    // bad address
    case 22:                    // bad argument
    case 32:                    // broken pipe
    case 95:                    // not supported
    case 104:                   // reset
    case 108:                   // not a socket
    case 114:                   // no way to the network
    case 115:                   // the network is down
    case 128:                   // not connected
    default:
        result = 1;
        Disconnect(true);
        break;
    }
    return result;
}

void TcpConnection::Release()
{
    if (--references == 0) {
        if (state != CLOSED)
            Disconnect(false);
        delete this;
    }
}

void TcpConnection::Send(const char *data, unsigned int size)
{
    unsigned int whole = size + 4;
    if (state == CLOSED)
        return;
    if (!lastBlock)
        lastBlock = block = allocator->getBlock();
    data_block *last = lastBlock;
    unsigned int total = sceLibnetHtonl(whole);
    unsigned int count = sizeof(total);
    unsigned int done = 0;
    while (done < count) {
        unsigned int left = count - done;
        if (last->size - last->used >= left) {
            memcpy(last->data + last->used, (char *)&total + done, left);
            last->used += left;
            done += left;
        } else {
            memcpy(last->data + last->used, (char *)&total + done, last->size - last->used);
            done += last->size - last->used;
            last->used += last->size - last->used;
            last->next = allocator->getBlock();
            last = last->next;
            lastBlock = last;
        }
    }
    done = 0;
    while (done < size) {
        unsigned int left = size - done;
        if (last->size - last->used >= left) {
            memcpy(last->data + last->used, data + done, left);
            last->used += left;
            done += left;
        } else {
            memcpy(last->data + last->used, data + done, last->size - last->used);
            done += last->size - last->used;
            last->used += last->size - last->used;
            last->next = allocator->getBlock();
            last = last->next;
            lastBlock = last;
        }
    }
}

// 0: a message was received; 1: nothing more to do; -1: the connection is closed.
int TcpConnection::processIncoming()
{
    if (state != CONNECTED)
        return 1;
    bool started = false;
    if (received < 4) {
        started = true;
        int count = socket->Recv((char *)&length + received, 4 - received, 0, 0);
        if (count == 0)
            return 1;
        if (count == -1)
            return translateRecvSocketEror() ? -1 : 1;
        received += count;
        if (received < 4)
            return 1;
        length = sceLibnetHtonl(length);
        if (length == 4) {
            received = 0;
            length = 0;
            return 0;
        }
        if (length < 4) {
            Disconnect(true);
            return -1;
        }
        if (params.maxMessage == 0) {
            if (buffer)
                delete[] buffer;
            buffer = new char[length - 4];
        } else if (params.maxMessage < length - 4) {
            Disconnect(true);
            return -1;
        }
    }
    int size = length - 4;
    int at = received - 4;
    int left = size - at;
    if (left > 1024)
        left = 1024;
    int count = socket->Recv(buffer + at, left, 0, 0);
    if (count == 0 && !started)
        return 1;
    if (count == -1)
        return translateRecvSocketEror() ? -1 : 1;
    received += count;
    if (received == length) {
        received = 0;
        length = 0;
        if (handler)
            handler->OnReceive(this, buffer, size);
        if (state == CLOSED)
            return -1;
        return 0;
    }
    return 1;
}

// 0: a block was sent; 1: nothing more to do; -1: the connection is closed.
int TcpConnection::processOutgoing()
{
    if (state != CONNECTED)
        return 1;
    int result = 1;
    if (block) {
        int count = socket->Send(block->data + block->sent, block->used - block->sent, 0, 0);
        if (count < 0) {
            if (*__errno() != 11) {
                Disconnect(true);
                result = -1;
            }
        } else if (count < block->used - block->sent) {
            block->sent += count;
        } else if (count == 0) {
            Disconnect(true);
            result = -1;
        } else {
            data_block *old = block;
            if (lastBlock == old) {
                lastBlock = old->next;
                block = old->next;
            } else {
                block = old->next;
            }
            allocator->returnBlock(old);
            result = 0;
        }
    }
    return result;
}

TcpConnection::TcpConnection(TcpManager *newManager, BlockAllocator *newAllocator, TcpManager::TcpParams &newParams, const IPAddress &newAddress, int newPort, unsigned int timeout)
    : next(0), previous(0), socket(0), manager(newManager), state(CONNECTING), handler(0), address(newAddress), port(newPort), references(0), allocator(newAllocator),
      block(0), lastBlock(0), received(0), length(0), params(newParams), buffer(0), connectTime(timeout), removed(false)
{
    clock.start();
    if (params.maxMessage)
        buffer = new char[params.maxMessage];
    socket = new VITCPSocket2(address, port);
    setOptions();
    if (socket->Open() < 0)
        state = CLOSED;
    else
        state = CONNECTING;
}
