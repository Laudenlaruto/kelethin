// VIFader: Init.
#include "vitimer.h"
#include "vifader.h"
#include "vimaterial.h"
#include "viraster_class.h"
#include "viraster_types.h"

class VIDictionary;

int VIFader::Init(VIRaster *newRaster, VIDictionary *dictionary, float newTime)
{
    raster = newRaster;
    value = newTime;
    target = 0;
    rate = 0;
    material = newRaster->CreateMaterial(1);
    if (material < 0)
        return -1;
    VIMaterial *fill = raster->Material(material);
    fill->InitSolidFill();
    fill->SetLayerBlendMode(0, (VIAlphaBlendMode)3);
    time = VITimer::GetTime();
    return 0;
}
