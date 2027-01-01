// VIEffectVolumeSprite::Copy: another one with the same volume.
#include "vieffectvolume.h"
#include "viscene.h"

int VIEffectVolumeSprite::Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold)
{
    int index = scene.CreateSprite(type, hold);
    if (index < 0)
        return -1;
    VIEffectVolumeSprite *copy = (VIEffectVolumeSprite *)scene.Sprite(index);
    copy->Init(bounds);
    copy->type = type;
    copy->lodOffDistance = lodOffDistance;
    VIEffectVolume &to = copy->volume;
    to.Init(bounds);
    VIEffectVolume &source = volume;
    to.SetType(source.Type(), source.Density());
    to.from = source.from;
    to.until = source.until;
    to.SetFlags(source.Flags());
    to.range = source.range;
    to.f28 = source.f28;
    to.AttachSurface(0, source.Surface(0));
    to.AttachSurface(1, source.Surface(1));
    return index;
}
