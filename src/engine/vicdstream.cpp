// The CD stream requests that go to the sound processor (srs/VICdStream): cancelling, asking whether the disk is ready, waiting.

#include "../ptrint.h"
extern "C" {
int sceSifCheckStatRpc(void *client);
int sceSifCallRpc(void *client, int number, int mode, void *send, int sendSize, void *receive, int receiveSize, void (*end)(void *), void *endParam);
void RotateThreadReadyQueue(int priority);
char *strcpy(char *to, const char *from);
}

struct VICdStreamAnswer {
    int result;                 // 0x00
    unsigned int sector;        // 0x04
    unsigned int size;          // 0x08
    int padC[13];
};

struct VICdStreamRequest {
    int command;                // 0x00
    unsigned int arguments[15]; // 0x04
};

extern int sPending;
extern int sStatus_011E2644;
extern VICdStreamRequest sSend_011E25C0;
extern void *last_buffer;
extern VICdStreamAnswer sRecv_011E2600;
extern char sSifClient_011E2580[];

int FlushIop(int async);

int VICdStreamSync(int poll)
{
    if (poll == 0) {
        for (;;) {
            if (!sPending)
                return 0;
            RotateThreadReadyQueue(1);
        }
    }
    return sPending != 0;
}

int VICdSearchFile(const char *name, unsigned int *sector, unsigned int *size)
{
    if (sPending) {
        sStatus_011E2644 = 2;
        return -1;
    }
    sSend_011E25C0.command = 3;
    strcpy((char *)sSend_011E25C0.arguments, name);
    if (FlushIop(0) < 0) {
        sStatus_011E2644 = 1;
        return -1;
    }
    sStatus_011E2644 = sRecv_011E2600.result;
    if (sStatus_011E2644)
        return -1;
    *sector = sRecv_011E2600.sector;
    *size = sRecv_011E2600.size;
    return 0;
}

int VICdStreamRead(unsigned int sector, unsigned int sectors, void *buffer, int mode)
{
    if (sPending) {
        sStatus_011E2644 = 2;
        return -1;
    }
    sSend_011E25C0.command = 4;
    sSend_011E25C0.arguments[0] = sector;
    sSend_011E25C0.arguments[1] = sectors;
    sSend_011E25C0.arguments[2] = mode;
#ifndef FAYDARK_PC              // PC64: the IOP writes to this address
    sSend_011E25C0.arguments[3] = (uptrint)buffer;
#endif
    last_buffer = buffer;
    if (FlushIop(0) < 0) {
        sStatus_011E2644 = 1;
        return -1;
    }
    sStatus_011E2644 = 0;
    sPending = 1;
    return 0;
}

int VICdStreamCancel()
{
    if (sPending != 1) {
        sStatus_011E2644 = 0;
        return -1;
    }
    sSend_011E25C0.command = 6;
    if (FlushIop(0) < 0) {
        sStatus_011E2644 = 1;
        return -1;
    }
    sStatus_011E2644 = 0;
    sPending = 2;
    return 0;
}

int VICdStreamDiskReady()
{
    if (sPending) {
        sStatus_011E2644 = 2;
        return -1;
    }
    sSend_011E25C0.command = 5;
    if (FlushIop(0) < 0) {
        sStatus_011E2644 = 1;
        return -1;
    }
    sStatus_011E2644 = sRecv_011E2600.result;
    return sStatus_011E2644 ? -1 : 0;
}

// Sends sSend_011E25C0 to the processor; the answer comes in sRecv_011E2600, at once or (async) later.
int FlushIop(int async)
{
    if (sceSifCheckStatRpc(sSifClient_011E2580))
        return -1;
    sceSifCallRpc(sSifClient_011E2580, 0x80F0, async != 0, &sSend_011E25C0, 64, &sRecv_011E2600, 64, 0, 0);
    return 0;
}
