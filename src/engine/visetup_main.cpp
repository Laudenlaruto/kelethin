// setup_main: the network setup and the patcher, from the first screen until the player leaves.
#include "visetup.h"

extern "C" {
int printf(const char *format, ...);
int initEzNetCnf();
int exitEzNetCnf();
int ezNetCtlDownInterface(int interface);
void sceSifMExitRpc();
int sceSifStopModule(int module, int size, const char *arguments, int *result);
int sceSifUnloadModule(int module);
}

void unet_shutdown();
#ifndef FAYDARK_PC
void *operator new(__SIZE_TYPE__ size) throw();
#endif
extern int sModuleId_011EE228[16];
#define sModuleId sModuleId_011EE228

int setup_main()
{
    VISetup *setup = new VISetup;
    for (int i = 0; i < 16; i++)
        sModuleId[i] = -1;
    initEzNetCnf();
    int started = setup->Init(1);
    printf("ret = %i\n", started);
    if (started < 0)
        return -1;
    int result;
again:
    do {
        result = setup->Process();
    } while (!result);
    if (result == 3) {
        if (setup->RunPatcher() == 4) {
            setup->RestartConnect();
            goto again;
        }
    }
    int connected = setup->connected;
    setup->Free();
    if (connected)
        ezNetCtlDownInterface(0);
    exitEzNetCnf();
    printf("deleting setup\n");
    delete setup;
    if (result == 2)
        return 2;
    if (connected) {
        unet_shutdown();
        sceSifMExitRpc();
        for (int i = 15; i >= 0; i--) {
            if (sModuleId[i] >= 0) {
                int code;
                sceSifStopModule(sModuleId[i], 0, 0, &code);
                sceSifUnloadModule(sModuleId[i]);
                sModuleId[i] = -1;
            }
        }
    }
    if (result == 4)
        return 4;
    return connected ? 5 : 0;
}
