// VIWndOptions: moving through its pages, and saving.
#include "viwndoptions.h"
#include "vigameoptions.h"

int VIMemCardStatus(int *port);
unsigned int VIGetFeatureFlags();
void McErr(VIWnd *wnd, const VIVect2I &at, int error);
void McErrSetMode(int mode);
extern const unsigned short *sBattleMusicText[10];

int VIWndOptions::SaveAndExit()
{
    if (VIMemCardStatus(0) != 0) {
        noCard = 1;
        McErr(this, VIVect2I(window.middle), 4);
        McErrSetMode(1);
        return -1;
    }
    if (VIGetGameOptions()->Save() < 0) {
        saveFailed = 1;
        return -1;
    }
    visible = false;
    SetFocus(parent, true);
    return 0;
}

void VIWndOptions::Prev()
{
    if (page == -1) {
        if (cursor > 0) {
            cursor--;
            window.ResetTickPulse();
            mUI->SoundPlay(VIUISOUND_KEY);
        } else {
            mUI->SoundPlay(VIUISOUND_NO);
        }
    } else {
        if (item > 0) {
            item--;
            window.ResetTickPulse();
            mUI->SoundPlay(VIUISOUND_KEY);
        } else {
            mUI->SoundPlay(VIUISOUND_NO);
        }
    }
}

int VIWndOptions::Init(VIScene *scene)
{
    VIBattleMusic *battle = &music;
    VIWndMessage *box = &message;
    cursor = 0;
    unknown24 = 0;
    sBattleMusicText[0] = 0;
    battle->Init(scene);
    battle->step = 0.02f;
    if (child) {
        RemoveChild(child);
        child = 0;
    }
    box->Init();
    box->visible = false;
    AddChild(box);
    return 0;
}
