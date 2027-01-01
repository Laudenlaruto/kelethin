// eznetctl, the module of the IOP that switches the network on and off: one word goes over, one comes back.

struct sceSifClientData { int unknown[10]; };

extern "C" {
extern int m_rpcRunning_01192C6C;
extern sceSifClientData m_cd;
extern int m_buf[];
int printf(const char *format, ...);
int sceSifCallRpc(sceSifClientData *client, unsigned int function, unsigned int mode, void *send, int sendSize, void *receive, int receiveSize, void (*end)(void *), void *endParameter);

int ezNetCtlSetAutoMode(int on)
{
    int *data = m_buf;
    if (!m_rpcRunning_01192C6C) {
        printf("**** eznetctl RPC server not currently running\n");
        return -1;
    }
    data[0] = on;
    sceSifCallRpc(&m_cd, 4, 0, data, 4, data, 4, 0, 0);
    return 0;
}

int ezNetCtlUpInterface(int id)
{
    int *data = m_buf;
    if (!m_rpcRunning_01192C6C) {
        printf("**** eznetctl RPC server not currently running\n");
        return -1;
    }
    data[0] = id;
    sceSifCallRpc(&m_cd, 5, 0, data, 4, data, 4, 0, 0);
    return 0;
}

int ezNetCtlDownInterface(int id)
{
    int *data = m_buf;
    if (!m_rpcRunning_01192C6C) {
        printf("**** eznetctl RPC server not currently running\n");
        return -1;
    }
    data[0] = id;
    sceSifCallRpc(&m_cd, 6, 0, data, 4, data, 4, 0, 0);
    return 0;
}
}
