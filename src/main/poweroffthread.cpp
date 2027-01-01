// Unit main/PowerOffThread.
#include "net.h"
#include "resource.h"

#include "sdk.h"

extern "C" {
int WaitSema(int);
int iSignalSema(int);
int CreateSema(SemaParam *);
int CreateThread(ThreadParam *);
int StartThread(int, void *);
int TerminateThread(int);
int iSetAlarm(unsigned short, void (*)(int, unsigned short, void *), void *);
int sceCdPOffCallback(void (*)(void *), void *);
int sceCdPowerOff(int *);
int sceDevctl(const char *, int, void *, int, void *, int);
}

extern "C" int printf(const char *, ...);
extern int sid;
extern int tid;
extern char stack_008D8E50[];
extern int _gp;

void PowerOffThread(void *)
{
    int result;

    WaitSema(sid);
    powerOffMode = 1;
    scePrintf("power off request has come.\n");
    netFree(1);
    printf("dev9 go down!\n");
    while (sceDevctl("dev9x:", 0x4402, 0, 0, 0, 0) < 0) {
    }
    printf("dev9 down\n");
    while (!sceCdPowerOff(&result) || result) {
    }
    printf("power off\n");
    for (;;) {
    }
}

void Bounce(int, unsigned short, void *)
{
    iSignalSema(sid);
}

void PowerOffHandler(void *)
{
    iSetAlarm(0x3E8, Bounce, 0);
    powerOffMode = 1;
}

void PreparePowerOff()
{
    ThreadParam tp;
    SemaParam sp;

    sp.maxCount = 0x3E8;
    sp.initCount = 0;
    sp.option = 0;
    sid = CreateSema(&sp);
    tp.stackSize = 0x2000;
    tp.gpReg = &_gp;
    tp.entry = PowerOffThread;
    tp.stack = stack_008D8E50;
    tp.initPriority = 1;
    tid = CreateThread(&tp);
    StartThread(tid, 0);
    sceCdPOffCallback(PowerOffHandler, 0);
}

void UnpreparePowerOff()
{
    TerminateThread(tid);
    sceCdPOffCallback(0, 0);
}
