// The calls to the IOP modules eznetcnf and eznetctl (retail names the sources ../eznetcnf/libezcnf.c and libezctl.c).

#include "../ptrint.h"
struct SifRpcClient {
    int f0[9];
    void *server;               // 0x24: 0 until the module answers
};

struct SifDmaTransfer {
    void *data;
    void *to;
    int size;
    int mode;
};

extern "C" {
int printf(const char *format, ...);
char *strcpy(char *to, const char *from);
int sceSifSearchModuleByName(const char *name);
int sceSifBindRpc(SifRpcClient *client, unsigned int request, int mode);
int sceSifCallRpc(SifRpcClient *client, int number, int mode, void *send, int sendSize, void *receive, int receiveSize, void (*end)(void *), void *endParam);
int sceSifSetDma(SifDmaTransfer *transfers, int count);
int sceSifDmaStat(int id);

int initEzNetCnf(void);
int ezNetCnfGetCount(const char *name, int kind);
int ezNetCnfGetCombinationList(const char *name, void *list);
int ezNetCnfSetDefault(const char *name, const char *combination);
int ezNetCnfGetProperties(const char *name, const char *combination, void *properties);
int initEzNetCtl(void);
int dmaIOP(void *data, void *to, int size, int async);
int ezNetCtlSetProperties(void *properties);
int ezNetCtlSetCombination(const char *name, const char *combination);
int ezNetCtlGetStatus(int *status);
}

struct EzNetCall {
    int value;                  // 0x000: the argument, then the result
    char name[256];             // 0x004
    char combination[32];       // 0x104
};

extern int m_rpcRunning_01192C68;
extern SifRpcClient m_rpcCd;
extern EzNetCall m_rpcBuf;
extern int m_rpcRunning_01192C6C;
extern SifRpcClient m_cd;
extern EzNetCall m_buf;

int initEzNetCnf(void)
{
    const char *module = "eznetcnf";
    int id = sceSifSearchModuleByName(module);
    if (id < 0)
        printf("\"%s\" module not found (%d)\n", module, id);
    for (;;) {
        int i = 0x10000;
        if (sceSifBindRpc(&m_rpcCd, 0x75499128, 0) < 0)
            printf("could not bind to eznetcnf service\n");
        if (m_rpcCd.server)
            break;
        while (i--)
            ;
    }
    m_rpcRunning_01192C68 = 1;
    return 1;
}

int ezNetCnfGetCount(const char *name, int kind)
{
    EzNetCall *call = &m_rpcBuf;
    if (!m_rpcRunning_01192C68) {
        printf("**** eznetcnf RPC server not currently running\n");
        return -1;
    }
    strcpy(call->name, name);
    call->value = kind;
    sceSifCallRpc(&m_rpcCd, 0, 0, call, sizeof(EzNetCall), call, sizeof(EzNetCall), 0, 0);
    printf("%s> ", "../eznetcnf/libezcnf.c");
    printf("ezNetCnfGetCount returned %d\n", call->value);
    return call->value;
}

int ezNetCnfGetCombinationList(const char *name, void *list)
{
    EzNetCall *call = &m_rpcBuf;
    if (!m_rpcRunning_01192C68) {
        printf("**** eznetcnf RPC server not currently running\n");
        return -1;
    }
    strcpy(call->name, name);
#ifndef FAYDARK_PC              // PC64: the module on the IOP writes to this address
    call->value = (ptrint)list;
#endif
    sceSifCallRpc(&m_rpcCd, 1, 0, call, sizeof(EzNetCall), call, sizeof(EzNetCall), 0, 0);
    printf("%s> ", "../eznetcnf/libezcnf.c");
    printf("ezNetCnfGetCombinationList returned %d\n", call->value);
    return call->value;
}

int ezNetCnfSetDefault(const char *name, const char *combination)
{
    EzNetCall *call = &m_rpcBuf;
    if (!m_rpcRunning_01192C68) {
        printf("**** eznetcnf RPC server not currently running\n");
        return -1;
    }
    strcpy(call->name, name);
    strcpy(call->combination, combination);
    sceSifCallRpc(&m_rpcCd, 3, 0, call, sizeof(EzNetCall), call, sizeof(EzNetCall), 0, 0);
    printf("%s> ", "../eznetcnf/libezcnf.c");
    printf("ezNetCnfSetDefault returned %d\n", call->value);
    return call->value;
}

int ezNetCnfGetProperties(const char *name, const char *combination, void *properties)
{
    EzNetCall *call = &m_rpcBuf;
    if (!m_rpcRunning_01192C68) {
        printf("**** eznetcnf RPC server not currently running\n");
        return -1;
    }
    strcpy(call->name, name);
    strcpy(call->combination, combination);
#ifndef FAYDARK_PC              // PC64: the module on the IOP writes to this address
    call->value = (ptrint)properties;
#endif
    sceSifCallRpc(&m_rpcCd, 2, 0, call, sizeof(EzNetCall), call, sizeof(EzNetCall), 0, 0);
    printf("%s> ", "../eznetcnf/libezcnf.c");
    printf("ezNetCnfGetNetcnfifData returned %d\n", call->value);
    return call->value;
}

int initEzNetCtl(void)
{
    const char *module = "eznetctl";
    int id = sceSifSearchModuleByName(module);
    if (id < 0)
        printf("\"%s\" module not found (%d)\n", module, id);
    for (;;) {
        int i = 0x10000;
        if (sceSifBindRpc(&m_cd, 0x75488909, 0) < 0)
            printf("could not bind to eznetctl service\n");
        if (m_cd.server)
            break;
        while (i--)
            ;
    }
    m_rpcRunning_01192C6C = 1;
    return 1;
}

int ezNetCtlSetProperties(void *properties)
{
    EzNetCall *call = &m_buf;
    if (!m_rpcRunning_01192C6C) {
        printf("**** eznetctl RPC server not currently running\n");
        return -1;
    }
    sceSifCallRpc(&m_cd, 0, 0, call, 4, call, 4, 0, 0);
    if (call->value == 0) {
        printf("%s> ", "../eznetcnf/libezctl.c");
        printf("eCtlGetPropertiesAddress returned 0\n");
        call->value = -2;
    } else {
#ifndef FAYDARK_PC              // PC64: into the memory of the IOP
        dmaIOP(properties, (void *)call->value, 4928, 0);
#endif
        sceSifCallRpc(&m_cd, 1, 0, call, 4, call, 4, 0, 0);
        printf("%s> ", "../eznetcnf/libezctl.c");
        printf("ezNetCtlSetProperties returned %d\n", call->value);
    }
    return call->value;
}

int ezNetCtlSetCombination(const char *name, const char *combination)
{
    EzNetCall *call = &m_buf;
    if (!m_rpcRunning_01192C6C) {
        printf("**** eznetctl RPC server not currently running\n");
        return -1;
    }
    strcpy(call->name, name);
    strcpy(call->combination, combination);
    sceSifCallRpc(&m_cd, 2, 0, call, sizeof(EzNetCall), call, sizeof(EzNetCall), 0, 0);
    printf("%s> ", "../eznetcnf/libezctl.c");
    printf("ezNetCtlSetCombination returned %d\n", call->value);
    return call->value;
}

int ezNetCtlGetStatus(int *status)
{
    if (!m_rpcRunning_01192C6C) {
        printf("**** eznetctl RPC server not currently running\n");
        return -1;
    }
    sceSifCallRpc(&m_cd, 3, 0, status, 272, status, 272, 0, 0);
    if (*status) {
        printf("%s> ", "../eznetcnf/libezctl.c");
        printf("ezNetCtlGetStatus returned %d\n", *status);
    }
    return *status;
}

// Rounded up to the 16 bytes the transfer needs.
int dmaIOP(void *data, void *to, int size, int async)
{
    SifDmaTransfer transfer;
    transfer.data = data;
    transfer.to = to;
    transfer.size = (size + 15) & ~15;
    transfer.mode = 0;
    if (size & 15) {
        printf("%s> ", "../eznetcnf/libezctl.c");
        printf("warning: SIF DMA transfer size %d padded to %d\n", size, transfer.size);
    }
    int id;
    while ((id = sceSifSetDma(&transfer, 1)) == 0)
        ;
    if (!async) {
        while (sceSifDmaStat(id) >= 0)
            ;
    }
    return id;
}
