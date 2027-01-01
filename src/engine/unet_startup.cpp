// srs/unet: bringing the network library up and down.
#include "drdptypes.h"
#include "sceinet.h"

extern "C" {
int sceInetName2Address(void *client, void *buffer, int flags, sceInetAddress *address, const char *name, int retries, int timeout);
int sceLibnetTerminate(void *net);
int ReferThreadStatus(int thread, void *status);
int TerminateThread(int thread);
int DeleteThread(int thread);
__SIZE_TYPE__ strlen(const char *s);
char *strcpy(char *to, const char *from);
void free(void *p);
int printf(const char *format, ...);
void *memset(void *to, int value, __SIZE_TYPE__ size);
void *__wrap_memalign(unsigned int alignment, unsigned int size);
void sceSifMInitRpc(int mode);
int sceLibnetInitialize(void *net, int bufferSize, int stackSize, int priority);
int sceLibnetRegisterHandler(void *net, void *buffer);
int sceLibnetWaitGetAddress(void *net, void *buffer, int *interfaces, int count, sceInetAddress *address, int flags);
int sceInetAddress2String(void *net, void *buffer, char *text, int size, sceInetAddress *address);
int sceInetAddress2Name(void *net, void *buffer, int flags, char *name, int size, sceInetAddress *address, int timeout, int retries);
void pf(const char *format, ...);
}
void VIFreeUSocketExApi();
void VIInitUSocketExApi();

extern int sLibNetInitialized;
extern char cd_0118E740[];
extern void *net_buf;
extern int unet_startup_thread_id;
extern int net_ready;
extern char hostname[];

// The thread that brings the network up. It stands in this file because unet_get_local_address comes out like retail's only behind it.
void unet_startup_thread(void *argument)
{
    sceInetAddress address;
    int interfaces[4];
    char text[128];
    sceSifMInitRpc(0);
    VIInitUSocketExApi();
    sceLibnetInitialize(cd_0118E740, 2048, 8192, 32);
    sLibNetInitialized = 1;
    void *&buffer = net_buf;
    buffer = __wrap_memalign(64, 0x10200);
    if (!buffer) {
        pf("malloc failed.\n");
        for (;;)
            ;
    }
    if (sceLibnetRegisterHandler(cd_0118E740, net_buf) < 0) {
        pf("reg_handler() failed.\n");
        for (;;)
            ;
    }
    memset(&address, 0, sizeof(address));
    if (sceLibnetWaitGetAddress(cd_0118E740, net_buf, interfaces, 1, &address, 2) < 0) {
        printf("wait_get_addr() failed.\n");
        for (;;)
            ;
    }
    if (sceInetAddress2String(cd_0118E740, net_buf, text, sizeof(text), &address) != 0) {
        printf("invalid addr\n");
        for (;;)
            ;
    }
    if (sceInetAddress2Name(cd_0118E740, net_buf, 0, hostname, 128, &address, 0, 0) != 0) {
        strcpy(hostname, text);
        printf("My address: %s\n", text);
    } else {
        printf("My address: %s (%s)\n", hostname, text);
    }
}

void unet_shutdown()
{
    if (sLibNetInitialized) {
        sceLibnetTerminate(cd_0118E740);
        sLibNetInitialized = 0;
        VIFreeUSocketExApi();
        free(net_buf);
    }
}

// Whether the thread that starts the network is still at it; the thread goes away with the last call.
int unet_startup_async_status()
{
    if (unet_startup_thread_id != -1) {
        if (ReferThreadStatus(unet_startup_thread_id, 0) != 16)
            return 1;
        net_ready = 1;
        TerminateThread(unet_startup_thread_id);
        DeleteThread(unet_startup_thread_id);
        unet_startup_thread_id = -1;
    }
    return 0;
}

void unet_startup()
{
    if (!net_ready) {
        unet_startup_thread(0);
        net_ready = 1;
    }
}

int unet_namelookup(const char *name, ipaddress_t *address)
{
    sceInetAddress found;
    unet_startup();
    int result;
    if (sceInetName2Address(cd_0118E740, net_buf, 0, &found, name, 0, 0) < 0) {
        result = -5;
    } else {
        address->ip[0] = found.data[3];
        address->ip[1] = found.data[2];
        address->ip[2] = found.data[1];
        address->ip[3] = found.data[0];
        address->port = 0;
        result = 0;
    }
    return result;
}

int unet_gethostname(char *name, int size)
{
    if (!net_ready) {
        unet_startup_thread(0);
        net_ready = 1;
    }
    int result;
    if ((unsigned int)size < strlen(hostname) + 1) {
        result = -1;
    } else {
        strcpy(name, hostname);
        result = 0;
    }
    return result;
}

int unet_get_local_address(ipaddress_t *address)
{
    char name[256];
    int result = unet_gethostname(name, sizeof(name));
    if (result == 0)
        result = unet_namelookup(name, address);
    return result;
}
