// VIWndReadMessage::OnDrawSelf: the message with its scroll bar.
#include "viwndmessage.h"

void VIWndReadMessage::OnDrawSelf()
{
    VIUI *ui = UI();
    unsigned short prompt[256];
    ui->Begin2D();
    window.Draw();
    if (changed) {
        rows = window.CountLines(text, 360);
        topRow = 0;
        changed = 0;
    }
    float amount;
    if (rows <= 7)
        amount = -1.0f;
    else
        amount = (float)topRow / (float)(rows - 7);
    window.DrawFrameVScroll(40, 1, window.Width() - 80, 7, amount);
    window.TextBox(text, 40, 1, window.Width() - 80, 7, VIUICOLOR_NORMAL, topRow << 24);
    VIString::str8to16(prompt, sizeof(prompt), "|t ");
    VIString::strcat16(prompt, sizeof(prompt), UI()->GetString(750));
    window.Text(prompt, 40, 9, VIUICOLOR_NORMAL, 0);
    ui->End2D();
}
