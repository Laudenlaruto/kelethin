// VIWndMessage: a text in a window with one or two answers below it.
#include "viwndmessage.h"

void VIWndMessage::Setup(const unsigned short *newTitle, const unsigned short *newText, VIMESSAGEPROMPT newPrompt, const VIVect2I &newAt, int newWidth)
{
    VIString::strcpy16(title, sizeof(title), newTitle);
    VIString::strcpy16(text, sizeof(text), newText);
    prompt = newPrompt;
    at = newAt;
    width = newWidth;
    window.Init(mUI, VIVect2I(0, 0), at, newWidth, 20, 0);
    rows = window.CountLines(text, newWidth - 80) + 3;
    selection = 0;
}

void VIWndMessage::OnKeyDown(int key)
{
    switch (key) {
    case 136:
        if (selection > 0) {
            selection--;
            window.ResetTickPulse();
            mUI->SoundPlay(VIUISOUND_KEY);
            return;
        }
        break;
    case 137:
        if (selection < (prompt ? 1 : 0)) {
            selection++;
            window.ResetTickPulse();
            mUI->SoundPlay(VIUISOUND_KEY);
            return;
        }
        break;
    case 134:
        SetVisible(false);
        parent->OnMessage(this, 307, selection, 0);
        if (!prompt) {
            mUI->SoundPlay(VIUISOUND_OK);
            return;
        }
        mUI->SoundPlay(selection ? VIUISOUND_BACK : VIUISOUND_OK);
        break;
    }
}

// `line` is not used: retail's frame is 0x240 (0x010C0F20) and nothing touches sp+16 to sp+527.
void VIWndMessage::OnDrawSelf()
{
    VIUI *ui = UI();
    ui->Begin2D();
    int columns[2];
    unsigned short line[256];
    int third = window.Width() / 3;
    columns[0] = third;
    columns[1] = third * 2;
    window.Draw();
    window.TextBox(text, 40, 1, window.Width() - 80, rows - 2, VIUICOLOR_NORMAL, 8);
    switch (prompt) {
    case 0:
        window.TextBox(PromptText(UI()->GetString(786), 1), 0, rows - 1, window.Width(), 1, VIUICOLOR_NORMAL, 8);
        break;
    case 1:
        window.TextBox(PromptText(UI()->GetString(786), selection == 0), columns[0] - 100, rows - 1, 200, 1, VIUICOLOR_NORMAL, 8);
        window.TextBox(PromptText(UI()->GetString(753), selection == 1), columns[1] - 100, rows - 1, 200, 1, VIUICOLOR_NORMAL, 8);
        break;
    case 2:
        window.TextBox(PromptText(UI()->GetString(21), selection == 0), columns[0] - 100, rows - 1, 200, 1, VIUICOLOR_NORMAL, 8);
        window.TextBox(PromptText(UI()->GetString(22), selection == 1), columns[1] - 100, rows - 1, 200, 1, VIUICOLOR_NORMAL, 8);
        break;
    }
    ui->End2D();
}

void VIWndMessage::Setup(const char *newTitle, const char *newText, VIMESSAGEPROMPT newPrompt, const VIVect2I &newAt, int newWidth)
{
    unsigned short buffer[256];
    VIString::str8to16(buffer, sizeof(buffer), newText);
    Setup(newTitle, buffer, newPrompt, newAt, newWidth);
}
