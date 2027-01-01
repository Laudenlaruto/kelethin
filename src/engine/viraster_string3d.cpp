// VIRaster::DrawCenteredString for a place in the world: text around the point of the screen where it appears.
#define VIVECT4_PROJECT
#include "vimath.h"
#include "vicontainers.h"
#include "vicolor.h"
#include "viraster_types.h"
#include "virfont.h"
#define VIRASTER_INLINE_VERTICES
#include "viraster.h"

class VIRaster;

// PC64: addresses in the PS2's scratchpad
#define VIEW (*(VIMatrix44 *)0x70000000)
#define SCREEN (*(VIMatrix44 *)0x70000040)

// a point of the screen, z as the matrices left it
inline int VIRaster::Vertex(int x, int y, float z)
{
    return Vertex(VIVect3((x - middleX + 0.5f) * scaleX, (y - middleY + 0.5f) * -scaleY, z));
}

int VIRaster::DrawCenteredString(int index, const VIVect3 &at, const VIColor32F &newColor, const char *text)
{
    VIVect2I min;
    VIVect2I max;
    VIVect2I place;
    VIVect4 point;
    VIRFont *font = fonts[index];
    int count = font->Cache(*this, text, 256, letters);
    if (count < 0)
        return -1;
    if (AddMaterial(font->material, &dmaTag) < 0)
        return -1;
    point = at * VIEW;
    point = point * SCREEN;
    float scale = 1.0f / point[3];
    float halfWidth = width >> 1;
    float halfHeight = height >> 1;
    point *= scale;
    place[0] = (int)(point[0] * halfWidth + halfWidth);
    place[1] = (int)(-point[1] * halfHeight + halfHeight);
    Store2D();
    VIEW.Identity();
    SCREEN.Identity();
    lightsDirty = 1;
    int i;
    int letter;
    int length = 0;
    for (i = 0; i < count; i++) {
        letter = letters[i];
        length += font->chars[letter].width + 1;
    }
    min = place;
    min[0] -= length >> 1;
    min[1] -= font->height >> 1;
    max = min;
    max[1] += font->height;
    for (i = 0; i < count; i++) {
        BeginTriFan();
        letter = letters[i];
        int image = font->chars[letter].slot;
        Color(newColor);
        max[0] = min[0] + font->chars[letters[i]].width;
        UV(font->slots[image].corners[0]);
        Vertex(min[0], min[1], point[2]);
        UV(font->slots[image].corners[1]);
        Vertex(max[0], min[1], point[2]);
        UV(font->slots[image].corners[2]);
        Vertex(max[0], max[1], point[2]);
        UV(font->slots[image].corners[3]);
        Vertex(min[0], max[1], point[2]);
        EndTriFan();
        min[0] = max[0] + 1;
    }
    Restore2D();
    return 0;
}
