// VIWndConnect: its keys and messages, and loading the drivers of the chosen network. The classes are partial.
#include "viwndconnect.h"

extern "C" {
int printf(const char *format, ...);
int strncmp(const char *a, const char *b, __SIZE_TYPE__ n);
int ezNetCtlDownInterface(int interface);
int sceGsSyncV(int mode);
int sceSifLoadModule(const char *path, int size, const char *arguments);
}

int VIEELoadIrx(const char *name, int size, const char *arguments);
void VIEEUnloadIrx(int id);
VIWnd *McErrWnd();

struct VINetConfiguration {
    int number;                 // 0x000
    char interfaceName[256];    // 0x004
    char deviceName[256];       // 0x104
    ezNetCnfCombination combination;    // 0x204
};

void VIWndConnect::OnKeyDown(int key)
{
    if (countdown)
        return;
    switch (key) {
    case 136:
        if (!connecting) {
            selection = (selection + numConfigs - 1) % numConfigs;
            UI()->SoundPlay(VIUISOUND_KEY);
        }
        break;
    case 137:
        if (!connecting) {
            selection = (selection + 1) % numConfigs;
            UI()->SoundPlay(VIUISOUND_KEY);
        }
        break;
    case 134:
        if (!connecting) {
            UI()->SoundPlay(VIUISOUND_ALERT);
            connecting = 1;
            BeginConnect();
            popup.Close(true);
            int width = UI()->TextWidth(configs[selection].deviceName);
            if (width < 300)
                width = 300;
            popup.Init(UI(), VIVect2I(0, 0), window.Middle(), width + 120, 4, 0);
            popup.Open(false);
        }
        break;
    case 135:
        if (!connecting) {
            UI()->SoundPlay(VIUISOUND_BACK);
            SetVisible(false);
            SetFocus(parent, true);
        } else if (!failing) {
            ezNetCtlDownInterface(0);
            connecting = 0;
            UI()->SoundPlay(VIUISOUND_BACK);
            for (int i = 0; i < 60; i++)
                sceGsSyncV(0);
        }
        break;
    }
}

void VIWndConnect::OnMessage(VIWnd *from, int message, ptrint value, ptrint extra)
{
    switch (message) {
    case 295:
        if ((VIWnd *)extra == this) {
            window.Close(true);
            window.Init(UI(), VIVect2I(0, 0), VIVect2I(320, 246), 400, 5, 0);
            if ((VIWnd *)value == McErrWnd())
                window.Open(true);
            else
                window.Open(false);
            window.SetTitle(UI()->GetString(815));
            starting = 0;
            if ((VIWnd *)value != McErrWnd() && child) {
                RemoveChild(child);
                child = 0;
            }
            restartRequired = 0;
        }
        break;
    case 307:
        SetFocus(this, true);
        break;
    case 0x1104:
        SetFocus(from, true);
        break;
    case 0x1100:
        AddChild(from);
        break;
    case 0x1102:
        child = from;
        break;
    case 0x1106:
        if (value == 3) {
            restartRequired = 1;
            UI()->SoundPlay(VIUISOUND_BACK);
            SetVisible(false);
            SetFocus(parent, true);
            connecting = 0;
        } else {
            SetFocus(this, true);
            countdown = 3;
        }
        break;
    case 259:
        break;
    default:
        VIWnd::OnMessage(from, message, value, extra);
        break;
    }
}

int VIWndConnect::BeginConnect()
{
    ezNetCnfCombination combination = configs[selection].combination;
    int overPppoe = 0;
    int isSce = 0;
    switch (combination.type) {
    case 2:
        overPppoe = 1;
    case 3:
        isSce = strncmp(combination.deviceName, "SCE", 3) == 0;
        break;
    }
    if (!isSce && smap >= 0) {
        printf("unloading smap\n");
        VIEEUnloadIrx(smap);
        smap = -1;
    }
    if (spduart >= 0) {
        printf("unloading spduart\n");
        VIEEUnloadIrx(spduart);
        spduart = -1;
    }
    if (!overPppoe && pppoe >= 0) {
        printf("unloading pppoe\n");
        VIEEUnloadIrx(pppoe);
        pppoe = -1;
    }
    sceGsSyncV(0);
    sceGsSyncV(0);
    sceGsSyncV(0);
    sceGsSyncV(0);
    switch (combination.type) {
    case 2:
        if (ppp < 0)
            ppp = VIEELoadIrx("PPP.IRX", 0, 0);
        if (pppoe < 0)
            pppoe = VIEELoadIrx("PPPOE.IRX", 0, 0);
    case 3:
        if (strncmp(combination.deviceName, "SCE", 3) == 0) {
            if (smap < 0) {
                char path[256];
                VIString::snprintf(path, sizeof(path), "cdrom0:\\MODULES\\%s;1", "SMAP.IRX");
                printf("%s\n", path);
                int tries = 25;
                int id;
                while ((id = sceSifLoadModule(path, 0, 0)) < 0 && tries > 0) {
                    printf("sceSifLoadModule: cannot load '%s'\n", path);
                    tries--;
                }
                smap = id < -1 ? -1 : id;
            }
        } else {
            if (an986 < 0)
                an986 = VIEELoadIrx("AN986.IRX", 0, 0);
        }
        return BringUpNetwork();
    }
    return -1;
}
