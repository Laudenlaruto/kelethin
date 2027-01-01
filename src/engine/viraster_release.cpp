// VIRaster: dropping references to what it hands out.
#include "vicontainers.h"
#include "vidictionary.h"
#include "viprimbuffer.h"
#include "visurface.h"
#include "vimaterial.h"
#include "viraster_class.h"
#include "vieesurfcache.h"

// The one that uses another comes first: retail does not expand it.
int VIRaster::ReleaseMaterialPal(int index, VIDictionary &dictionary)
{
    VIPool<VIMaterialPal *> &pool = materialPals;
    VIMaterialPal *pal = pool[index];
    if (--pal->users <= 0) {
        VIArray<ptrint> &list = pal->materials;
        for (int i = 0; i < list.size; i++) {
            if (ReleaseMaterial(list[i], dictionary) < 0)
                return -1;
        }
        if (pal->id && dictionary.Remove(*pal) < 0)
            return -1;
        delete pal;
        if (pool.Erase(index) < 0)
            return -1;
    }
    return 0;
}

int VIRaster::ReleaseMaterial(ptrint index, VIDictionary &dictionary)
{
    VIMaterial *material = (VIMaterial *)index;
    if (--material->users <= 0) {
        if (material->recent != -1)
            recentMaterials[material->recent].material = -1;
        for (int i = 0; i < material->layerCount; i++) {
            if (material->layers[i].texture != -1)
                ReleaseSurface(material->layers[i].texture, dictionary);
        }
        if (materials.Erase(index) < 0)
            return -1;
    }
    return 0;
}

int VIRaster::ReleaseSurface(int index, VIDictionary &dictionary)
{
    VIPool<VISurface *> &pool = surfaces;
    VISurface *surface = pool[index];
    if (--surface->users <= 0) {
        if (SurfCache.Decache(*surface) < 0)
            return -1;
        if (surface->HasId() && dictionary.Remove(*surface) < 0)
            return -1;
        surface->frame = frame;
        if (releasedSurfaces.Add(surface) < 0)
            return -1;
        if (pool.Erase(index) < 0)
            return -1;
    }
    return 0;
}

static inline int ReleasePrimBufferOf(VIRaster &raster, int index, VIDictionary &dictionary)
{
    VIPool<VIPrimBuffer *> &pool = raster.primBuffers;
    VIPrimBuffer *buffer = pool[index];
    if (--buffer->users <= 0) {
        if (buffer->id && dictionary.Remove(*buffer) < 0)
            return -1;
        buffer->frame = raster.frame;
        if (raster.releasedPrimBuffers.Add(buffer) < 0)
            return -1;
        if (pool.Erase(index) < 0)
            return -1;
    }
    return 0;
}

int VIRaster::ReleaseColorBuffer(int index, VIDictionary &dictionary)
{
    VIPool<VIColorBuffer *> &pool = colorBuffers;
    VIColorBuffer *buffer = pool[index];
    if (--buffer->users <= 0) {
        if (pool.Erase(index) < 0)
            return -1;
        int primBuffer = buffer->primBuffer;
        if (primBuffer != -1) {
            ReleasePrimBufferOf(*this, primBuffer, dictionary);
            buffer->primBuffer = -1;
        }
        delete buffer;
    }
    return 0;
}

