// VIRaster: its surfaces, materials, buffers and fonts, all together.
#include "vicontainers.h"
#include "visurface.h"
#include "vimaterial.h"
#include "viprimbuffer.h"
#include "virfont.h"
#include "viraster_class.h"
#include "vieesurfcache.h"

extern "C" int printf(const char *format, ...);

int VIRaster::Clear()
{
    ptrint i;                   // a place in a pool, or the address of a list's node
    solidFillMaterial = -1;
    solidFillUIMaterial = -1;
    solidFillUIAVGMaterial = -1;
    wireframeMaterial = -1;
    portalMaterial = -1;
    blitMaterial = -1;
    blitSurface = -1;
    blitMode = 0;
    if (ClearDMADoubleBuffer() < 0)
        return -1;
    if (ClearMaterialLRU() < 0)
        return -1;
    for (i = colorBuffers.Begin(); i != colorBuffers.End(); i = colorBuffers.Next((int)i))
        delete colorBuffers[(int)i];
    if (colorBuffers.Clear() < 0)
        return -1;
    for (i = primBuffers.Begin(); i != primBuffers.End(); i = primBuffers.Next((int)i))
        delete primBuffers[(int)i];
    if (primBuffers.Clear() < 0)
        return -1;
    for (i = releasedPrimBuffers.Begin(); i != releasedPrimBuffers.End(); i = releasedPrimBuffers.Next(i))
        delete *(VIPrimBuffer **)i;
    if (releasedPrimBuffers.Clear() < 0)
        return -1;
    for (i = surfaces.Begin(); i != surfaces.End(); i = surfaces.Next((int)i))
        delete surfaces[(int)i];
    if (surfaces.Clear() < 0)
        return -1;
    for (i = releasedSurfaces.Begin(); i != releasedSurfaces.End(); i = releasedSurfaces.Next(i))
        delete *(VISurface **)i;
    if (releasedSurfaces.Clear() < 0)
        return -1;
    if (materials.Clear() < 0)
        return -1;
    for (i = materialPals.Begin(); i != materialPals.End(); i = materialPals.Next((int)i))
        delete materialPals[(int)i];
    if (materialPals.Clear() < 0)
        return -1;
    for (i = fonts.Begin(); i != fonts.End(); i = fonts.Next((int)i))
        delete fonts[(int)i];
    if (fonts.Clear() < 0)
        return -1;
    return SurfCache.Clear() < 0 ? -1 : 0;
}

int VIRaster::DebugResources()
{
    int i;
    int size;
    int total;
    printf("Surfaces: %d\n", surfaces.Size());
    size = 0;
    for (i = surfaces.Begin(); i != surfaces.End(); i = surfaces.Next(i))
        size += surfaces[i]->size;
    size += surfaces.Size() * sizeof(VISurface);
    printf("Surfaces Allocations: %d\n", size);
    total = size;
    printf("Materials: %d\n", materials.Size());
    size = materials.Size() * sizeof(VIMaterial);
    printf("Material Allocations: %d\n", size);
    total += size;
    printf("Prim Buffers: %d\n", primBuffers.Size());
    size = 0;
    for (i = primBuffers.Begin(); i != primBuffers.End(); i = primBuffers.Next(i))
        size += primBuffers[i]->size;
    size += primBuffers.Size() * sizeof(VIPrimBuffer);
    printf("Prim Buffer Allocations: %d\n", size);
    total += size;
    printf("Color Buffers: %d\n", colorBuffers.Size());
    size = 0;
    for (i = colorBuffers.Begin(); i != colorBuffers.End(); i = colorBuffers.Next(i))
        size += colorBuffers[i]->size;
    size += colorBuffers.Size() * sizeof(VIColorBuffer);
    printf("Color Buffer Allocations: %d\n", size);
    total += size;
    printf("Material Palettes: %d\n", materialPals.Size());
    size = 0;
    for (i = materialPals.Begin(); i != materialPals.End(); i = materialPals.Next(i))
        size += materialPals[i]->materials.size * sizeof(ptrint);
    size += materialPals.Size() * sizeof(VIMaterialPal);
    printf("Material Palette Allocations: %d\n", size);
    total += size;
    printf("Fonts: %d\n", fonts.Size());
    i = fonts.Begin();
    size = fonts.Size() * sizeof(VIRFont);
    for (; i != fonts.End(); i = fonts.Next(i))
        size += fonts[i]->size;
    printf("Font Allocations: %d\n", size);
    total += size;
    printf("Material LRU Entries: %d\n", recentMaterials.Size());
    size = recentMaterials.Size() * sizeof(VIPool<VIRasterMaterialLRU>::Slot);
    size += recentMaterials.Size() * 848;
    printf("Material LRU Allocations: %d\n", size);
    total += size;
    total += 0x12C000;
    printf("DMA Double Buffer Allocations: %d\n", 0x12C000);
    printf("Total Raster Allocations: %d\n", total);
    return total;
}
