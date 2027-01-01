// VIUI: a text in its own colour, with a shadow if it is wanted.
#include "viui.h"

int VIUI::DrawStringEx(unsigned short id, int x, int y, VIColor32F color, int shadow)
{
    VIColor32F old = font.color;
    if (shadow) {
        VIColor32F black(0.0f, 0.0f, 0.0f, color.a);
        font.SetTextColor(black);
        Print(x + 2, y + 2, GetString(id));
    }
    font.SetTextColor(color);
    Print(x, y, GetString(id));
    font.SetTextColor(old);
    return 0;
}

int VIUI::DrawCenteredStringEx(unsigned short id, int x, int y, VIColor32F color, unsigned int width, int shadow)
{
    VIColor32F old = font.color;
    if (shadow) {
        VIColor32F black(0.0f, 0.0f, 0.0f, color.a);
        font.SetTextColor(black);
        PrintCentered(x + 2, y + 2, GetString(id), width);
    }
    font.SetTextColor(color);
    PrintCentered(x, y, GetString(id), width);
    font.SetTextColor(old);
    return 0;
}
