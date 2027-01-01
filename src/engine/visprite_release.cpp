// VISkinSprite, VISoundSprite, VISimpleSprite: copying them and letting go of what they hold.
#include "vicollide.h"
#include "viscene.h"
#include "visounddevice.h"
#include "viraster_class.h"

class VISprite;

int VISkinSprite::Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold)
{
    int index = scene.CreateSprite(type, hold);
    if (index < 0)
        return -1;
    VISkinSprite *copy = (VISkinSprite *)scene.Sprite(index);
    copy->CopyBounds(*this);
    copy->flags = flags;
    copy->materialPal = materialPal;
    copy->primBuffer = primBuffer;
    if (raster && (raster->ShareMaterialPal(materialPal) < 0 || raster->SharePrimBuffer(primBuffer) < 0))
        return -1;
    return index;
}

int VISoundSprite::Copy(VIScene &scene, VIRaster *raster, VISoundDevice *device, VICollide &collide, int hold)
{
    int index = scene.CreateSprite(type, hold);
    if (index < 0)
        return -1;
    VISoundSprite *copy = (VISoundSprite *)scene.Sprite(index);
    copy->CopyBounds(*this);
    copy->sound = sound;
    copy->volume = volume;
    if (device)
        device->ShareSound(sound);
    return index;
}

int VISoundSprite::Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *device, VICollide &collide)
{
    if (id && dictionary.Remove(*this) < 0)
        return -1;
    if (handle != -1 && device->IsPlaying(handle)) {
        device->Stop(handle);
        handle = -1;
    }
    if (device)
        device->ReleaseSound(sound, dictionary);
    return 0;
}

int VISimpleSprite::Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *sound, VICollide &collide)
{
    if (id && dictionary.Remove(*this) < 0)
        return -1;
    if (raster) {
        raster->ReleasePrimBuffer(primBuffer, dictionary);
        raster->ReleaseMaterialPal(materialPal, dictionary);
    }
    collide.ReleaseCollBuffer(collBuffer);
    return 0;
}
