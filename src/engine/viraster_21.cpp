// VIRaster: new materials and lists of materials.
#include "vicontainers.h"
#include "vimath.h"
#include "vicolor.h"
#include "vidictionary.h"
#include "viraster_types.h"
#define VIRASTER_INLINE_RESOURCES
#include "viraster.h"

ptrint VIRaster::CreateMaterial(int hold)
{
    ptrint index = materials.Add();
    if (index < 0)
        return -1;
    VIMaterial *material = (VIMaterial *)index;
    if (hold)
        ++material->users;
    material->lastTime = time;
    return index;
}

int VIRaster::CreateDefaultResources()
{
    VIColor32 color;
    solidFillMaterial = CreateMaterial(1);
    if (solidFillMaterial < 0)
        return -1;
    ((VIMaterial *)solidFillMaterial)->InitSolidFill();
    solidFillUIMaterial = CreateMaterial(1);
    if (solidFillUIMaterial < 0)
        return -1;
    ((VIMaterial *)solidFillUIMaterial)->InitSolidFill();
    solidFillUIAVGMaterial = CreateMaterial(1);
    if (solidFillUIAVGMaterial < 0)
        return -1;
    VIMaterial *material = (VIMaterial *)solidFillUIAVGMaterial;
    material->InitSolidFill();
    material->SetLayerBlendMode(0, VIALPHABLEND_3);
    wireframeMaterial = CreateMaterial(1);
    if (wireframeMaterial < 0)
        return -1;
    material = (VIMaterial *)wireframeMaterial;
    material->InitSolidFill();
    material->SetLayerFillType(0, VIMATERIALFILL_WIRE);
    portalMaterial = CreateMaterial(1);
    if (portalMaterial < 0)
        return -1;
    material = (VIMaterial *)portalMaterial;
    color.Set(255, 255, 255, 200);
    material->InitSolidFill();
    material->SetLayerBlendMode(0, VIALPHABLEND_3);
    material->SetLayerColor(0, color);
    blitMaterial = CreateMaterial(1);
    if (blitMaterial < 0)
        return -1;
    material = (VIMaterial *)blitMaterial;
    color.Set(255, 255, 255, 255);
    material->InitSolidFill();
    material->SetLayerColor(0, color);
    material->SetLayerMagFilter(0, 0);
    material->SetZTest(0);
    material->SetZWrite(0);
    return 0;
}

ptrint VIRaster::CopyMaterial(ptrint from, int hold)
{
    VIMaterial *source = (VIMaterial *)from;
    ptrint index = materials.Add();
    if (index < 0)
        return -1;
    VIMaterial *material = (VIMaterial *)index;
    if (hold)
        ++material->users;
    material->layerCount = source->layerCount;
    material->lastTime = source->lastTime;
    material->flags = source->flags;
    material->dirty = source->dirty;
    int i;
    for (i = 0; i < material->layerCount; i++)
        material->layers[i] = source->layers[i];
    for (i = 0; i < material->layerCount; i++) {
        if (material->layers[i].texture != -1)
            ShareSurface(material->layers[i].texture);
    }
    return index;
}

int VIRaster::CreateMaterialPal(int count, int hold)
{
    VIMaterialPal *palette = new (operator new(sizeof(VIMaterialPal))) VIMaterialPal;
    if (!palette)
        return -1;
    if (palette->materials.Init(count) < 0)
        return -1;
    int index = materialPals.Add(palette);
    if (index < 0)
        return -1;
    for (int i = 0; i < count; i++) {
        palette->materials[i] = CreateMaterial(0);
        if (palette->materials[i] < 0)
            return -1;
    }
    if (hold)
        palette->users++;
    return index;
}

int VIRaster::CopyMaterialPal(int from, int hold)
{
    VIMaterialPal *palette = new (operator new(sizeof(VIMaterialPal))) VIMaterialPal;
    if (!palette)
        return -1;
    if (palette->materials.Init(GetMaterialPalSize(from)) < 0)
        return -1;
    int index = materialPals.Add(palette);
    if (index < 0)
        return -1;
    VIArray<ptrint> &source = materialPals[from]->materials;
    for (int i = 0; i < GetMaterialPalSize(from); i++) {
        ptrint material = CopyMaterial(source[i], hold);
        palette->materials[i] = material;
        if (material < 0)
            return -1;
    }
    if (hold)
        palette->users++;
    return index;
}
