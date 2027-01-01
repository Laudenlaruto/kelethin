// VIUI: pictures by their number in the table, at their own size or a given one.
#include "viui.h"
#include "vistring.h"
#include "vidictionary.h"
#include "viraster_class.h"

VIUITexture *GetUITexture(VIUITexId texture);
unsigned int VIHashResourceID_Icon(const char *name);

// The one in viui_blit_stretch.cpp again: retail expands it here.
inline int VIUI::Blit(int name, VIVect2I at, VIVect2I size, VIVect2I from, VIAlphaBlendMode mode, float alpha, unsigned int flags)
{
    int index = -1;
    VIResourceType type;
    if (!dictionary->Find(name, type, index))
        return -1;
    raster->Blit(index, flags, at, from, size, mode, alpha);
    return 0;
}

// 85/87, 98/100, 87/89 and 98/100: retail ends the name between the stores of the two numbers of the size.
int VIUI::Blit(VIUITexId texture, VIVect2I at)
{
    char name[64];
    VIUITexture *t = GetUITexture(texture);
    if (!t)
        return -1;
    VIVect2I from(t->at.x, t->at.y);
    VIVect2I extent(t->size.x, t->size.y);
    name[0] = 0;
    VIString::str16to8(name, sizeof(name), textures.GetString(t->name, language));
    return Blit(VIHashResourceID_Icon(name), at, extent, from, t->mode, t->alpha, t->flags);
}

// -1 for the size of the picture.
int VIUI::Blit(VIUITexId texture, VIVect2I at, VIVect2I size)
{
    char name[64];
    VIUITexture *t = GetUITexture(texture);
    if (!t)
        return -1;
    VIVect2I extent;
    VIVect2I from(t->at.x, t->at.y);
    extent.x = size.x == -1 ? t->size.x : size.x;
    extent.y = size.y == -1 ? t->size.y : size.y;
    name[0] = 0;
    VIString::str16to8(name, sizeof(name), textures.GetString(t->name, language));
    return Blit(VIHashResourceID_Icon(name), at, extent, from, t->mode, t->alpha, t->flags);
}

int VIUI::BlitEx(VIUITexId texture, VIVect2I at, VIAlphaBlendMode mode, float alpha, unsigned int flags)
{
    char name[64];
    VIUITexture *t = GetUITexture(texture);
    if (!t)
        return -1;
    VIVect2I from(t->at.x, t->at.y);
    VIVect2I extent(t->size.x, t->size.y);
    name[0] = 0;
    VIString::str16to8(name, sizeof(name), textures.GetString(t->name, language));
    return Blit(VIHashResourceID_Icon(name), at, extent, from, mode, alpha, flags);
}

int VIUI::BlitEx(VIUITexId texture, VIVect2I at, VIVect2I size, VIAlphaBlendMode mode, float alpha, unsigned int flags)
{
    char name[64];
    VIUITexture *t = GetUITexture(texture);
    if (!t)
        return -1;
    VIVect2I extent;
    VIVect2I from(t->at.x, t->at.y);
    extent.x = size.x == -1 ? t->size.x : size.x;
    extent.y = size.y == -1 ? t->size.y : size.y;
    name[0] = 0;
    VIString::str16to8(name, sizeof(name), textures.GetString(t->name, language));
    return Blit(VIHashResourceID_Icon(name), at, extent, from, mode, alpha, flags);
}

// The icon between two caps.
int VIUI::BlitAbilityIcon(VIVect2I at, int active, VIAlphaBlendMode mode, float alpha)
{
    VIVect2I to(at);
    VIUITexture *left = GetUITexture((VIUITexId)77);
    if (!left)
        return -1;
    BlitEx((VIUITexId)77, to, mode, alpha, 0);
    VIUITexId icon = (VIUITexId)80;
    if (active)
        icon = (VIUITexId)79;
    VIUITexture *middle = GetUITexture(icon);
    if (!middle)
        return -1;
    to.x += left->size.x;
    BlitEx(icon, to, mode, alpha, 0);
    to.x += middle->size.x;
    BlitEx((VIUITexId)78, to, mode, alpha, 0);
    return 0;
}
