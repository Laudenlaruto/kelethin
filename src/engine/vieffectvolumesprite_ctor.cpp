// VIEffectVolumeSprite: the constructor, Init and Release.
#include "vieffectvolume.h"

VIEffectVolumeSprite::VIEffectVolumeSprite()
{
    type = VISPRITE_EFFECT_VOLUME;
}

int VIEffectVolumeSprite::Init(const VIBBox &newBox)
{
    bounds = newBox;
    (&sphere)->Init(*(VIBBox *)&bounds);
    box = newBox;
    volume.Init(newBox);
    return 0;
}

int VIEffectVolumeSprite::Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *sound, VICollide &collide)
{
    volume.Free();
    if (id) {
        if (dictionary.Remove(*this) < 0)
            return -1;
    }
    return 0;
}
