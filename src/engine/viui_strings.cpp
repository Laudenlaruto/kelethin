// VIUI: strings with a shadow.
#include "vifont.h"
#include "viuiwindow.h"

int VIUI::DrawStringEx(const char *text, int x, int y, VIColor32F color, int shadow)
{
    VIColor32F old = font.color;
    if (shadow) {
        VIColor32F black(0.0f, 0.0f, 0.0f, color.a);
        font.SetTextColor(black);
        font.DrawString(raster, dictionary, text, x + 2, y + 2);
    }
    font.SetTextColor(color);
    font.DrawString(raster, dictionary, text, x, y);
    font.SetTextColor(old);
    return 0;
}

int VIUI::DrawStringEx(const unsigned short *text, int x, int y, VIColor32F color, int shadow)
{
    VIColor32F old = font.color;
    if (shadow) {
        VIColor32F black(0.0f, 0.0f, 0.0f, color.a);
        font.SetTextColor(black);
        font.DrawString(raster, dictionary, text, x + 2, y + 2);
    }
    font.SetTextColor(color);
    font.DrawString(raster, dictionary, text, x, y);
    font.SetTextColor(old);
    return 0;
}

int VIUI::DrawCenteredStringEx(const char *text, int x, int y, VIColor32F color, unsigned int width, int shadow)
{
    VIColor32F old = font.color;
    if (shadow) {
        VIColor32F black(0.0f, 0.0f, 0.0f, color.a);
        font.SetTextColor(black);
        font.DrawCenteredString(raster, dictionary, text, x + 2, y + 2, width);
    }
    font.SetTextColor(color);
    font.DrawCenteredString(raster, dictionary, text, x, y, width);
    font.SetTextColor(old);
    return 0;
}

int VIUI::DrawCenteredStringEx(const unsigned short *text, int x, int y, VIColor32F color, unsigned int width, int shadow)
{
    VIColor32F old = font.color;
    if (shadow) {
        VIColor32F black(0.0f, 0.0f, 0.0f, color.a);
        font.SetTextColor(black);
        font.DrawCenteredString(raster, dictionary, text, x + 2, y + 2, width);
    }
    font.SetTextColor(color);
    font.DrawCenteredString(raster, dictionary, text, x, y, width);
    font.SetTextColor(old);
    return 0;
}
