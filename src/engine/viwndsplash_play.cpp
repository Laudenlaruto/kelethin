// VIWndSplash: its keys and messages, and going into the network game.
#include "viwndsplash.h"

extern "C" {
int printf(const char *format, ...);
void scePrintf(const char *format, ...);
__SIZE_TYPE__ strlen(const char *text);
char *strcpy(char *to, const char *from);
int ezNetCnfGetCombinationList(const char *device, ezNetCnfCombinationList *list);
ezNetCnfCombination *ezNetCnfGetDefault(ezNetCnfCombinationList *list);
ezNetCnfCombination *ezNetCnfGetCombination(ezNetCnfCombinationList *list, int number);
}

int VIMemCardStatus(int *format);
VIWnd *McErrWnd();
int McErr(VIWnd *parent, const VIVect2I &at, int screen);

extern ezNetCnfCombinationList sCombinationList_011E9000;
#define sCombinationList sCombinationList_011E9000

void VIWndSplash::OnKeyDown(int key)
{
    switch (key) {
    case 138:
        if (drawn && item > 0) {
            item--;
            window.ResetTickPulse();
            UI()->SoundPlay(VIUISOUND_KEY);
        }
        break;
    case 139:
        if (drawn && item < 1) {
            item++;
            window.ResetTickPulse();
            UI()->SoundPlay(VIUISOUND_KEY);
        }
        break;
    case 135:
        startOffline = 1;
        item = 1;
        UI()->SoundPlay(VIUISOUND_OK);
        SetFocus(0, true);
        break;
    case 134:
        if (drawn) {
            switch (item) {
            case 0:
                UI()->SoundPlay(VIUISOUND_ALERT);
                SelectPlay();
                break;
            case 1:
                UI()->SoundPlay(VIUISOUND_OK);
                SetFocus(0, true);
                break;
            case 2:
                options.SetVisible(true);
                SetFocus(&options, true);
                UI()->SoundPlay(VIUISOUND_ALERT);
            }
        }
    }
}

void VIWndSplash::OnMessage(VIWnd *from, int message, ptrint value, ptrint extra)
{
    scePrintf("VIWndSplash::OnMessage(From = %d, MEssageId = %d, Param1 = %d, Param2 = %d)\n", from, message, value, extra);
    switch (message) {
    case 295:
        scePrintf("VIWndSplash::OnMessage CHANGE_FOCUS\n");
        if ((VIWnd *)extra == this && (VIWnd *)value != &connect && (VIWnd *)value != &options && (VIWnd *)value != &this->message) {
            if (connect.RestartRequired()) {
                connect.SetRestartRequired(0);
                retries = 0;
                drawn = 0;
                noController = 0;
                newController = 0;
                play = 0;
            }
            window.Init(UI(), VIVect2I(0, 190), VIVect2I(320, 224), 64, 1, 0);
            window.Open(true);
            if ((VIWnd *)value != McErrWnd())
                play = 0;
        }
        break;
    case 307:
        scePrintf("VIWndSplash::OnMessage MESSAGE_CLOSE\n");
        noController = 0;
        newController = 0;
        SetFocus(this, true);
        break;
    case 0x1104:
        scePrintf("VIWndSplash::OnMessage MCERR_SET_FOCUS\n");
        SetFocus(from, true);
        break;
    case 0x1100:
        scePrintf("VIWndSplash::OnMessage MCERR_ADD_CHILD\n");
        AddChild(from);
        break;
    case 0x1102:
        scePrintf("VIWndSplash::OnMessage MCERR_REM_CHILD\n");
        child = from;
        break;
    case 0x1106:
        scePrintf("VIWndSplash::OnMessage MCERR_DONE\n");
        SetFocus(this, true);
        if (play == 1) {
            switch (value) {
            case 2:
                play = 0;
                retries = 0;
                break;
            case 1:
                play = 2;
                break;
            default:
                play = 0;
                retries = 0;
                break;
            }
        } else {
            retries++;
        }
        break;
    default:
        scePrintf("VIWndSplash::OnMessage DEFAULT\n");
        VIWnd::OnMessage(from, message, value, extra);
        break;
    }
}

void VIWndSplash::SelectPlay()
{
    scePrintf("SelectPlay() 1\n");
    int status = VIMemCardStatus(0);
    if (status) {
        scePrintf("SelectPlay() 2 status = %d\n", status);
        McErr(this, VIVect2I(320, 236), 4);
        scePrintf("SelectPlay() 3 status = %d\n", status);
        play = 1;
        return;
    }
    scePrintf("SelectPlay() 4 status = %d\n", status);
    int error = ScanNetworkConfigurations();
    switch (error) {
    case -15: {
        scePrintf("SelectPlay() 5, error = %d, status = %d\n", error, status);
        unsigned short text[512];
        VIString::strcpy16(text, sizeof(text), UI()->GetString(806));
        VIString::strcat16(text, sizeof(text), "\n\n");
        VIString::strcat16(text, sizeof(text), UI()->GetString(984));
        message.Setup(UI()->GetString(767), text, VIMESSAGEPROMPT_NONE, VIVect2I(320, 246), 400);
        message.SetVisible(true);
        SetFocus(&message, true);
        break;
    }
    case 0:
        scePrintf("SelectPlay() 6, error = %d, status = %d\n", error, status);
        message.Setup(UI()->GetString(767), UI()->GetString(783), VIMESSAGEPROMPT_NONE, VIVect2I(320, 246), 400);
        message.SetVisible(true);
        SetFocus(&message, true);
        break;
    case 1:
        scePrintf("SelectPlay() 7, error = %d, status = %d\n", error, status);
        connect.SetNetConfig(configurations, configurationCount, chosen);
        connect.SetVisible(true);
        SetFocus(&connect, true);
        break;
    default:
        scePrintf("SelectPlay() 8, error = %d, status = %d\n", error, status);
        printf("ScanNetworkConfigurations() returned %d.\n", error);
        break;
    }
}

int VIWndSplash::ScanNetworkConfigurations()
{
    chosen = 0;
    configurationCount = 0;
    int result = ezNetCnfGetCombinationList("mc0:", &sCombinationList);
    if (result <= 0)
        return result;
    ezNetCnfCombination *standard = ezNetCnfGetDefault(&sCombinationList);
    for (int i = 0; i < sCombinationList.count; i++) {
        ezNetCnfCombination *combination = ezNetCnfGetCombination(&sCombinationList, i + 1);
        if (combination->used) {
            if (combination == standard)
                chosen = configurationCount;
            configurations[configurationCount].combination = *combination;
            configurations[configurationCount].number = combination->name[strlen(combination->name) - 1] - '0';
            strcpy(configurations[configurationCount].interfaceName, combination->interfaceName);
            strcpy(configurations[configurationCount].deviceName, combination->deviceName);
            configurationCount++;
        }
    }
    return 1;
}

ezNetCnfCombination VIWndSplash::DefaultSceCombination() const
{
    return configurations[chosen].combination;
}
