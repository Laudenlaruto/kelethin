// srs/VILauncher: the thread that waits for the power button, and starting the online game.
#include "../ptrint.h"
#include "vilauncher.h"
#include "eekernel.h"
#include "vigameoptions.h"

extern "C" {
int CreateSema(SemaParam *parameters);
int DeleteSema(int semaphore);
int SignalSema(int semaphore);
int GetThreadId(void);
int CreateThread(ThreadParam *parameters);
int StartThread(int thread, void *argument);
int DeleteThread(int thread);
int ReferThreadStatus(int thread, void *status);
int ChangeThreadPriority(int thread, int priority);
int RotateThreadReadyQueue(int priority);
char *strcpy(char *to, const char *from);
}

extern int gPowerOffTid;
extern int gPowerOffSid;
extern int gPowerOffTerminate;
extern char stack_011E5D60[8192];
extern char _gp[];
void PowerOffThread(void *argument) __asm__("PowerOffThread__FPv_0106BA28");

void preparePowerOff()
{
    if (gPowerOffTid == -1 && gPowerOffSid == -1) {
        ThreadParam thread;
        SemaParam semaphore;
        semaphore.maxCount = 1;
        semaphore.initCount = 0;
        semaphore.option = 0;
        gPowerOffSid = CreateSema(&semaphore);
        ChangeThreadPriority(GetThreadId(), 2);
        thread.stackSize = 8192;
        thread.gpReg = _gp;
        thread.entry = PowerOffThread;
        thread.stack = stack_011E5D60;
        thread.initPriority = 1;
        gPowerOffTid = CreateThread(&thread);
        gPowerOffTerminate = 0;
        StartThread(gPowerOffTid, (void *)(ptrint)gPowerOffSid);
    }
}

void unpreparePowerOff()
{
    if (gPowerOffTid != -1 && gPowerOffSid != -1) {
        gPowerOffTerminate = 1;
        SignalSema(gPowerOffSid);
        while (ReferThreadStatus(gPowerOffTid, 0) != 16)
            RotateThreadReadyQueue(1);
        DeleteThread(gPowerOffTid);
        DeleteSema(gPowerOffSid);
        gPowerOffTid = -1;
        gPowerOffSid = -1;
    }
}

VIGameOptions *VIGetGameOptions();
int station_main(int mode, const char *host, char *user, char *password, const char *a, const char *b, int port);

int VILauncher::Station(int mode, const char *host, const char *a, const char *b, int port)
{
    strcpy(user, VIGetGameOptions()->Username());
    strcpy(password, VIGetGameOptions()->Password());
    return station_main(mode, host, user, password, a, b, port);
}

void VILauncher::UnpreparePowerOff()
{
    unpreparePowerOff();
}

extern "C" {
int printf(const char *format, ...);
int WaitSema(int semaphore);
int sceSifSearchModuleByName(const char *name);
int sceDevctl(const char *device, int command, const void *argument, int argumentSize, void *result, int resultSize);
int sceCdPowerOff(int *result);
int scePadEnd(void);
int sceMcEnd(void);
int exitEzNetCnf(void);
int exitEzNetCtl(void);
int sceSifStopModule(int module, int size, const char *arguments, int *result);
int sceSifUnloadModule(int module);
}
extern int sModuleId_011E5D20[16];

// Waits for the button, stops the hard disk and the network adapter, and switches off.
void PowerOffThread(void *argument)
{
    int result = 0;
    printf("wait!\n");
    WaitSema((int)(ptrint)argument);
    if (sceSifSearchModuleByName("hdd") >= 0) {
        if (sceDevctl("hdd:", 0x4807, 0, 0, 0, 0) == 3) {
            while (sceDevctl("dev9x:", 0x4402, 0, 0, 0, 0) < 0)
                ;
        } else {
            sceDevctl("pfs:", 0x5003, 0, 0, 0, 0);
            while (sceDevctl("hdd:", 0x4806, 0, 0, 0, 0) < 0)
                ;
        }
    } else {
        while (sceDevctl("dev9x:", 0x4402, 0, 0, 0, 0) < 0)
            ;
    }
    if (gPowerOffTerminate) {
        gPowerOffTerminate = 0;
        return;
    }
    while (!sceCdPowerOff(&result) || result)
        ;
    for (;;)
        ;
}

void VILauncher::Free()
{
    unpreparePowerOff();
    scePadEnd();
    sceMcEnd();
    printf("UNLOADING MODULES\n");
    exitEzNetCnf();
    exitEzNetCtl();
    for (int i = 15; i >= 0; i--) {
        if (sModuleId_011E5D20[i] >= 0) {
            int stopped;
            printf("unload %x\n", sModuleId_011E5D20[i]);
            int error = sceSifStopModule(sModuleId_011E5D20[i], 0, 0, &stopped);
            if (error < 0)
                printf("stop failed %d\n", error);
            error = sceSifUnloadModule(sModuleId_011E5D20[i]);
            if (error < 0)
                printf("unload failed %d\n", error);
            sModuleId_011E5D20[i] = -1;
        }
    }
}
