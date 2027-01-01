// VIRaster: text, a fan of four vertices for every letter.
#include "vimath.h"
#include "vicontainers.h"
#include "vicolor.h"
#include "viraster_types.h"
#include "virfont.h"
#define VIRASTER_INLINE_VERTICES
#include "viraster.h"

class VIRaster;

int VIRaster::DrawString(int index, const VIVect2I &at, const VIColor32F &newColor, const char *text)
{
    VIVect2I min;
    VIVect2I max;
    VIRFont *font = fonts[index];
    int count = font->Cache(*this, text, 256, letters);
    if (count < 0)
        return -1;
    if (AddMaterial(font->material, &dmaTag) < 0)
        return -1;
    min = at;
    max = min;
    max[1] += font->height;
    for (int i = 0; i < count; i++) {
        BeginTriFan();
        int image = font->chars[letters[i]].slot;
        Color(newColor);
        max[0] = min[0] + font->chars[letters[i]].width;
        UV(font->slots[image].corners[0]);
        Vertex(min);
        UV(font->slots[image].corners[1]);
        Vertex(VIVect2I(max[0], min[1]));
        UV(font->slots[image].corners[2]);
        Vertex(max);
        UV(font->slots[image].corners[3]);
        Vertex(VIVect2I(min[0], max[1]));
        EndTriFan();
        min[0] = max[0] + 1;
    }
    return 0;
}

int VIRaster::DrawString(int index, const VIVect2I &at, const VIColor32F &newColor, const unsigned short *text)
{
    VIVect2I min;
    VIVect2I max;
    VIRFont *font = fonts[index];
    int count = font->Cache(*this, text, 256, letters);
    if (count < 0)
        return -1;
    if (AddMaterial(font->material, &dmaTag) < 0)
        return -1;
    min = at;
    max = min;
    max[1] += font->height;
    for (int i = 0; i < count; i++) {
        BeginTriFan();
        int image = font->chars[letters[i]].slot;
        Color(newColor);
        max[0] = min[0] + font->chars[letters[i]].width;
        UV(font->slots[image].corners[0]);
        Vertex(min);
        UV(font->slots[image].corners[1]);
        Vertex(VIVect2I(max[0], min[1]));
        UV(font->slots[image].corners[2]);
        Vertex(max);
        UV(font->slots[image].corners[3]);
        Vertex(VIVect2I(min[0], max[1]));
        EndTriFan();
        min[0] = max[0] + 1;
    }
    return 0;
}

// 228/237: the registers in the loop over the widths.
int VIRaster::DrawCenteredString(int index, const VIVect2I &at, const VIColor32F &newColor, const char *text, unsigned int how)
{
    VIVect2I min;
    VIVect2I max;
    VIRFont *font = fonts[index];
    int count = font->Cache(*this, text, 256, letters);
    if (count < 0)
        return -1;
    if (AddMaterial(font->material, &dmaTag) < 0)
        return -1;
    int i;
    int letter;
    int width = 0;
    for (i = 0; i < count; i++) {
        letter = letters[i];
        width += font->chars[letter].width + 1;
    }
    min = at;
    switch (how) {
    case 1:
        min[1] -= font->height >> 1;
        break;
    case 2:
        min[0] -= width >> 1;
        break;
    case 0:
    case 3:
        min[0] -= width >> 1;
        min[1] -= font->height >> 1;
        break;
    default:
        return -1;
    }
    max = min;
    max[1] += font->height;
    for (i = 0; i < count; i++) {
        BeginTriFan();
        letter = letters[i];
        int image = font->chars[letter].slot;
        Color(newColor);
        max[0] = min[0] + font->chars[letters[i]].width;
        UV(font->slots[image].corners[0]);
        Vertex(min);
        UV(font->slots[image].corners[1]);
        Vertex(VIVect2I(max[0], min[1]));
        UV(font->slots[image].corners[2]);
        Vertex(max);
        UV(font->slots[image].corners[3]);
        Vertex(VIVect2I(min[0], max[1]));
        EndTriFan();
        min[0] = max[0] + 1;
    }
    return 0;
}

// As the one above.
int VIRaster::DrawCenteredString(int index, const VIVect2I &at, const VIColor32F &newColor, const unsigned short *text, unsigned int how)
{
    VIVect2I min;
    VIVect2I max;
    VIRFont *font = fonts[index];
    int count = font->Cache(*this, text, 256, letters);
    if (count < 0)
        return -1;
    if (AddMaterial(font->material, &dmaTag) < 0)
        return -1;
    int i;
    int letter;
    int width = 0;
    for (i = 0; i < count; i++) {
        letter = letters[i];
        width += font->chars[letter].width + 1;
    }
    min = at;
    switch (how) {
    case 1:
        min[1] -= font->height >> 1;
        break;
    case 2:
        min[0] -= width >> 1;
        break;
    case 0:
    case 3:
        min[0] -= width >> 1;
        min[1] -= font->height >> 1;
        break;
    default:
        return -1;
    }
    max = min;
    max[1] += font->height;
    for (i = 0; i < count; i++) {
        BeginTriFan();
        letter = letters[i];
        int image = font->chars[letter].slot;
        Color(newColor);
        max[0] = min[0] + font->chars[letters[i]].width;
        UV(font->slots[image].corners[0]);
        Vertex(min);
        UV(font->slots[image].corners[1]);
        Vertex(VIVect2I(max[0], min[1]));
        UV(font->slots[image].corners[2]);
        Vertex(max);
        UV(font->slots[image].corners[3]);
        Vertex(VIVect2I(min[0], max[1]));
        EndTriFan();
        min[0] = max[0] + 1;
    }
    return 0;
}
