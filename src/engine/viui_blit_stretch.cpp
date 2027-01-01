// VIUI: pictures that are stretched, cut out or repeated.
#include "viui.h"
#include "vistring.h"
#include "vidictionary.h"
#include "viraster_class.h"

enum VIUIIcon {};

VIUITexture *GetUITexture(VIUITexId texture);
unsigned int VIHashResourceID_Icon(const char *name);

int VIUI::StretchBlitEx(VIUITexId texture, VIVect2I at, VIVect2I size, VIAlphaBlendMode mode, float alpha)
{
    char name[64];
    VIUITexture *t = GetUITexture(texture);
    if (!t)
        return -1;
    VIVect2I from(t->at.x, t->at.y);
    VIVect2I fromSize(t->size.x, t->size.y);
    name[0] = 0;
    VIString::str16to8(name, sizeof(name), textures.GetString(t->name, language));
    int index = -1;
    VIResourceType type;
    if (!dictionary->Find(VIHashResourceID_Icon(name), type, index))
        return -1;
    return raster->StretchBlit(index, 0, at, size, from, fromSize, mode, alpha);
}

int VIUI::Blit(int name, VIVect2I at, VIVect2I from, VIVect2I size, VIAlphaBlendMode mode, float alpha, unsigned int flags)
{
    int index = -1;
    VIResourceType type;
    if (!dictionary->Find(name, type, index))
        return -1;
    raster->Blit(index, flags, at, size, from, mode, alpha);
    return 0;
}

// A bar with studs on it at equal distances.
int VIUI::BlitStuddedHorz(VIVect2I at, VIUITexId bar, VIUITexId stud, int width, int studs, VIAlphaBlendMode mode, float alpha, unsigned int flags)
{
    VIVect2I to(at);
    if (width <= 0)
        return 0;
    BlitHorz(at, bar, width, mode, alpha, flags);
    VIUITexture *t = GetUITexture(stud);
    if (!t)
        return -1;
    int step = width / (studs + 1) - t->size.x / 2;
    for (int i = 0; i < studs; i++) {
        to.x += step;
        BlitEx(stud, to, mode, alpha, flags);
    }
    return 0;
}
