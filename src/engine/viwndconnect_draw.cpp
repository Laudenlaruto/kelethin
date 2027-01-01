// VIWndConnect: the window that brings the network up. The classes are partial.
#include "viwndconnect.h"
#include "vitimer.h"
#include "vinetconfig.h"

extern "C" {
int printf(const char *format, ...);
int sprintf(char *to, const char *format, ...);
char *strcpy(char *to, const char *from);
char *strcat(char *to, const char *from);
int strcmp(const char *a, const char *b);
int strncmp(const char *a, const char *b, __SIZE_TYPE__ n);
int strcasecmp(const char *a, const char *b);
char *strstr(const char *text, const char *what);
void *__wrap_memalign(unsigned int alignment, unsigned int size);
void __wrap_free(void *p);
}

struct ezNetCnfProperties {
    char unknown0[0x800];
    char phone[3][0x100];       // 0x800
    char unknownB00[0x1340 - 0xB00];
};

extern "C" {
int ezNetCtlGetStatus(ezNetCtlStatus *status);
int ezNetCtlSetCombination(const char *device, const char *ifc);
int ezNetCtlUpInterface(int interface);
int ezNetCtlDownInterface(int interface);
int ezNetCnfGetProperties(const char *device, const char *ifc, ezNetCnfProperties *properties);
}

int VIMemCardStatus(int *room);
void McErr(VIWnd *wnd, const VIVect2I &at, int error);
int unet_startup_async();
int unet_startup_async_status();
void unet_shutdown();

extern ezNetCtlStatus sStatus_011E8040;
#define sStatus sStatus_011E8040

void VIWndConnect::OnDrawSelf()
{
    static int final_delay;
    static char dot;
    static char dot_delay;
    VIUI *ui = UI();

    if (VIMemCardStatus(0) == 1) {
        OnKeyDown(0x87);
        return;
    }
    failing = 0;
    if (mFocus != this || connecting)
        window.ResetTickPulse();
    if (child) {
        RemoveChild(child);
        child = 0;
    }
    if (connecting && !starting && VITimer::GetTime() > retryTime) {
        ezNetCtlDownInterface(0);
        UI()->SoundPlay(VIUISOUND_BACK);
        retryTime = VITimer::GetTime() + 100000;
    }
    ui->Begin2D();
    window.Draw();
    window.DrawFrame(40, 1, window.Width() - 80, 2, 0x20);
    char line[256];
    sprintf(line, "%d", configs[selection].number);
    window.TextBox(window.T(line), 40, 1, 60, 1, VIUICOLOR_NORMAL, 0);
    window.TextBox(window.T(configs[selection].interfaceName), 60, 1, window.Width() - 100, 1, VIUICOLOR_NORMAL, 2);
    window.TextBox(window.T(configs[selection].deviceName), 60, 2, window.Width() - 100, 1, VIUICOLOR_NORMAL, 2);
    unsigned short text[512];
    VIString::str8to16(text, 1024, "|x ");
    VIString::strcat16(text, 1024, UI()->GetString(0x2F4));
    VIString::strcat16(text, 1024, "   |c ");
    VIString::strcat16(text, 1024, UI()->GetString(0x2EE));
    window.Text(text, 40, 4, VIUICOLOR_NORMAL, 0);
    if (--dot_delay <= 0) {
        dot_delay = 15;
        if (++dot == 3)
            dot = 0;
    }
    if (connecting) {
        int width;
        ezNetCtlGetStatus(&sStatus);
        if (starting) {
            if (unet_startup_async_status() == 0 && final_delay == 0) {
                unet_shutdown();
                SetFocus(0, true);
            } else {
                if (final_delay)
                    final_delay--;
                popup.SetTitle(popup.T(""));
                VIString::strcpy16(text, 1024, UI()->GetString(0x308));
                failing = 1;
                width = UI()->TextWidth(text);
                if (width < 200)
                    width = 200;
                popup.Init(UI(), VIVect2I(0, 0), VIVect2I(window.middle), width + 120, 3, 0);
                for (char i = 0; i < dot + 1; i++)
                    VIString::strcat16(text, 1024, ".");
                popup.Draw();
                popup.TextBox(text, 40, 1, popup.Width(), 1, VIUICOLOR_NORMAL, 0);
            }
        } else {
            popup.SetTitle(configs[selection].deviceName);
            width = UI()->TextWidth(configs[selection].deviceName);
            if (width < 300)
                width = 300;
            popup.Init(UI(), VIVect2I(0, 0), VIVect2I(window.middle), width + 120, 4, 0);
            popup.Draw();
            strcpy(line, sStatus.message);
            if (strcmp(line, "Connected") != 0 && strncmp(line, "CONNECT ", 8) != 0) {
                if (strcasecmp(line, "Detached") == 0) {
                    char buffer[256];
                    OnKeyDown(0x87);
                    int wide = UI()->TextWidth(configs[selection].deviceName);
                    if (wide < 300)
                        wide = 300;
                    VIString::str8to16(text, 1024, "\"");
                    VIString::strcat16(text, 1024, configs[selection].deviceName);
                    VIString::strcat16(text, 1024, "\"\n");
                    if (strstr(configs[selection].deviceName, "SCE/Ethernet (Network Adaptor)") || strstr(configs[selection].deviceName, "SCE/Modem (Network Adaptor)"))
                        VIString::snprintf16(text, 1024, UI()->GetString(0x402));
                    else
                        VIString::strcat16(text, 1024, UI()->GetString(0x30C));
                    message.Setup(UI()->GetString(0x2FF), text, VIMESSAGEPROMPT_NONE, VIVect2I(window.middle), wide + 80);
                    message.SetVisible(true);
                    SetFocus(&message, true);
                } else {
                    for (char i = 0; i < dot + 1; i++)
                        strcat(line, ".");
                }
            }
            VIString::strcpy16(text, 1024, UI()->GetString(0x323));
            VIString::strcat16(text, 1024, " ");
            VIString::strcat16(text, 1024, line);
            popup.TextBox(text, 40, 1, popup.Width() - 80, 1, VIUICOLOR_NORMAL, 0);
            VIString::str8to16(text, 1024, "|c ");
            VIString::strcat16(text, 1024, UI()->GetString(0x2F1));
            popup.TextBox(text, 40, 3, popup.Width() - 80, 1, VIUICOLOR_NORMAL, 0);
            switch (sStatus.state) {
            case 3:
                if (--final_delay == 0) {
                    final_delay = 30;
                    starting = 1;
                    unet_startup_async();
                }
                break;
            case 2:
                final_delay = 60;
                printf("retrying... (reset timeout)\n");
                retryTime = VITimer::GetTime() + timeout;
                break;
            case 5:
                final_delay = 60;
                message.Setup(UI()->GetString(0x303), UI()->GetString(0x327), VIMESSAGEPROMPT_NONE, VIVect2I(window.middle), 400);
                message.SetVisible(true);
                SetFocus(&message, true);
                connecting = 0;
                starting = 0;
                break;
            default:
                final_delay = 60;
                break;
            }
        }
    }
    if (countdown && --countdown == 0) {
        UI()->SoundPlay(VIUISOUND_ALERT);
        connecting = 1;
        BeginConnect();
        popup.Close(true);
        int width = UI()->TextWidth(configs[selection].deviceName);
        if (width < 300)
            width = 300;
        popup.Init(UI(), VIVect2I(0, 0), VIVect2I(window.middle), width + 120, 4, 0);
        popup.Open(false);
    }
    ui->End2D();
}

int VIWndConnect::BringUpNetwork()
{
    ezNetCnfCombination combination = configs[selection].combination;
    unsigned short text[256];

    if (VIMemCardStatus(0) != 0) {
        McErr(this, VIVect2I(window.middle), 4);
        connecting = 0;
        return -1;
    }
    int result = ezNetCtlSetCombination("mc0:", combination.name);
    if (result < 0) {
        if (result == -8) {
            McErr(this, VIVect2I(window.middle), 4);
            connecting = 0;
            return -1;
        }
        char buffer[256];
        connecting = 0;
        starting = 0;
        int width = UI()->TextWidth(configs[selection].deviceName);
        if (width < 300)
            width = 300;
        VIString::str8to16(text, 512, "\"");
        VIString::strcat16(text, 512, configs[selection].deviceName);
        VIString::strcat16(text, 512, "\"\n");
        if (strstr(configs[selection].deviceName, "SCE/Ethernet (Network Adaptor)") || strstr(configs[selection].deviceName, "SCE/Modem (Network Adaptor)"))
            VIString::snprintf16(text, 512, UI()->GetString(0x402));
        else
            VIString::strcat16(text, 512, UI()->GetString(0x30C));
        message.Setup(UI()->GetString(0x2FF), text, VIMESSAGEPROMPT_NONE, VIVect2I(window.middle), width + 80);
        message.SetVisible(true);
        SetFocus(&message, true);
    } else {
        ezNetCnfProperties *properties = (ezNetCnfProperties *)__wrap_memalign(64, sizeof(ezNetCnfProperties));
        timeout = 180000;
        if (ezNetCnfGetProperties("mc0:", combination.name, properties) == 0) {
            if (properties->phone[0][0] || properties->phone[1][0] || properties->phone[2][0])
                timeout = 120000;
            else
                timeout = 45000;
        }
        __wrap_free(properties);
        ezNetCtlDownInterface(0);
        ezNetCtlUpInterface(0);
        retryTime = VITimer::GetTime() + timeout;
    }
#ifdef FAYDARK_PC
    return 0;                   // the original returns nothing
#endif
}
