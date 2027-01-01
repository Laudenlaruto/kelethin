// VIRaster: pictures drawn flat on the screen, as they are, in part or stretched.
#include "vicontainers.h"
#include "vimath.h"
#include "vicolor.h"
#include "visurface.h"
#include "vimaterial.h"
#include "viraster_types.h"
#include "viraster_class.h"

// corner i of the picture: four quadwords, all but the second, the place in the texture
inline void VIRaster::BlitVertex(int i, const VIVect2I &at, const VIVect3 &normal, const VIColor32F &color)
{
    vertex[i * 4].f[0] = (at[0] - middleX + 0.5f) * scaleX;
    vertex[i * 4].f[1] = (at[1] - middleY + 0.5f) * -scaleY;
    vertex[i * 4].f[2] = 0.0f;
    vertex[i * 4].f[3] = 1.0f;
    vertex[i * 4 + 2].f[0] = normal[0];
    vertex[i * 4 + 2].f[1] = normal[1];
    vertex[i * 4 + 2].f[2] = normal[2];
    vertex[i * 4 + 2].f[3] = 0.0f;
    vertex[i * 4 + 3].f[0] = color[0];
    vertex[i * 4 + 3].f[1] = color[1];
    vertex[i * 4 + 3].f[2] = color[2];
    vertex[i * 4 + 3].f[3] = color[3];
    ++vertexCount;
}

int VIRaster::Blit(int surface, unsigned int flags, const VIVect2I &at, VIAlphaBlendMode mode, float alpha)
{
    VIVect2I p;
    VIColor32F color;
    VIVect3 normal;
    VISurface *picture = surfaces[surface];
    VIMaterial *material = (VIMaterial *)blitMaterial;
    if (microcode != MICRO_RASTER)
        UploadRasterMicro(&dmaTag);
    material->layers[0].texture = surface;
    material->layers[0].blendMode = mode;
    if (flags & 4)
        material->SetDither(0);
    else
        material->SetDither(1);
    if (surface != blitSurface || mode != blitMode) {
        blitMode = mode;
        material->dirty = 1;
        blitSurface = surface;
    }
    if (AddMaterial(blitMaterial, &dmaTag) < 0)
        return -1;
    if (BlitBegin(&dmaTag) < 0)
        return -1;
    color.Set(1.0f, 1.0f, 1.0f, alpha);
    normal.Set(0.0f, 0.0f, 0.0f);
    p = at;
    BlitVertex(0, p, normal, color);
    p[0] += picture->width;
    BlitVertex(1, p, normal, color);
    p[1] += picture->height;
    BlitVertex(2, p, normal, color);
    p[0] = at[0];
    BlitVertex(3, p, normal, color);
    switch (flags & 3) {
    case 0:
        vertex[1].f[0] = 0.0f;
        vertex[1].f[1] = 0.0f;
        vertex[1].f[2] = 1.0f;
        vertex[1].f[3] = 0.0f;
        vertex[5].f[0] = 1.0f;
        vertex[5].f[1] = 0.0f;
        vertex[5].f[2] = 1.0f;
        vertex[5].f[3] = 0.0f;
        vertex[9].f[0] = 1.0f;
        vertex[9].f[1] = 1.0f;
        vertex[9].f[2] = 1.0f;
        vertex[9].f[3] = 0.0f;
        vertex[13].f[0] = 0.0f;
        vertex[13].f[1] = 1.0f;
        vertex[13].f[2] = 1.0f;
        vertex[13].f[3] = 0.0f;
        break;
    case 1:
        vertex[1].f[0] = 1.0f;
        vertex[1].f[1] = 0.0f;
        vertex[1].f[2] = 1.0f;
        vertex[1].f[3] = 0.0f;
        vertex[5].f[0] = 0.0f;
        vertex[5].f[1] = 0.0f;
        vertex[5].f[2] = 1.0f;
        vertex[5].f[3] = 0.0f;
        vertex[9].f[0] = 0.0f;
        vertex[9].f[1] = 1.0f;
        vertex[9].f[2] = 1.0f;
        vertex[9].f[3] = 0.0f;
        vertex[13].f[0] = 1.0f;
        vertex[13].f[1] = 1.0f;
        vertex[13].f[2] = 1.0f;
        vertex[13].f[3] = 0.0f;
        break;
    case 2:
        vertex[1].f[0] = 0.0f;
        vertex[1].f[1] = 1.0f;
        vertex[1].f[2] = 1.0f;
        vertex[1].f[3] = 0.0f;
        vertex[5].f[0] = 1.0f;
        vertex[5].f[1] = 1.0f;
        vertex[5].f[2] = 1.0f;
        vertex[5].f[3] = 0.0f;
        vertex[9].f[0] = 1.0f;
        vertex[9].f[1] = 0.0f;
        vertex[9].f[2] = 1.0f;
        vertex[9].f[3] = 0.0f;
        vertex[13].f[0] = 0.0f;
        vertex[13].f[1] = 0.0f;
        vertex[13].f[2] = 1.0f;
        vertex[13].f[3] = 0.0f;
        break;
    case 3:
        vertex[1].f[0] = 1.0f;
        vertex[1].f[1] = 1.0f;
        vertex[1].f[2] = 1.0f;
        vertex[1].f[3] = 0.0f;
        vertex[5].f[0] = 0.0f;
        vertex[5].f[1] = 1.0f;
        vertex[5].f[2] = 1.0f;
        vertex[5].f[3] = 0.0f;
        vertex[9].f[0] = 0.0f;
        vertex[9].f[1] = 0.0f;
        vertex[9].f[2] = 1.0f;
        vertex[9].f[3] = 0.0f;
        vertex[13].f[0] = 1.0f;
        vertex[13].f[1] = 0.0f;
        vertex[13].f[2] = 1.0f;
        vertex[13].f[3] = 0.0f;
        break;
    }
    vertex += 16;
    if (BlitEnd(&dmaTag) < 0)
        return -1;
    material->layers[0].texture = -1;
    FlushDMABufferIfFull();
    return 0;
}

int VIRaster::Blit(int surface, unsigned int flags, const VIVect2I &at, const VIVect2I &from, const VIVect2I &size, VIAlphaBlendMode mode, float alpha)
{
    VIVect2I p;
    VIColor32F color;
    VIVect3 normal;
    VIVect2 scale;
    VISurface *picture = surfaces[surface];
    VIMaterial *material = (VIMaterial *)blitMaterial;
    if (microcode != MICRO_RASTER)
        UploadRasterMicro(&dmaTag);
    material->layers[0].texture = surface;
    material->layers[0].blendMode = mode;
    if (flags & 4)
        material->SetDither(0);
    else
        material->SetDither(1);
    if (surface != blitSurface || mode != blitMode) {
        blitMode = mode;
        material->dirty = 1;
        blitSurface = surface;
    }
    if (AddMaterial(blitMaterial, &dmaTag) < 0)
        return -1;
    if (BlitBegin(&dmaTag) < 0)
        return -1;
    color.Set(1.0f, 1.0f, 1.0f, alpha);
    normal.Set(0.0f, 0.0f, 0.0f);
    scale[0] = 1.0f / picture->width;
    scale[1] = 1.0f / picture->height;
    p = at;
    BlitVertex(0, p, normal, color);
    p[0] += size[0];
    BlitVertex(1, p, normal, color);
    p[1] += size[1];
    BlitVertex(2, p, normal, color);
    p[0] = at[0];
    BlitVertex(3, p, normal, color);
    switch (flags & 3) {
    case 0:
        vertex[1].f[0] = from[0] * scale[0];
        vertex[1].f[1] = from[1] * scale[1];
        vertex[1].f[2] = 1.0f;
        vertex[1].f[3] = 0.0f;
        vertex[5].f[0] = (from[0] + size[0]) * scale[0];
        vertex[5].f[1] = from[1] * scale[1];
        vertex[5].f[2] = 1.0f;
        vertex[5].f[3] = 0.0f;
        vertex[9].f[0] = (from[0] + size[0]) * scale[0];
        vertex[9].f[1] = (from[1] + size[1]) * scale[1];
        vertex[9].f[2] = 1.0f;
        vertex[9].f[3] = 0.0f;
        vertex[13].f[0] = from[0] * scale[0];
        vertex[13].f[1] = (from[1] + size[1]) * scale[1];
        vertex[13].f[2] = 1.0f;
        vertex[13].f[3] = 0.0f;
        break;
    case 1:
        vertex[1].f[0] = (from[0] + size[0]) * scale[0];
        vertex[1].f[1] = from[1] * scale[1];
        vertex[1].f[2] = 1.0f;
        vertex[1].f[3] = 0.0f;
        vertex[5].f[0] = from[0] * scale[0];
        vertex[5].f[1] = from[1] * scale[1];
        vertex[5].f[2] = 1.0f;
        vertex[5].f[3] = 0.0f;
        vertex[9].f[0] = from[0] * scale[0];
        vertex[9].f[1] = (from[1] + size[1]) * scale[1];
        vertex[9].f[2] = 1.0f;
        vertex[9].f[3] = 0.0f;
        vertex[13].f[0] = (from[0] + size[0]) * scale[0];
        vertex[13].f[1] = (from[1] + size[1]) * scale[1];
        vertex[13].f[2] = 1.0f;
        vertex[13].f[3] = 0.0f;
        break;
    case 2:
        vertex[1].f[0] = from[0] * scale[0];
        vertex[1].f[1] = (from[1] + size[1]) * scale[1];
        vertex[1].f[2] = 1.0f;
        vertex[1].f[3] = 0.0f;
        vertex[5].f[0] = (from[0] + size[0]) * scale[0];
        vertex[5].f[1] = (from[1] + size[1]) * scale[1];
        vertex[5].f[2] = 1.0f;
        vertex[5].f[3] = 0.0f;
        vertex[9].f[0] = (from[0] + size[0]) * scale[0];
        vertex[9].f[1] = from[1] * scale[1];
        vertex[9].f[2] = 1.0f;
        vertex[9].f[3] = 0.0f;
        vertex[13].f[0] = from[0] * scale[0];
        vertex[13].f[1] = from[1] * scale[1];
        vertex[13].f[2] = 1.0f;
        vertex[13].f[3] = 0.0f;
        break;
    case 3:
        vertex[1].f[0] = (from[0] + size[0]) * scale[0];
        vertex[1].f[1] = (from[1] + size[1]) * scale[1];
        vertex[1].f[2] = 1.0f;
        vertex[1].f[3] = 0.0f;
        vertex[5].f[0] = from[0] * scale[0];
        vertex[5].f[1] = (from[1] + size[1]) * scale[1];
        vertex[5].f[2] = 1.0f;
        vertex[5].f[3] = 0.0f;
        vertex[9].f[0] = from[0] * scale[0];
        vertex[9].f[1] = from[1] * scale[1];
        vertex[9].f[2] = 1.0f;
        vertex[9].f[3] = 0.0f;
        vertex[13].f[0] = (from[0] + size[0]) * scale[0];
        vertex[13].f[1] = from[1] * scale[1];
        vertex[13].f[2] = 1.0f;
        vertex[13].f[3] = 0.0f;
        break;
    }
    vertex += 16;
    if (BlitEnd(&dmaTag) < 0)
        return -1;
    material->layers[0].texture = -1;
    FlushDMABufferIfFull();
    return 0;
}

int VIRaster::StretchBlit(int surface, unsigned int flags, const VIVect2I &at, const VIVect2I &toSize, const VIVect2I &from, const VIVect2I &size, VIAlphaBlendMode mode, float alpha)
{
    VIVect2I p;
    VIColor32F color;
    VIVect3 normal;
    VIVect2 scale;
    VISurface *picture = surfaces[surface];
    VIMaterial *material = (VIMaterial *)blitMaterial;
    if (microcode != MICRO_RASTER)
        UploadRasterMicro(&dmaTag);
    material->layers[0].texture = surface;
    material->layers[0].blendMode = mode;
    if (flags & 4)
        material->SetDither(0);
    else
        material->SetDither(1);
    if (surface != blitSurface || mode != blitMode) {
        blitMode = mode;
        material->dirty = 1;
        blitSurface = surface;
    }
    if (AddMaterial(blitMaterial, &dmaTag) < 0)
        return -1;
    if (BlitBegin(&dmaTag) < 0)
        return -1;
    color.Set(1.0f, 1.0f, 1.0f, alpha);
    normal.Set(0.0f, 0.0f, 0.0f);
    scale[0] = 1.0f / picture->width;
    scale[1] = 1.0f / picture->height;
    p = at;
    BlitVertex(0, p, normal, color);
    p[0] += toSize[0];
    BlitVertex(1, p, normal, color);
    p[1] += toSize[1];
    BlitVertex(2, p, normal, color);
    p[0] = at[0];
    BlitVertex(3, p, normal, color);
    switch (flags & 3) {
    case 0:
        vertex[1].f[0] = from[0] * scale[0];
        vertex[1].f[1] = from[1] * scale[1];
        vertex[1].f[2] = 1.0f;
        vertex[1].f[3] = 0.0f;
        vertex[5].f[0] = (from[0] + size[0]) * scale[0];
        vertex[5].f[1] = from[1] * scale[1];
        vertex[5].f[2] = 1.0f;
        vertex[5].f[3] = 0.0f;
        vertex[9].f[0] = (from[0] + size[0]) * scale[0];
        vertex[9].f[1] = (from[1] + size[1]) * scale[1];
        vertex[9].f[2] = 1.0f;
        vertex[9].f[3] = 0.0f;
        vertex[13].f[0] = from[0] * scale[0];
        vertex[13].f[1] = (from[1] + size[1]) * scale[1];
        vertex[13].f[2] = 1.0f;
        vertex[13].f[3] = 0.0f;
        break;
    case 1:
        vertex[1].f[0] = (from[0] + size[0]) * scale[0];
        vertex[1].f[1] = from[1] * scale[1];
        vertex[1].f[2] = 1.0f;
        vertex[1].f[3] = 0.0f;
        vertex[5].f[0] = from[0] * scale[0];
        vertex[5].f[1] = from[1] * scale[1];
        vertex[5].f[2] = 1.0f;
        vertex[5].f[3] = 0.0f;
        vertex[9].f[0] = from[0] * scale[0];
        vertex[9].f[1] = (from[1] + size[1]) * scale[1];
        vertex[9].f[2] = 1.0f;
        vertex[9].f[3] = 0.0f;
        vertex[13].f[0] = (from[0] + size[0]) * scale[0];
        vertex[13].f[1] = (from[1] + size[1]) * scale[1];
        vertex[13].f[2] = 1.0f;
        vertex[13].f[3] = 0.0f;
        break;
    case 2:
        vertex[1].f[0] = from[0] * scale[0];
        vertex[1].f[1] = (from[1] + size[1]) * scale[1];
        vertex[1].f[2] = 1.0f;
        vertex[1].f[3] = 0.0f;
        vertex[5].f[0] = (from[0] + size[0]) * scale[0];
        vertex[5].f[1] = (from[1] + size[1]) * scale[1];
        vertex[5].f[2] = 1.0f;
        vertex[5].f[3] = 0.0f;
        vertex[9].f[0] = (from[0] + size[0]) * scale[0];
        vertex[9].f[1] = from[1] * scale[1];
        vertex[9].f[2] = 1.0f;
        vertex[9].f[3] = 0.0f;
        vertex[13].f[0] = from[0] * scale[0];
        vertex[13].f[1] = from[1] * scale[1];
        vertex[13].f[2] = 1.0f;
        vertex[13].f[3] = 0.0f;
        break;
    case 3:
        vertex[1].f[0] = (from[0] + size[0]) * scale[0];
        vertex[1].f[1] = (from[1] + size[1]) * scale[1];
        vertex[1].f[2] = 1.0f;
        vertex[1].f[3] = 0.0f;
        vertex[5].f[0] = from[0] * scale[0];
        vertex[5].f[1] = (from[1] + size[1]) * scale[1];
        vertex[5].f[2] = 1.0f;
        vertex[5].f[3] = 0.0f;
        vertex[9].f[0] = from[0] * scale[0];
        vertex[9].f[1] = from[1] * scale[1];
        vertex[9].f[2] = 1.0f;
        vertex[9].f[3] = 0.0f;
        vertex[13].f[0] = (from[0] + size[0]) * scale[0];
        vertex[13].f[1] = from[1] * scale[1];
        vertex[13].f[2] = 1.0f;
        vertex[13].f[3] = 0.0f;
        break;
    }
    vertex += 16;
    if (BlitEnd(&dmaTag) < 0)
        return -1;
    material->layers[0].texture = -1;
    FlushDMABufferIfFull();
    return 0;
}
