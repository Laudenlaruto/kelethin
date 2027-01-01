// srs/unet: starting the network library in a thread; and this machine's address.
#include "../ptrint.h"
#include "eekernel.h"
#include "sceinet.h"
#include "drdptypes.h"

extern "C" {
int CreateThread(ThreadParam *parameters);
int StartThread(int thread, void *argument);
int ChangeThreadPriority(int thread, int priority);
__SIZE_TYPE__ strlen(const char *s);
char *strcpy(char *to, const char *from);
int sceInetName2Address(void *client, void *buffer, int flags, sceInetAddress *address, const char *name, int retries, int timeout);
}
void unet_startup_thread(void *);

extern int net_ready;
extern int unet_startup_thread_id;
extern char unet_startup_thread_stack[];
extern char _gp[];
extern char hostname[];
extern char cd_0118E740[];
extern void *net_buf;

// Gives -1 when there is no thread. Without a fault it returns nothing: retail leaves $v0 as it is (0x0101C904).
int unet_startup_async()
{
    if (!net_ready) {
        ThreadParam parameters;
        uptrint stack = (uptrint)unet_startup_thread_stack;
        parameters.stackSize = 8192;
        parameters.gpReg = _gp;
        parameters.entry = unet_startup_thread;
        parameters.initPriority = 10;
        parameters.stack = (void *)(((stack + 15) >> 4) << 4);
        unet_startup_thread_id = CreateThread(&parameters);
        if (unet_startup_thread_id == -1)
            return -1;
        StartThread(unet_startup_thread_id, 0);
        ChangeThreadPriority(unet_startup_thread_id, 1);
    }
#ifdef FAYDARK_PC
    return 0;                   // the original returns nothing
#endif
}
