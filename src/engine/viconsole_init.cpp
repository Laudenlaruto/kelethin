// VIConsole::Init: the modules of the I/O processor, the network if the memory card says how, the pad and the keyboard.
#include "viconsole.h"
#include "vinetconfig.h"
#include "vilanguage.h"

extern "C" {
int GetThreadId();
int ChangeThreadPriority(int thread, int priority);
int strncmp(const char *a, const char *b, __SIZE_TYPE__ n);

void sceGsResetPath();
int sceGsSyncV(int mode);
void sceSifInitRpc(unsigned int mode);
int sceSifRebootIop(const char *image);
int sceSifSyncIop();
int sceCdInit(int mode);
int sceCdMmode(int media);
int sceMcInit();
int sceMcGetInfo(int port, int slot, int *type, int *free, int *format);
int sceMcSync(int mode, int *command, int *result);
int scePadInit(int mode);
}

// libezcnf, libezctl
extern "C" {
int initEzNetCnf();
int exitEzNetCnf();
int ezNetCnfGetCombinationList(const char *device, ezNetCnfCombinationList *list);
ezNetCnfCombination *ezNetCnfGetCombination(ezNetCnfCombinationList *list, int number);
ezNetCnfCombination *ezNetCnfGetDefault(ezNetCnfCombinationList *list);
int initEzNetCtl();
int exitEzNetCtl();
int ezNetCtlSetCombination(const char *device, const char *ifc);
int ezNetCtlUpInterface(int interface);
int ezNetCtlDownInterface(int interface);
int ezNetCtlGetStatus(ezNetCtlStatus *status);
}

void VIEEDMAReset();
void VIEELoadIrx(const char *name, int size, const char *arguments);
void VIEELoadIrx2(const char *name, int size, const char *arguments);
void VIStartKeyboardDriver();

extern const char INETCTL_ARG[9];
extern const char CXTMDM_ARG[37];
extern ezNetCnfCombinationList sCombinationList_011E8680;
extern ezNetCtlStatus sStatus_011E8AC0;
#define sCombinationList sCombinationList_011E8680
#define sStatus sStatus_011E8AC0

int VIConsole::Init()
{
    static const char IOP_REPLACE[] = "cdrom0:\\MODULES\\DNAS255.IMG;1";
    int command = 0;
    int result = 0;
    VIConsolePad pad;
    ezNetCnfCombination first;
    ezNetCnfCombination chosen;
    ezNetCnfCombination *combination;

    sceGsResetPath();
    VIEEDMAReset();
    sceSifInitRpc(0);
    sceCdInit(0);
    while (!sceSifRebootIop(IOP_REPLACE))
        ;
    while (!sceSifSyncIop())
        ;
    sceSifInitRpc(0);
    sceCdInit(0);
    sceCdMmode(2);
    VIEELoadIrx("MEM2MB.IRX", 0, 0);
    VIEELoadIrx("SIO2MAN.IRX", 0, 0);
    VIEELoadIrx("MCMAN.IRX", 0, 0);
    VIEELoadIrx("MCSERV.IRX", 0, 0);
    VIEELoadIrx("PADMAN.IRX", 0, 0);
    VIEELoadIrx("USBD.IRX", 0, 0);
    VIEELoadIrx2("LGKBM.IRX", 45, "hub=1\0dev=11\0ed=32\0gtd=64\0itd=64\0ioreq=128");
    VIEELoadIrx("LIBSD.IRX", 0, 0);
    VIEELoadIrx("NETCNF.IRX", 70, "icon=cdrom0:\\MODULES\\SYS_NET.ICO;1\0iconsys=cdrom0:\\MODULES\\ICON.SYS;1");
    VIEELoadIrx("INET.IRX", 0, 0);
    VIEELoadIrx("INETCTL.IRX", sizeof(INETCTL_ARG), INETCTL_ARG);
    ChangeThreadPriority(GetThreadId(), 2);
    sceMcInit();
    sceMcGetInfo(0, 0, 0, 0, 0);
    sceMcSync(0, &command, &result);
    scePadInit(0);
    VILanguage::SetDefault(VILANGUAGE_ENGLISH);
    VIEELoadIrx("EZNETCTL.IRX", 0, 0);
    VIEELoadIrx("EZNETCNF.IRX", 0, 0);
    initEzNetCtl();
    initEzNetCnf();
        int haveChosen = 0;
    int haveFirst = 0;
    if (ezNetCnfGetCombinationList("mc0:", &sCombinationList) <= 0)
        return -1;

    ezNetCnfCombination *standard = ezNetCnfGetDefault(&sCombinationList);
    for (int i = 0; i < sCombinationList.count; i++) {
        combination = ezNetCnfGetCombination(&sCombinationList, i + 1);
        if (combination->used) {
            if (combination == standard) {
                chosen = *combination;
                haveChosen = 1;
                break;
            }
            if (!haveFirst) {
                first = *combination;
                haveFirst = 1;
            }
        }
    }
    exitEzNetCnf();
    if (haveChosen)
        combination = &chosen;
    else if (haveFirst)
        combination = &first;
    else
        combination = 0;
    if (!combination)
        return -1;
    switch (combination->type) {
    case 2:
        VIEELoadIrx("PPP.IRX", 0, 0);
        VIEELoadIrx("PPPOE.IRX", 0, 0);
    case 3:
        if (strncmp(combination->deviceName, "SCE", 3) == 0) {
            VIEELoadIrx("DEV9.IRX", 0, 0);
            VIEELoadIrx("SMAP.IRX", 0, 0);
        } else {
            VIEELoadIrx("AN986.IRX", 0, 0);
        }
        break;
    case 1:
        VIEELoadIrx("PPP.IRX", 0, 0);
        if (strncmp(combination->deviceName, "SCE", 3) == 0) {
            VIEELoadIrx("DEV9.IRX", 0, 0);
            VIEELoadIrx2("SPDUART.IRX", 37, "dial=cdrom0:\\CONF\\NET\\DIAL_SPD.CNF;1");
        } else {
            VIEELoadIrx("CXTMDM.IRX", sizeof(CXTMDM_ARG), CXTMDM_ARG);
        }
        break;
    default:
        return -1;
    }
    if (ezNetCtlSetCombination("mc0:", combination->name) < 0)
        return -1;
    ezNetCtlDownInterface(0);
    ezNetCtlUpInterface(0);
    for (;;) {
        ezNetCtlGetStatus(&sStatus);
        if (sStatus.state == 3)
            break;
        sceGsSyncV(0);
    }
    exitEzNetCtl();
    VIEELoadIrx("MSIFRPC.IRX", 0, 0);
    VIEELoadIrx("LIBNET.IRX", 0, 0);
    VIPad::Init(0, 0);
    if (Read(pad))
        padConnected = 1;
    else
        padConnected = 0;
    VIStartKeyboardDriver();
    keyboard.Init();
    readKeys = 1;
    readPad = 1;
    return 0;
}
