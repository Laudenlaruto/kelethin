// VIScene: dropping a reference to an animation, or to any resource.
#include "vihsprite.h"
#include "vicollide.h"
#include "visounddevice.h"
#include "vimaterial.h"
#include "viraster_class.h"
#include "viscene.h"

int VIScene::ReleaseAnimation(int animation)
{
    VIPool<VIHSpriteAnim *> &pool = animations;
    VIHSpriteAnim *a = pool[animation];
    if (--a->users <= 0) {
        if (a->id && dictionary->Remove(*a) < 0)
            return -1;
        delete a;
        if (pool.Erase(animation) < 0)
            return -1;
    }
    return 0;
}

int VIScene::ReleaseResource(unsigned int id)
{
    VIResourceType type;
    int index;
    if (!dictionary->Find(id, type, index))
        return -1;
    switch (type) {
    case VIRESOURCE_SURFACE:
        raster->ReleaseSurface(index, *dictionary);
        break;
    case VIRESOURCE_MATERIAL:       // PC64: the dictionary's 32 bits do not hold a material's address; nothing puts one in
        raster->ReleaseMaterial(index, *dictionary);
        break;
    case VIRESOURCE_PALETTE:
        raster->ReleaseMaterialPal(index, *dictionary);
        break;
    case VIRESOURCE_SPRITE:
    case VIRESOURCE_HSPRITE:
    case VIRESOURCE_SKIN:
    case VIRESOURCE_CSPRITE:
    case VIRESOURCE_13:
    case VIRESOURCE_LODSPRITE:
    case VIRESOURCE_POINTLIGHT:
    case VIRESOURCE_SOUNDSPRITE:
    case VIRESOURCE_PARTICLESPRITE:
    case VIRESOURCE_GROUPSPRITE:
    case VIRESOURCE_POINTSPRITE:
    case VIRESOURCE_STREAMAUDIO:
    case VIRESOURCE_FLORA:
    case VIRESOURCE_EFFECTVOLUME:
        ReleaseSprite(index);
        break;
    case VIRESOURCE_ANIMATION:
        ReleaseAnimation(index);
        break;
    case VIRESOURCE_REFMAP:
        ReleaseRefMap(index);
        break;
    case VIRESOURCE_STATICLIGHTING:
        ReleaseStaticLighting(index);
        break;
    case VIRESOURCE_COLLBUFFER:
        collide->ReleaseCollBuffer(index);
        break;
    case VIRESOURCE_PRIMBUFFER:
        raster->ReleasePrimBuffer(index, *dictionary);
        break;
    case VIRESOURCE_FONT:
        raster->ReleaseFont(index, *dictionary);
        break;
    case VIRESOURCE_SOUND:
        sound->ReleaseSound(index, *dictionary);
        break;
    default:
        return -1;
    }
    return 0;
}
