// VIUSocketEx: the messages of a socket go through two lists, and a thread sends them.

#include "drdptypes.h"
#include "eekernel.h"
#include "viusocketmessage.h"

extern "C" {
void *__wrap_memalign(unsigned int alignment, unsigned int size);
void free(void *p);
void *memset(void *to, int value, __SIZE_TYPE__ size);
int CreateSema(SemaParam *parameters);
int DeleteSema(int semaphore);
int CreateThread(ThreadParam *parameters);
int StartThread(int thread, void *argument);
int ChangeThreadPriority(int thread, int priority);
int TerminateThread(int thread);
int DeleteThread(int thread);
int ReferThreadStatus(int thread, ThreadParam *status);
int RotateThreadReadyQueue(int priority);
int sceLibnetInitialize(void *client, int bufferSize, int stackSize, int priority);
int sceLibnetTerminate(void *client);
int sceInetRecv(void *client, void *context, int id, void *data, int size, int *flags, int timeout);
int sceInetRecvFrom(void *client, void *context, int id, void *data, int size, int *flags, sceInetAddress *address, int *port, int timeout);
extern char _gp[];
void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);
int printf(const char *format, ...);
int WaitSema(int semaphore);
int SignalSema(int semaphore);
int SleepThread(void);
int WakeupThread(int thread);
int sceGsSyncV(int mode);
int sceInetSendTo(void *client, void *context, int id, const char *data, int size, int *flags, sceInetAddress *address, int port, int timeout);
}

extern llist sFreeMessages;

int VIFreeUSocketEx(usocket_t *socket);

void VIUSocketRecvThread(void *argument)
{
    usocket_t *socket = (usocket_t *)argument;
    VIUSocketEx *ex = &socket->ex;
    void *data = __wrap_memalign(64, 2048);
    while (!ex->stop) {
        VIUSocketMessage *message = 0;
        int flags;
        if (socket->type == 1) {
            flags = 0;
            int size = sceInetRecv(ex->receiveClient, ex->receiveContext, socket->id, data, 1984, &flags, 100);
            if (size > 1984) {
                printf("RECV DATA > 1984 (%d)!!!\n", size);
                sceGsSyncV(0);
                sceGsSyncV(0);
            }
            if (size < 0) {
                if (size != -500) {
                    ex->receiveError = size;
                    SleepThread();
                }
            } else if (size > 0) {
                WaitSema(ex->receiveSemaphore);
                message = (VIUSocketMessage *)ll_rem_head(&sFreeMessages);
                if (message) {
                    memcpy(message->data, data, size);
                    message->size = size;
                    memset(&message->address, 0, sizeof(message->address));
                    message->port = 0;
                    message->flags = flags;
                }
                SignalSema(ex->receiveSemaphore);
            }
        } else if (socket->type == 0) {
            sceInetAddress address;
            int port;
            flags = 0;
            memset(&address, 0, sizeof(address));
            int size = sceInetRecvFrom(ex->receiveClient, ex->receiveContext, socket->id, data, 1984, &flags, &address, &port, 100);
            if (size > 1984) {
                printf("RECVFROM DATA > 1984 (%d)!!!\n", size);
                sceGsSyncV(0);
                sceGsSyncV(0);
            }
            if (size < 0) {
                if (size != -500) {
                    ex->receiveError = size;
                    SleepThread();
                }
            } else if (size > 0) {
                WaitSema(ex->receiveSemaphore);
                message = (VIUSocketMessage *)ll_rem_head(&sFreeMessages);
                if (message) {
                    memcpy(message->data, data, size);
                    message->size = size;
                    message->address = address;
                    message->port = port;
                    message->flags = flags;
                }
                SignalSema(ex->receiveSemaphore);
            }
        }
        if (message) {
            WaitSema(ex->receiveSemaphore);
            ll_add_tail(&ex->incoming, message);
            SignalSema(ex->receiveSemaphore);
        }
    }
    free(data);
}

void VIUSocketSendThread(void *argument)
{
    usocket_t *socket = (usocket_t *)argument;
    VIUSocketEx *ex = &socket->ex;
    while (!ex->stop) {
        SleepThread();
        for (;;) {
            int tries = 5;
            WaitSema(ex->sendSemaphore);
            VIUSocketMessage *message = (VIUSocketMessage *)ll_rem_head(&ex->outgoing);
            SignalSema(ex->sendSemaphore);
            if (!message)
                break;
            int result;
            while (tries) {
                result = sceInetSendTo(ex->client, ex->context, socket->id, message->data, message->size, &message->flags, &message->address, message->port, 100);
                if (result == message->size)
                    break;
                tries--;
            }
            WaitSema(ex->sendSemaphore);
            ll_add_tail(&sFreeMessages, message);
            SignalSema(ex->sendSemaphore);
            if (result < 0) {
                ex->sendError = result;
                break;
            }
        }
    }
}

int VIInitUSocketEx(usocket_t *socket)
{
    ThreadParam thread;
    SemaParam semaphore;
    VIUSocketEx *ex = &socket->ex;
    ex->context = 0;
    ex->receiveContext = 0;
    ex->sendStack = 0;
    ex->receiveStack = 0;
    ex->sendThread = -1;
    ex->receiveThread = -1;
    ex->sendError = 0;
    ex->receiveError = 0;
    ex->stop = 0;
    ex->sendSemaphore = -1;
    ex->receiveSemaphore = -1;
    ll_init(&ex->outgoing);
    ll_init(&ex->incoming);
    if (sceLibnetInitialize(ex->client, 2048, 2048, 32))
        return -1;
    if (sceLibnetInitialize(ex->receiveClient, 2048, 2048, 32)) {
        sceLibnetTerminate(ex->client);
        return -1;
    }
    ex->context = __wrap_memalign(64, 2112);
    ex->receiveContext = __wrap_memalign(64, 2112);
    if (!ex->context || !ex->receiveContext) {
        VIFreeUSocketEx(socket);
        return -1;
    }
    semaphore.initCount = 1;
    semaphore.maxCount = 1;
    semaphore.option = 0;
    ex->sendSemaphore = CreateSema(&semaphore);
    semaphore.initCount = 1;
    semaphore.maxCount = 1;
    semaphore.option = 0;
    ex->receiveSemaphore = CreateSema(&semaphore);
    if (ex->sendSemaphore == -1 || ex->receiveSemaphore == -1) {
        VIFreeUSocketEx(socket);
        return -1;
    }
    ex->sendStack = __wrap_memalign(16, 8192);
    ex->receiveStack = __wrap_memalign(16, 8192);
    if (!ex->sendStack || !ex->receiveStack) {
        VIFreeUSocketEx(socket);
        return -1;
    }
    thread.stackSize = 8192;
    thread.gpReg = _gp;
    thread.entry = VIUSocketSendThread;
    thread.stack = ex->sendStack;
    thread.initPriority = 10;
    ex->sendThread = CreateThread(&thread);
    thread.stackSize = 8192;
    thread.gpReg = _gp;
    thread.entry = VIUSocketRecvThread;
    thread.stack = ex->receiveStack;
    thread.initPriority = 10;
    ex->receiveThread = CreateThread(&thread);
    if (ex->sendThread == -1 || ex->receiveThread == -1) {
        VIFreeUSocketEx(socket);
        return -1;
    }
    StartThread(ex->sendThread, socket);
    StartThread(ex->receiveThread, socket);
    ChangeThreadPriority(ex->sendThread, 1);
    ChangeThreadPriority(ex->receiveThread, 1);
    return 0;
}

int VIFreeUSocketEx(usocket_t *socket)
{
    VIUSocketEx *ex = &socket->ex;
    printf("FREEING USOCKET_EX!!!!\n");
    ex->stop = 1;
    do {
        WakeupThread(ex->sendThread);
        RotateThreadReadyQueue(1);
        SignalSema(ex->receiveSemaphore);
        SignalSema(ex->sendSemaphore);
        sceGsSyncV(0);
    } while (ReferThreadStatus(ex->sendThread, 0) != 16 || ReferThreadStatus(ex->receiveThread, 0) != 16);
    printf("Send and receive threads DORMANT.\n");
    printf("chpri\n");
    ChangeThreadPriority(ex->sendThread, 10);
    ChangeThreadPriority(ex->receiveThread, 10);
    printf("term\n");
    if (ex->sendThread != -1) {
        TerminateThread(ex->sendThread);
        DeleteThread(ex->sendThread);
    }
    if (ex->receiveThread != -1) {
        TerminateThread(ex->receiveThread);
        DeleteThread(ex->receiveThread);
    }
    if (ex->sendSemaphore != -1)
        DeleteSema(ex->sendSemaphore);
    if (ex->receiveSemaphore != -1)
        DeleteSema(ex->receiveSemaphore);
    printf("free stack\n");
    if (ex->sendStack)
        free(ex->sendStack);
    if (ex->receiveStack)
        free(ex->receiveStack);
    printf("free buf & unbind\n");
    if (ex->context || ex->receiveContext) {
        if (ex->context)
            free(ex->context);
        if (ex->receiveContext)
            free(ex->receiveContext);
        sceLibnetTerminate(ex->receiveClient);
        sceLibnetTerminate(ex->client);
    }
    lnode *message;
    while ((message = ll_rem_head(&ex->outgoing)))
        ll_add_tail(&sFreeMessages, message);
    while ((message = ll_rem_head(&ex->incoming)))
        ll_add_tail(&sFreeMessages, message);
    memset(ex, 0, sizeof(VIUSocketEx));
    ex->sendThread = -1;
    ex->receiveThread = -1;
    return 0;
}

// 64/64: the result is in another saved register.
int VIUSocketRecv(usocket_t *socket, void *data, int size, int *flags, sceInetAddress *address, int *port)
{
    VIUSocketEx *ex = &socket->ex;
    int result = -500;
    if (ex->receiveError < 0) {
        printf("RECV ERROR\n");
        return ex->receiveError;
    }
    WaitSema(ex->receiveSemaphore);
    VIUSocketMessage *message = (VIUSocketMessage *)ll_rem_head(&ex->incoming);
    if (message) {
        memcpy(data, message->data, message->size);
        *flags = message->flags;
        *address = message->address;
        *port = message->port;
        result = message->size;
        ll_add_tail(&sFreeMessages, message);
    }
    SignalSema(ex->receiveSemaphore);
    return result;
}

int VIUSocketSend(usocket_t *socket, const void *data, int size, int flags, sceInetAddress *address, int port)
{
    VIUSocketEx *ex = &socket->ex;
    if (size > 1984) {
        printf("SEND DATA > 1984 (%d)!!!\n", size);
        sceGsSyncV(0);
        sceGsSyncV(0);
    }
    if (ex->sendError < 0) {
        printf("SEND ERROR\n");
        return ex->sendError;
    }
    WaitSema(ex->sendSemaphore);
    VIUSocketMessage *message = (VIUSocketMessage *)ll_rem_head(&sFreeMessages);
    if (message) {
        memcpy(message->data, data, size);
        message->size = size;
        message->address = *address;
        message->port = port;
        message->flags = flags;
        ll_add_tail(&ex->outgoing, message);
        WakeupThread(ex->sendThread);
    }
    SignalSema(ex->sendSemaphore);
    return size;
}
