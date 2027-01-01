// srs/VILightning: the material of the bolts, and their shapes.
#include "../ptrint.h"
#include "vilightning.h"
#include "vidictionary.h"
#include "vimaterial.h"
#include "viraster_class.h"
#include "viraster_types.h"

extern "C" {
int rand(void);
unsigned int VIHashResourceID(const char *name);
}

extern ptrint sMaterialHandle_0118F2B4;     // PC64: 8 bytes, port/data/tables.inc has and fills 4

int VILightningFxInit(VIRaster &raster, VIDictionary &dictionary)
{
    int texture;
    VIResourceType type;
    if (!dictionary.Find(VIHashResourceID("lightning.tga"), type, texture))
        return -1;
    sMaterialHandle_0118F2B4 = raster.CreateMaterial(0);
    if (sMaterialHandle_0118F2B4 == -1)
        return -1;
    VIMaterial *material = raster.Material(sMaterialHandle_0118F2B4);
    material->Init(1);
    material->SetLayerFillType(0, (VIMaterialFillType)0);
    material->SetLayerModulate(0, 1);
    material->SetLayerBlendMode(0, (VIAlphaBlendMode)1);
    material->SetZWrite(0);
    material->SetZTest(1);
    material->SetLayerTexture(0, texture, raster, dictionary);
    return 0;
}

VIVect3 VIBoltHarmonic::Sample(int index)
{
    VIVect3 result;
    float weight = sinf(phase * 3.1415927f + 1.5707963f) * 0.5f + 0.5f;
    result = samples[1][index];
    result.ScaleAbout(samples[0][index], 1.0f - weight);
    return VIVect3(result.x, result.y, result.z);
}

void VIBoltHarmonic::GenerateSamples(int set)
{
    int i;
    VIVect3 *sample;
    for (i = 0, sample = samples[set]; i < 17; i++) {
        sample->x = (((rand() / 131) & 0xFF) - 127) * (1.0f / 128.0f) * size;
        sample->y = (((rand() / 131) & 0xFF) - 127) * (1.0f / 128.0f) * size;
        sample->z = 0.0f;
        sample++;
    }
}
