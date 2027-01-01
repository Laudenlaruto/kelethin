// VINameSprite: the names over the heads, sorted and drawn after everything else where they do not cover each other.
#define VIVECT4_PROJECT
#define VIMATRIX44_CTOR
#define VIMATRIX44_ASSIGN
#include "visprite.h"
#include "viraster_class.h"

extern "C" {
char *strcpy(char *to, const char *from);
void qsort(void *base, __SIZE_TYPE__ count, __SIZE_TYPE__ size, int (*compare)(const void *, const void *));
}

int VINameDeferSort(const void *a, const void *b);

int VINameSprite::Raster(VICamera &camera, VIScene &scene, VIRaster &raster, unsigned int flags)
{
    VIVect4 at;
    VIVect3 offset;
    VIVect2I unused;
    if (!name[0] || !(flags & 1))
        return 0;
    at.Set(0.0f, 0.6f, 0.0f, 1.0f);
    at = at * raster.GetModelView();
    if (at.x * at.x + at.y * at.y + at.z * at.z + at.w * at.w >= lodOffDistance * lodOffDistance)
        return 0;
    offset.Set(0.0f, 0.6f, 0.0f);
    if (NumNameDefers < 24) {
        NameDefers[NumNameDefers].depth = at.z;
        NameDefers[NumNameDefers].color = color;
        NameDefers[NumNameDefers].font = font;
        strcpy(NameDefers[NumNameDefers].name, name);
        NameDefers[NumNameDefers].matrix = raster.GetModelView();
        raster.CalcCenteredStringScreenRect(font, offset, name, NameDefers[NumNameDefers].rect);
        NumNameDefers++;
    }
    return 0;
}

int VINameSprite::RasterDeferred(VIRaster &raster)
{
    int shown = 0;
    int i;
    VIVect3 offset;
    qsort(NameDefers, NumNameDefers, sizeof(NameDefer), VINameDeferSort);
    for (i = 0; i < NumNameDefers; i++) {
        int j;
        for (j = 0; j < shown; j++) {
            if (NameDefers[i].rect.Intersects(NameDefers[j].rect))
                break;
        }
        if (j == shown) {
            NameDefers[shown] = NameDefers[i];
            shown++;
        }
    }
    offset.Set(0.0f, 0.6f, 0.0f);
    for (i = 0; i < shown; i++) {
        raster.SetModelView(NameDefers[i].matrix);
        raster.DrawCenteredString(NameDefers[i].font, offset, NameDefers[i].color, NameDefers[i].name);
    }
    NumNameDefers = 0;
    return 0;
}
