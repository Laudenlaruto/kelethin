// VIGUIDialog::Render: the window with its text.
#include "vistation.h"

extern "C" void *memset(void *to, int value, __SIZE_TYPE__ size);

void VIGUIDialog::Render()
{
    if (!renderer)
        return;
    VIStation *station = (VIStation *)renderer->GetAppPtr();
    if (!station)
        return;
    VIUI &ui = station->ui;
    ui.Begin2D();
    if (window.IsOpening() || window.IsOpen()) {
        window.Draw();
        VIVect2I end = window.End();
        float amount = -1.0f;
        if (lines >= 8)
            amount = (float)scroll / (float)(lines - 7);
        if (++ticks > 120)
            ticks = 0;
        window.DrawFrameVScroll(20, 0, 360, 9, amount);
        if (text[0]) {
            unsigned short shown[1027];
            memset(shown, 0, sizeof(shown));
            if (waiting) {
                if (ticks < 30)
                    VIString::snprintf16(shown, sizeof(shown), text);
                else if (ticks < 60)
                    VIString::snprintf16(shown, sizeof(shown), "%S.", text);
                else if (ticks < 90)
                    VIString::snprintf16(shown, sizeof(shown), "%S..", text);
                else
                    VIString::snprintf16(shown, sizeof(shown), "%S...", text);
            } else {
                VIString::snprintf16(shown, sizeof(shown), text, "", "", "", "");
            }
            window.TextBox(shown, 20, 1, 370, 7, VIColor32F(0.0f, 0.0f, 0.0f, 1.0f), scroll << 24);
        }
        if (!question)
            window.Text(window.T("|x Continue"), 153, 10, VIColor32F(0.0f, 0.0f, 0.0f, 1.0f), 0);
        else
            window.Text(window.T("|c Cancel"), 153, 10, VIColor32F(0.0f, 0.0f, 0.0f, 1.0f), 0);
    }
    ui.End2D();
}
