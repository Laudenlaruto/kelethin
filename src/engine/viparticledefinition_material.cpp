// VIParticleDefinition: its material.
#include "viparticlesystem.h"
#include "vimaterial.h"
#include "viraster_class.h"

int VIParticleDefinition::Create(VIRaster &newRaster)
{
    material = newRaster.CreateMaterial(0);
    if (material == -1)
        return -1;
    VIMaterial *m = newRaster.Material(material);
    m->Init(1);
    m->SetLayerFillType(0, (VIMaterialFillType)0);
    m->SetLayerModulate(0, 1);
    m->SetDither(0);
    raster = &newRaster;
    SetBlendMode(blendMode);
    SetZWrite(zWrite);
    SetZTest(zTest);
    return 0;
}

void VIParticleDefinition::SetBlendMode(BLENDMODE mode)
{
    blendMode = mode;
    VIMaterial *m = raster->Material(material);
    switch (blendMode) {
    case BLEND_0:
        m->SetLayerBlendMode(0, (VIAlphaBlendMode)0);
        break;
    case BLEND_1:
        m->SetLayerBlendMode(0, (VIAlphaBlendMode)1);
        break;
    case BLEND_2:
        m->SetLayerBlendMode(0, (VIAlphaBlendMode)2);
        break;
    case BLEND_3:
        m->SetLayerBlendMode(0, (VIAlphaBlendMode)3);
        break;
    case BLEND_4:
        m->SetLayerBlendMode(0, (VIAlphaBlendMode)4);
    }
}
