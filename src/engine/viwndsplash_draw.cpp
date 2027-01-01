// VIWndSplash::OnDrawSelf: the title screen.
#include "visetup.h"

extern "C" int VIHashResourceID(const char *name);

VIWnd *McErrWnd();

void VIWndSplash::OnDrawSelf()
{
    static int wasConnected;
    VISetup *setup = (VISetup *)GetAppPtr();
    VIUI *ui = UI();
    VIColor32F white(1.0f, 1.0f, 1.0f, 1.0f);
    VIColor32F yellow(1.0f, 1.0f, 0.0f, 1.0f);
    VIVect2I at;
    int connected = setup->pad.state;

    if (!connected && wasConnected) {
        connect.EndConnect();
        connect.SetVisible(false);
        if (mFocus == McErrWnd()) {
            OnMessage(McErrWnd(), 0x1102, 0, 0);
            OnMessage(McErrWnd(), 0x1106, 10, 0);
        }
        message.Setup(UI()->GetString(0x2FF), UI()->GetString(0x746), VIMESSAGEPROMPT_NONE, VIVect2I(320, 246), 400);
        message.SetVisible(true);
        SetFocus(&message, true);
    }
    wasConnected = connected;
    if (mFocus != this)
        window.ResetTickPulse();
    if (noController) {
        message.Setup(UI()->GetString(0x110), UI()->GetString(0x329), VIMESSAGEPROMPT_NONE, VIVect2I(320, 246), 320);
        message.SetVisible(true);
        SetFocus(&message, true);
        noController = 0;
        newController = 0;
    } else if (newController) {
        message.Setup(UI()->GetString(0x110), UI()->GetString(0x328), VIMESSAGEPROMPT_NONE, VIVect2I(320, 246), 320);
        message.SetVisible(true);
        SetFocus(&message, true);
        noController = 0;
        newController = 0;
    }
    if (child) {
        RemoveChild(child);
        child = 0;
    }
    drawn = 1;
    VIFont &font = ui->font;
    ui->Begin2D();
    ui->Blit(VIHashResourceID("c:\\tmp\\srs\\conbk00.tga"), VIVect2I(0, 0), VIALPHABLEND_NONE, 1.0f, 0);
    ui->Blit(VIHashResourceID("c:\\tmp\\srs\\conbk10.tga"), VIVect2I(320, 0), VIALPHABLEND_NONE, 1.0f, 0);
    VIColor32 color(255, 226, 97);
    font.SetTextColor(color);
    font.DrawString(ui->raster, ui->dictionary, ui->GetString(0xD9), 265, 378);
    ui->BlitEx((VIUITexId)0xB0, VIVect2I(237, 380), VIALPHABLEND_NONE, 1.0f, 0);
    font.DrawString(ui->raster, ui->dictionary, ui->GetString(0xD4), 356, 378);
    ui->BlitEx((VIUITexId)0xAD, VIVect2I(328, 380), VIALPHABLEND_NONE, 1.0f, 0);
    int half = window.Width() / 2;
    int columns[5] = { 0, half, half * 2, half * 3, half * 4 };
    unsigned short text[256];
    if (item == 0)
        VIString::str8to16(text, 512, "|q");
    else
        text[0] = 0;
    VIString::strcat16(text, 512, UI()->GetString(0x316));
    if (item == 0)
        VIString::strcat16(text, 512, "|w");
    window.TextBox(text, -320, 0, 640, 1, item == 0 ? yellow : white, 9);
    if (item == 1)
        VIString::str8to16(text, 512, "|q");
    else
        text[0] = 0;
    VIString::strcat16(text, 512, UI()->GetString(0x663));
    if (item == 1)
        VIString::strcat16(text, 512, "|w");
    window.TextBox(text, -320, 1, 640, 1, item == 1 ? yellow : white, 9);
    if (play == 2) {
        play = 0;
        SelectPlay();
    }
    ui->End2D();
}
