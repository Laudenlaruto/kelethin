// VIWndOptions: the drawing of the window and of its page about the interface.
#include "vigameoptions.h"
#include "viwndoptions.h"

VIGameOptions *VIGetGameOptions();
unsigned int VIGetFeatureFlags();

extern const unsigned short *sBattleMusicText[10];
extern const unsigned short *sSoundOutputText[2];
extern const unsigned short *sCompactKeyboardText[2];
extern const unsigned short *sOnOffText[2];
extern const unsigned short *sCameraTypeText[2];
extern const unsigned short *sCameraAxisText[2];

void VIWndOptions::OnDrawSelf()
{
    VIUI *ui = UI();
    VIGameOptions *options = VIGetGameOptions();

    if (child && !noCard) {
        RemoveChild(child);
        child = 0;
    }
    if (!sBattleMusicText[0]) {
        sBattleMusicText[0] = UI()->GetString(0x205);
        sBattleMusicText[1] = UI()->GetString(0x31B);
        sBattleMusicText[2] = UI()->GetString(0x31C);
        if (VIGetFeatureFlags() & 0x100) {
            sBattleMusicText[3] = UI()->GetString(0x31D);
            sBattleMusicText[4] = UI()->GetString(0x31E);
            sBattleMusicText[5] = UI()->GetString(0x31F);
            sBattleMusicText[6] = UI()->GetString(0x628);
            sBattleMusicText[7] = UI()->GetString(0x629);
            sBattleMusicText[8] = UI()->GetString(0x62A);
            sBattleMusicText[9] = UI()->GetString(0x65E);
        }
        sSoundOutputText[0] = UI()->GetString(0x30D);
        sSoundOutputText[1] = UI()->GetString(0x324);
        sCompactKeyboardText[0] = UI()->GetString(0x322);
        sCompactKeyboardText[1] = UI()->GetString(0x2F3);
        sOnOffText[0] = UI()->GetString(0x228);
        sOnOffText[1] = UI()->GetString(0x227);
        sCameraTypeText[0] = UI()->GetString(0x325);
        sCameraTypeText[1] = UI()->GetString(0x44);
        sCameraAxisText[0] = UI()->GetString(0x310);
        sCameraAxisText[1] = UI()->GetString(0x30B);
    }
    if (mFocus != this)
        window.ResetTickPulse();
    if (page == 2) {
        if (VIGetFeatureFlags() & 0x100) {
            unsigned int track = options->music;
            if (track < 9)
                music.Play(track);
            else
                music.Stop(false);
        } else {
            int track = options->music;
            if (track != music.Track())
                music.Play(track);
            else
                music.Play(-1);
        }
    } else {
        music.StopNow();
    }
    music.Process();
    ui->Begin2D();
    DrawMainMenu();
    switch (page) {
    case 0:
        DrawGameOptions();
        break;
    case 1:
        DrawInterfaceOptions();
        break;
    case 2:
        DrawSoundOptions();
        break;
    }
    if (saving) {
        saving--;
        note.Init(UI(), VIVect2I(0, 0), VIVect2I(window.middle), 400, 3, 0);
        note.Open(true);
        note.Draw();
        note.TextBox(UI()->GetString(0x64F), 40, 0, note.Width() - 80, 3, VIUICOLOR_NORMAL, 8);
        if (saving == 0)
            SaveAndExit();
    }
    if (saveFailed) {
        note.Init(UI(), VIVect2I(0, 0), VIVect2I(window.middle), 440, 6, 0);
        note.Open(true);
        note.Draw();
        note.TextBox(UI()->GetString(0x650), 40, 0, note.Width() - 80, 4, VIUICOLOR_NORMAL, 8);
        note.TextBox(note.T("|qOk|w"), 40, 5, note.Width() - 80, 1, VIUICOLOR_NORMAL, 8);
    }
    ui->End2D();
}

void VIWndOptions::DrawInterfaceOptions()
{
    VIGameOptions *options = VIGetGameOptions();

    switch (item) {
    case 0:
        help = 10;
        break;
    case 1:
        help = 0;
        break;
    case 2:
        help = 1;
        break;
    case 3:
        help = 6;
        break;
    case 4:
        help = 11;
        break;
    }
    pageWindow.Draw();
    pageWindow.TextBox(pageWindow.T("Auto Attack"), 40, 1, pageWindow.Width() - 80, 1, item == 0 ? VIUICOLOR_SELECTED : VIUICOLOR_NORMAL, 0);
    pageWindow.TextBox(UI()->GetString(0x2EB), 40, 2, pageWindow.Width() - 80, 1, item == 1 ? VIUICOLOR_SELECTED : VIUICOLOR_NORMAL, 0);
    pageWindow.TextBox(UI()->GetString(0x2F0), 40, 3, pageWindow.Width() - 80, 1, item == 2 ? VIUICOLOR_SELECTED : VIUICOLOR_NORMAL, 0);
    pageWindow.TextBox(UI()->GetString(0x31A), 40, 4, pageWindow.Width() - 80, 1, item == 3 ? VIUICOLOR_SELECTED : VIUICOLOR_NORMAL, 0);
    if (VIGetFeatureFlags() & 0x200)
        pageWindow.TextBox(UI()->GetString(0x644), 40, 5, pageWindow.Width() - 80, 1, item == 4 ? VIUICOLOR_SELECTED : VIUICOLOR_NORMAL, 0);
    pageWindow.TickR(36, item + 1, true);

    pageWindow.DrawFrame(pageWindow.Width() - 176, 1, 132, 1, item == 0 ? 0x60 : 0x40);
    pageWindow.TextBox(sOnOffText[autoAttack], pageWindow.Width() - 176, 1, 132, 1, VIUICOLOR_NORMAL, 8);
    pageWindow.DrawFrame(pageWindow.Width() - 176, 2, 132, 1, item == 1 ? 0x60 : 0x40);
    pageWindow.TextBox(sCameraTypeText[options->CameraType()], pageWindow.Width() - 176, 2, 132, 1, VIUICOLOR_NORMAL, 8);
    pageWindow.DrawFrame(pageWindow.Width() - 176, 3, 132, 1, item == 2 ? 0x60 : 0x40);
    pageWindow.TextBox(sCameraAxisText[options->CameraAxis()], pageWindow.Width() - 176, 3, 132, 1, VIUICOLOR_NORMAL, 8);
    pageWindow.DrawFrame(pageWindow.Width() - 176, 4, 132, 1, item == 3 ? 0x60 : 0x40);
    pageWindow.TextBox(sCompactKeyboardText[options->CompactKeyboard()], pageWindow.Width() - 176, 4, 132, 1, VIUICOLOR_NORMAL, 8);
    if (VIGetFeatureFlags() & 0x200) {
        pageWindow.DrawFrame(pageWindow.Width() - 176, 5, 132, 1, item == 4 ? 0x60 : 0x40);
        pageWindow.TextBox(sOnOffText[setting97], pageWindow.Width() - 176, 5, 132, 1, VIUICOLOR_NORMAL, 8);
    }

    unsigned short text[256];
    VIString::str8to16(text, 512, "|t ");
    VIString::strcat16(text, 512, UI()->GetString(0x2EE));
    if (VIGetFeatureFlags() & 0x200)
        pageWindow.Text(text, 40, 7, VIUICOLOR_NORMAL, 0);
    else
        pageWindow.Text(text, 40, 6, VIUICOLOR_NORMAL, 0);
}
