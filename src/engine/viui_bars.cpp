// VIUI: bars with a text in them, and filled rectangles.
#include "viui.h"
#include "vistring.h"
#include "viraster_class.h"

int VIUI::BlitBar(const char *text, VIColor32F color, VIVect2I at, VIUITexId left, VIUITexId middle, int width, VIAlphaBlendMode mode, float alpha, unsigned int flags, int shadow)
{
    unsigned short wide[256];
    VIString::str8to16(wide, sizeof(wide), text);
    return BlitBar(wide, color, at, left, middle, width, mode, alpha, flags, shadow);
}

int VIUI::BlitBar(unsigned short text, VIColor32F color, VIVect2I at, VIUITexId left, VIUITexId middle, int width, VIAlphaBlendMode mode, float alpha, unsigned int flags, int shadow)
{
    return BlitBar(strings.GetString(text, language), color, at, left, middle, width, mode, alpha, flags, shadow);
}

int VIUI::BlitBar(const char *text, VIColor32F color, VIVect2I at, VIUITexId left, VIUITexId right, VIUITexId middle, int width, VIAlphaBlendMode mode, float alpha, unsigned int flags, int shadow)
{
    unsigned short wide[256];
    VIString::str8to16(wide, sizeof(wide), text);
    return BlitBar(wide, color, at, left, right, middle, width, mode, alpha, flags, shadow);
}

int VIUI::BlitBar(unsigned short text, VIColor32F color, VIVect2I at, VIUITexId left, VIUITexId right, VIUITexId middle, int width, VIAlphaBlendMode mode, float alpha, unsigned int flags, int shadow)
{
    return BlitBar(strings.GetString(text, language), color, at, left, right, middle, width, mode, alpha, flags, shadow);
}
