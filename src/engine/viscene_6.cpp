// VIScene: one more user for something.
#include "vihsprite.h"
#include "vicollide.h"
#include "visounddevice.h"
#include "vimaterial.h"
#include "viraster_class.h"
#include "viscene.h"

int VIScene::ShareSprite(int index)
{
    ++sprites[index]->users;
    return 0;
}

int VIScene::ShareAnimation(int index)
{
    ++animations[index]->users;
    return 0;
}

int VIScene::ShareRefMap(int index)
{
    ++refMaps[index]->users;
    return 0;
}

int VIScene::ShareStaticLighting(int index)
{
    ++staticLightings[index]->users;
    return 0;
}

int VIScene::ShareResource(unsigned int id)
{
    VIResourceType type;
    int index;
    if (!dictionary->Find(id, type, index))
        return -1;
    switch (type) {
    case VIRESOURCE_SURFACE:
        raster->ShareSurface(index);
        break;
    case VIRESOURCE_MATERIAL:       // PC64: the dictionary's 32 bits do not hold a material's address; nothing puts one in
        raster->ShareMaterial(index);
        break;
    case VIRESOURCE_PALETTE:
        raster->ShareMaterialPal(index);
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
        ShareSprite(index);
        break;
    case VIRESOURCE_ANIMATION:
        ShareAnimation(index);
        break;
    case VIRESOURCE_REFMAP:
        ShareRefMap(index);
        break;
    case VIRESOURCE_STATICLIGHTING:
        ShareStaticLighting(index);
        break;
    case VIRESOURCE_COLLBUFFER:
        collide->ShareCollBuffer(index);
        break;
    case VIRESOURCE_PRIMBUFFER:
        raster->SharePrimBuffer(index);
        break;
    case VIRESOURCE_FONT:
        raster->ShareFont(index);
        break;
    case VIRESOURCE_SOUND:
        sound->ShareSound(index);
        break;
    default:
        return -1;
    }
    return 0;
}
