// VIWndOptions: its keys and messages, changing the options, and three of its pages.
#include "vigameoptions.h"
#include "viwndoptions.h"
#include "visounddevice.h"

static inline float smaller(float a, float b) { if (a < b) return a; return b; }
static inline float larger(float a, float b) { if (a >= b) return a; return b; }

VIGameOptions *VIGetGameOptions();
unsigned int VIGetFeatureFlags();
VIWnd *McErrWnd();

extern const unsigned short *sBattleMusicText[10];
extern const unsigned short *sSoundOutputText[2];
extern const unsigned short *sOnOffText[2];

void VIWndOptions::OnKeyDown(int key)
{
    VIGameOptions *options = VIGetGameOptions();
    if (noCard || saving)
        return;
    if (saveFailed) {
        if (key == 13 || key == 134) {
            saving = 0;
            saveFailed = 0;
        }
        return;
    }
    switch (key) {
    case 19:
    case 138:
        Prev();
        break;
    case 20:
    case 139:
        Next();
        break;
    case 17:
    case 136:
        Decrement();
        break;
    case 18:
    case 137:
        Increment();
        break;
    case 13:
    case 134:
        if (Select() == 1) {
            message.Setup(UI()->GetString(1633), UI()->GetString(1634), (VIMESSAGEPROMPT)2, window.Middle(), 300);
            message.SetVisible(true);
            SetFocus(&message, true);
        }
        break;
    case 27:
    case 132:
        if (Back() == 1) {
            options->SetCameraType(oldCameraType);
            options->cameraAxis = oldCameraAxis;
            options->music = oldMusic;
            options->output = oldOutput;
            options->musicVolume = oldMusicVolume;
            options->effectVolume = oldEffectVolume;
            options->compactKeyboard = oldCompactKeyboard;
            options->unknown92 = !oldSetting92;
            UI()->soundDevice->SetSoundClassVolume(VISOUNDCLASS_EFFECT, options->musicVolume);
            UI()->soundDevice->SetSoundClassVolume(VISOUNDCLASS_MUSIC, options->effectVolume);
            SetVisible(false);
            SetFocus(parent, true);
        }
        break;
    }
}

void VIWndOptions::OnMessage(VIWnd *from, int message, ptrint value, ptrint extra)
{
    VIGameOptions *options = VIGetGameOptions();
    switch (message) {
    case 295:
        if ((VIWnd *)extra == this && (VIWnd *)value != McErrWnd() && (VIWnd *)value != &this->message) {
            window.Close(true);
            window.Init(UI(), VIVect2I(0, 0), VIVect2I(320, 246), 300, 7, 0);
            window.Open(false);
            window.SetTitle(UI()->GetString(788));
            this->message.SetVisible(false);
            oldCameraType = options->cameraType;
            oldCameraAxis = options->cameraAxis;
            oldMusic = options->music;
            oldOutput = options->output;
            oldMusicVolume = options->musicVolume;
            oldEffectVolume = options->effectVolume;
            oldCompactKeyboard = options->compactKeyboard;
            oldSetting92 = !options->unknown92;
            setting93 = !options->unknown93;
            setting94 = !options->unknown94;
            autoAttack = options->autoAttack;
            setting97 = options->unknown97;
            cursor = 0;
            page = -1;
            help = -1;
            noCard = 0;
            saving = 0;
            saveFailed = 0;
            if (child) {
                RemoveChild(child);
                child = 0;
            }
        }
        if ((VIWnd *)value == this && (VIWnd *)extra != McErrWnd())
            music.Unload();
        break;
    case 307:
        SetFocus(this, true);
        if (from == &this->message && value == 0) {
            options->unknown93 = !setting93;
            options->unknown94 = !setting94;
            options->autoAttack = autoAttack;
            options->unknown97 = setting97;
            saving = 4;
        }
        break;
    case 0x1104:
        SetFocus(from, true);
        break;
    case 0x1100:
        AddChild(from);
        child = McErrWnd();
        break;
    case 0x1102:
        child = from;
        break;
    case 0x1106:
        SetFocus(this, true);
        noCard = 0;
        switch (value) {
        case 0:
            SetVisible(false);
            SetFocus(parent, true);
            break;
        case 1:
            saving = 4;
            break;
        }
        break;
    case 259:
        break;
    default:
        VIWnd::OnMessage(from, message, value, extra);
        break;
    }
}

void VIWndOptions::Next()
{
    if (page == -1) {
        if (cursor < 3) {
            cursor++;
            window.ResetTickPulse();
            UI()->SoundPlay(VIUISOUND_KEY);
        } else {
            UI()->SoundPlay(VIUISOUND_NO);
        }
    } else {
        int last[3] = { 2, 3, 3 };
        if (VIGetFeatureFlags() & 0x100)
            last[1] = 4;
        if (item < last[page]) {
            item++;
            window.ResetTickPulse();
            UI()->SoundPlay(VIUISOUND_KEY);
        } else {
            UI()->SoundPlay(VIUISOUND_NO);
        }
    }
}

void VIWndOptions::Decrement()
{
    VIGameOptions *options = VIGetGameOptions();
    int tracks = VIGetFeatureFlags() & 0x100 ? 10 : 3;
    switch (help) {
    case 0:
        options->cameraType = options->cameraType != 1;
        UI()->SoundPlay(VIUISOUND_KEY);
        break;
    case 1:
        options->cameraAxis = !options->cameraAxis;
        UI()->SoundPlay(VIUISOUND_KEY);
        break;
    case 2:
        options->music = (options->music + tracks - 1) % tracks;
        UI()->SoundPlay(VIUISOUND_KEY);
        break;
    case 3:
        if (options->musicVolume > 0.0f) {
            options->musicVolume = larger(options->musicVolume - 0.1f, 0.0f);
            UI()->SoundPlay(VIUISOUND_KEY);
        } else {
            UI()->SoundPlay(VIUISOUND_NO);
        }
        UI()->soundDevice->SetSoundClassVolume(VISOUNDCLASS_EFFECT, options->musicVolume);
        break;
    case 4:
        if (options->effectVolume > 0.0f) {
            options->effectVolume = larger(options->effectVolume - 0.1f, 0.0f);
            UI()->SoundPlay(VIUISOUND_KEY);
        } else {
            UI()->SoundPlay(VIUISOUND_NO);
        }
        UI()->soundDevice->SetSoundClassVolume(VISOUNDCLASS_MUSIC, options->effectVolume);
        break;
    case 5:
        options->output ^= 1;
        UI()->soundDevice->SetOutputMode(options->Output() != 0);
        UI()->SoundPlay(VIUISOUND_KEY);
        break;
    case 6:
        options->compactKeyboard ^= 1;
        UI()->SoundPlay(VIUISOUND_KEY);
        break;
    case 7:
        options->unknown92 = !options->unknown92;
        UI()->SoundPlay(VIUISOUND_KEY);
        break;
    case 8:
        setting93 ^= 1;
        UI()->SoundPlay(VIUISOUND_KEY);
        break;
    case 9:
        setting94 ^= 1;
        UI()->SoundPlay(VIUISOUND_KEY);
        break;
    case 10:
        autoAttack ^= 1;
        UI()->SoundPlay(VIUISOUND_KEY);
        break;
    case 11:
        setting97 ^= 1;
        UI()->SoundPlay(VIUISOUND_KEY);
        break;
    }
    if (options->musicVolume < 0.05f)
        options->musicVolume = 0.0f;
    if (options->effectVolume < 0.05f)
        options->effectVolume = 0.0f;
}

void VIWndOptions::Increment()
{
    VIGameOptions *options = VIGetGameOptions();
    int tracks = VIGetFeatureFlags() & 0x100 ? 10 : 3;
    switch (help) {
    case 0:
        options->cameraType = options->cameraType != 1;
        UI()->SoundPlay(VIUISOUND_KEY);
        break;
    case 1:
        options->cameraAxis = !options->cameraAxis;
        UI()->SoundPlay(VIUISOUND_KEY);
        break;
    case 2:
        options->music = (options->music + 1) % tracks;
        UI()->SoundPlay(VIUISOUND_KEY);
        break;
    case 3:
        if (options->musicVolume < 1.0f) {
            options->musicVolume = smaller(options->musicVolume + 0.1f, 1.0f);
            UI()->SoundPlay(VIUISOUND_KEY);
        } else {
            UI()->SoundPlay(VIUISOUND_NO);
        }
        UI()->soundDevice->SetSoundClassVolume(VISOUNDCLASS_EFFECT, options->musicVolume);
        break;
    case 4:
        if (options->effectVolume < 1.0f) {
            options->effectVolume = smaller(options->effectVolume + 0.1f, 1.0f);
            UI()->SoundPlay(VIUISOUND_KEY);
        } else {
            UI()->SoundPlay(VIUISOUND_NO);
        }
        UI()->soundDevice->SetSoundClassVolume(VISOUNDCLASS_MUSIC, options->effectVolume);
        break;
    case 5:
        options->output ^= 1;
        UI()->soundDevice->SetOutputMode(options->Output() != 0);
        UI()->SoundPlay(VIUISOUND_KEY);
        break;
    case 6:
        options->compactKeyboard ^= 1;
        UI()->SoundPlay(VIUISOUND_KEY);
        break;
    case 7:
        options->unknown92 = !options->unknown92;
        UI()->SoundPlay(VIUISOUND_KEY);
        break;
    case 8:
        setting93 ^= 1;
        UI()->SoundPlay(VIUISOUND_KEY);
        break;
    case 9:
        setting94 ^= 1;
        UI()->SoundPlay(VIUISOUND_KEY);
        break;
    case 10:
        autoAttack ^= 1;
        UI()->SoundPlay(VIUISOUND_KEY);
        break;
    case 11:
        setting97 ^= 1;
        UI()->SoundPlay(VIUISOUND_KEY);
        break;
    }
    if (options->musicVolume > 0.95f)
        options->musicVolume = 1.0f;
    if (options->effectVolume > 0.95f)
        options->effectVolume = 1.0f;
}

int VIWndOptions::Select()
{
    if (page == -1) {
        UI()->SoundPlay(VIUISOUND_BACK);
        item = 0;
        switch (cursor) {
        case 0:
            page = 0;
            pageWindow.Close(true);
            pageWindow.Init(UI(), VIVect2I(0, 0), window.Middle(), 440, 6, 0);
            pageWindow.Open(false);
            pageWindow.SetTitle("");
            break;
        case 1:
            page = 1;
            pageWindow.Close(true);
            if (VIGetFeatureFlags() & 0x200)
                pageWindow.Init(UI(), VIVect2I(0, 0), window.Middle(), 440, 8, 0);
            else
                pageWindow.Init(UI(), VIVect2I(0, 0), window.Middle(), 440, 7, 0);
            pageWindow.Open(false);
            pageWindow.SetTitle("");
            break;
        case 2:
            page = 2;
            pageWindow.Close(true);
            pageWindow.Init(UI(), VIVect2I(0, 0), window.Middle(), 440, 7, 0);
            pageWindow.Open(false);
            pageWindow.SetTitle("");
            break;
        case 3:
            return 1;
        }
    } else {
        UI()->SoundPlay(VIUISOUND_NO);
    }
    return 0;
}

void VIWndOptions::DrawMainMenu()
{
    unsigned short text[256];
    help = -1;
    window.Draw();
    if (cursor == 0)
        VIString::str8to16(text, sizeof(text), "|q");
    else
        text[0] = 0;
    VIString::strcat16(text, sizeof(text), UI()->GetString(773));
    if (cursor == 0)
        VIString::strcat16(text, sizeof(text), "|w");
    window.TextBox(text, 40, 1, window.Width() - 80, 1, cursor == 0 ? VIUICOLOR_SELECTED : VIUICOLOR_NORMAL, 8);
    if (cursor == 1)
        VIString::str8to16(text, sizeof(text), "|q");
    else
        text[0] = 0;
    VIString::strcat16(text, sizeof(text), UI()->GetString(778));
    if (cursor == 1)
        VIString::strcat16(text, sizeof(text), "|w");
    window.TextBox(text, 40, 2, window.Width() - 80, 1, cursor == 1 ? VIUICOLOR_SELECTED : VIUICOLOR_NORMAL, 8);
    if (cursor == 2)
        VIString::str8to16(text, sizeof(text), "|q");
    else
        text[0] = 0;
    VIString::strcat16(text, sizeof(text), UI()->GetString(800));
    if (cursor == 2)
        VIString::strcat16(text, sizeof(text), "|w");
    window.TextBox(text, 40, 3, window.Width() - 80, 1, cursor == 2 ? VIUICOLOR_SELECTED : VIUICOLOR_NORMAL, 8);
    if (cursor == 3)
        VIString::str8to16(text, sizeof(text), "|q");
    else
        text[0] = 0;
    VIString::strcat16(text, sizeof(text), UI()->GetString(482));
    if (cursor == 3)
        VIString::strcat16(text, sizeof(text), "|w");
    window.TextBox(text, 40, 4, window.Width() - 80, 1, cursor == 3 ? VIUICOLOR_SELECTED : VIUICOLOR_NORMAL, 8);
    VIString::str8to16(text, sizeof(text), "|x ");
    VIString::strcat16(text, sizeof(text), UI()->GetString(212));
    VIString::strcat16(text, sizeof(text), "   |t ");
    VIString::strcat16(text, sizeof(text), UI()->GetString(753));
    window.Text(text, 40, 6, VIUICOLOR_NORMAL, 0);
}

void VIWndOptions::DrawGameOptions()
{
    VIGameOptions *options = VIGetGameOptions();
    switch (item) {
    case 0:
        help = 8;
        break;
    case 1:
        help = 9;
        break;
    case 2:
        help = 7;
        break;
    }
    pageWindow.Draw();
    pageWindow.TextBox(UI()->GetString(738), 40, 1, pageWindow.Width() - 80, 1, item == 0 ? VIUICOLOR_SELECTED : VIUICOLOR_NORMAL, 0);
    pageWindow.TextBox(UI()->GetString(739), 40, 2, pageWindow.Width() - 80, 1, item == 1 ? VIUICOLOR_SELECTED : VIUICOLOR_NORMAL, 0);
    pageWindow.TextBox(UI()->GetString(759), 40, 3, pageWindow.Width() - 80, 1, item == 2 ? VIUICOLOR_SELECTED : VIUICOLOR_NORMAL, 0);
    pageWindow.TickR(36, item + 1, true);
    pageWindow.DrawFrame(pageWindow.Width() - 176, 1, 132, 1, item == 0 ? 0x60 : 0x40);
    pageWindow.TextBox(sOnOffText[setting93], pageWindow.Width() - 176, 1, 132, 1, VIUICOLOR_NORMAL, 8);
    pageWindow.DrawFrame(pageWindow.Width() - 176, 2, 132, 1, item == 1 ? 0x60 : 0x40);
    pageWindow.TextBox(sOnOffText[setting94], pageWindow.Width() - 176, 2, 132, 1, VIUICOLOR_NORMAL, 8);
    pageWindow.DrawFrame(pageWindow.Width() - 176, 3, 132, 1, item == 2 ? 0x60 : 0x40);
    pageWindow.TextBox(sOnOffText[options->Setting92()], pageWindow.Width() - 176, 3, 132, 1, VIUICOLOR_NORMAL, 8);
    unsigned short text[256];
    VIString::str8to16(text, sizeof(text), "|t ");
    VIString::strcat16(text, sizeof(text), UI()->GetString(750));
    pageWindow.Text(text, 40, 5, VIUICOLOR_NORMAL, 0);
}

void VIWndOptions::DrawSoundOptions()
{
    VIGameOptions *options = VIGetGameOptions();
    switch (item) {
    case 0:
        help = 2;
        break;
    case 1:
        help = 3;
        break;
    case 2:
        help = 4;
        break;
    case 3:
        help = 5;
        break;
    }
    pageWindow.Draw();
    pageWindow.TextBox(UI()->GetString(751), 40, 1, pageWindow.Width() - 80, 1, item == 0 ? VIUICOLOR_SELECTED : VIUICOLOR_NORMAL, 0);
    pageWindow.TextBox(UI()->GetString(772), 40, 2, pageWindow.Width() - 80, 1, item == 1 ? VIUICOLOR_SELECTED : VIUICOLOR_NORMAL, 0);
    pageWindow.TextBox(UI()->GetString(782), 40, 3, pageWindow.Width() - 80, 1, item == 2 ? VIUICOLOR_SELECTED : VIUICOLOR_NORMAL, 0);
    pageWindow.TextBox(UI()->GetString(801), 40, 4, pageWindow.Width() - 80, 1, item == 3 ? VIUICOLOR_SELECTED : VIUICOLOR_NORMAL, 0);
    pageWindow.TickR(36, item + 1, true);
    pageWindow.DrawFrame(pageWindow.Width() - 176, 1, 132, 1, item == 0 ? 0x60 : 0x40);
    pageWindow.TextBox(sBattleMusicText[options->Music()], pageWindow.Width() - 176, 1, 132, 1, VIUICOLOR_NORMAL, 8);
    pageWindow.DrawHScroll(pageWindow.Width() - 180, 2, 140, options->musicVolume, item == 1 ? 0x20 : 0);
    pageWindow.DrawHScroll(pageWindow.Width() - 180, 3, 140, options->effectVolume, item == 2 ? 0x20 : 0);
    pageWindow.DrawFrame(pageWindow.Width() - 176, 4, 132, 1, item == 3 ? 0x60 : 0x40);
    pageWindow.TextBox(sSoundOutputText[options->Output()], pageWindow.Width() - 176, 4, 132, 1, VIUICOLOR_NORMAL, 8);
    unsigned short text[256];
    VIString::str8to16(text, sizeof(text), "|t ");
    VIString::strcat16(text, sizeof(text), UI()->GetString(750));
    pageWindow.Text(text, 40, 6, VIUICOLOR_NORMAL, 0);
}
