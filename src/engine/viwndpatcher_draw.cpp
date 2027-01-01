// VIWndPatcher::OnDrawSelf.
#include "viwndpatcher.h"

void VIWndPatcher::OnDrawSelf()
{
    VIUI *ui = UI();
    const unsigned short *status = 0;

    ui->Begin2D();
    DrawFakeSplashInterface();
    window.Init(UI(), VIVect2I(0, 0), VIVect2I(320, 246), 430, 8, 0);
    switch (state) {
    case -1:
        return;
    case 0:
        status = UI()->GetString(0x2F5);
        break;
    case 1:
        status = UI()->GetString(0x2F2);
        break;
    case 3:
        status = UI()->GetString(0x32C);
        break;
    case 4:
        status = UI()->GetString(0x2FC);
        window.Init(UI(), VIVect2I(0, 0), VIVect2I(320, 246), 430, 9, 0);
        window.Open(true);
        break;
    case 5:
        status = UI()->GetString(0x318);
        break;
    case 6:
        status = UI()->GetString(0x32E);
        break;
    case 2:
    case 7:
        status = UI()->GetString(0x300);
        break;
    }
    window.Draw();
    unsigned short text[512];
    static char dot;
    static char dot_delay;
    if (state == 4) {
        if (*readMessage.Message()) {
            window.Text(UI()->GetString(0x32D), 40, 5, selection == 0 ? VIUICOLOR_SELECTED : VIUICOLOR_NORMAL, 0);
        } else {
            VIString::str8to16(text, 1024, "|-");
            VIString::strcat16(text, 1024, UI()->GetString(0x32D));
            window.Text(text, 40, 5, VIUICOLOR_NORMAL, 0);
            selection = 1;
        }
        window.Text(restartRequired ? UI()->GetString(0x319) : UI()->GetString(0x316), 40, 6, selection == 1 ? VIUICOLOR_SELECTED : VIUICOLOR_NORMAL, 0);
        VIString::str8to16(text, 1024, "|x ");
        VIString::strcat16(text, 1024, UI()->GetString(0xD4));
        if (restartRequired) {
            VIString::strcat16(text, 1024, "   |-|t ");
            VIString::strcat16(text, 1024, UI()->GetString(0x2EE));
            window.Text(text, 40, 8, VIUICOLOR_NORMAL, 0);
        } else {
            VIString::strcat16(text, 1024, "   |t ");
            VIString::strcat16(text, 1024, UI()->GetString(0x2EE));
            window.Text(text, 40, 8, VIUICOLOR_NORMAL, 0);
        }
        window.TickR(36, selection + 5, true);
    } else {
        window.TextBox(UI()->GetString(0x2FB), 40, 5, window.Width() - 80, 2, VIUICOLOR_NORMAL, 8);
    }
    if (--dot_delay <= 0) {
        dot_delay = 15;
        if (++dot == 3)
            dot = 0;
    }
    if (status) {
        VIString::strcpy16(text, 1024, status);
        switch (state) {
        case 3:
        case 5:
        case 6:
            for (char i = 0; i < dot + 1; i++)
                VIString::strcat16(text, 1024, ".");
            break;
        }
        VIString::snprintf16(text, 1024, "%S %S", UI()->GetString(0x323), status);
    } else {
        VIString::snprintf16(text, 1024, "%S", UI()->GetString(0x323));
    }
    window.TextBox(text, 40, 1, window.Width() - 80, 2, VIUICOLOR_NORMAL, 0);
    window.DrawProgress(40, 3, window.Width() - 80, progress);
    if (state == 2) {
        VIUIWindow &box = this->box;
        box.Draw();
        box.TextBox(UI()->GetString(0x301), 40, 1, box.Width() - 80, 3, VIUICOLOR_NORMAL, 8);
        VIString::str8to16(text, 1024, "|x ");
        VIString::strcat16(text, 1024, UI()->GetString(0x319));
        box.Text(text, 40, 5, VIUICOLOR_NORMAL, 0);
    }
    if (state == 7) {
        VIUIWindow &box = this->box;
        box.Draw();
        box.TextBox(UI()->GetString(0x313), 40, 1, box.Width() - 80, 3, VIUICOLOR_NORMAL, 8);
        VIString::str8to16(text, 1024, "|x ");
        VIString::strcat16(text, 1024, UI()->GetString(0x319));
        box.Text(text, 40, 5, VIUICOLOR_NORMAL, 0);
    }
    if (failed) {
        failed = 0;
        quitting = 0;
        UI()->SoundPlay(VIUISOUND_ALERT);
        message.Setup(UI()->GetString(0x311), UI()->GetString(0x302), VIMESSAGEPROMPT_NONE, VIVect2I(window.middle), 500);
        message.SetVisible(true);
        SetFocus(&message, true);
    }
    ui->End2D();
}
