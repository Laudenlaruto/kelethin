// Copy of some sprites.
#include "viparticlesprite.h"
#include "vicollide.h"
#include "viscene.h"
#include "vistring.h"
#include "viraster_class.h"

extern "C" void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);

class VISoundDevice;
class VISprite;

class VIParticleDefinition;

int VINameSprite::Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold)
{
    int index = scene.CreateSprite(type, hold);
    if (index < 0)
        return -1;
    VINameSprite *copy = (VINameSprite *)scene.Sprite(index);
    copy->CopyBounds(*this);
    copy->font = font;
    VIString::strcpy8(copy->name, sizeof(copy->name), name);
    copy->color = color;
    if (raster && raster->ShareFont(font) < 0)
        return -1;
    return index;
}

int VISimpleSprite::Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold)
{
    int index = scene.CreateSprite(type, hold);
    if (index < 0)
        return -1;
    VISimpleSprite *copy = (VISimpleSprite *)scene.Sprite(index);
    copy->CopyBounds(*this);
    copy->materialPal = materialPal;
    copy->primBuffer = primBuffer;
    copy->collBuffer = collBuffer;
    if (raster && (raster->ShareMaterialPal(materialPal) < 0 || raster->SharePrimBuffer(primBuffer) < 0))
        return -1;
    return collide.ShareCollBuffer(collBuffer) < 0 ? -1 : index;
}

int VILODSprite::Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold)
{
    int index = scene.CreateSprite(type, hold);
    if (index < 0)
        return -1;
    VILODSprite *copy = (VILODSprite *)scene.Sprite(index);
    copy->CopyBounds(*this);
    copy->flags = flags;
    copy->count = count;
    memcpy(copy->levels, levels, sizeof(levels));
    for (int i = 0; i < count; i++)
        scene.ShareSprite(copy->levels[i].sprite);
    return index;
}

int VIParticleSprite::Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold)
{
    int index = scene.CreateSprite(type, hold);
    if (index < 0)
        return -1;
    VIParticleSprite *copy = (VIParticleSprite *)scene.Sprite(index);
    copy->CopyBounds(*this);
    copy->moves = moves;
    if (definition != -1) {
        copy->definition = definition;
        VIParticleEmitter &from = emitter;
        VIParticleEmitter &to = copy->emitter;
        to.Create(from.system, from.definition);
        to.SetLocation(from.Location());
        to.SetLocation(from.Location());
        to.SetDirection(from.Direction());
        to.SetSpace(from.Space());
        VIParticleSystem *system = &scene.particles;
        if (system)
            system->ShareParticleDefinition(definition);
    }
    return index;
}

int VIStreamAudioSprite::Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold)
{
    int index = scene.CreateSprite(type, hold);
    if (index < 0)
        return -1;
    VIStreamAudioSprite *copy = (VIStreamAudioSprite *)scene.Sprite(index);
    copy->CopyBounds(*this);
    copy->looping = looping;
    copy->priority = priority;
    VIString::strcpy8(copy->name, sizeof(copy->name), name);
    return index;
}

int VIFloraSprite::Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold)
{
    int index = scene.CreateSprite(type, hold);
    if (index < 0)
        return -1;
    VIFloraSprite *copy = (VIFloraSprite *)scene.Sprite(index);
    copy->CopyBounds(*this);
    copy->materialPal = materialPal;
    copy->primBuffer = primBuffer;
    if (raster && (raster->ShareMaterialPal(materialPal) < 0 || raster->SharePrimBuffer(primBuffer) < 0))
        return -1;
    return index;
}

int VIGroupSprite::Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold)
{
    int i;
    int index = scene.CreateSprite(type, hold);
    if (index < 0)
        return -1;
    VIGroupSprite *copy = (VIGroupSprite *)scene.Sprite(index);
    copy->CopyBounds(*this);
    copy->count = count;
    memcpy(copy->members, members, sizeof(members));
    for (i = 0; i < count; i++) {
        if (scene.Sprite(members[i].sprite)->GetInstType(scene) == 1) {
            copy->members[i].sprite = scene.CopySprite(members[i].sprite, hold);
            if (copy->members[i].sprite == -1)
                return -1;
        }
    }
    for (i = 0; i < count; i++)
        scene.ShareSprite(copy->members[i].sprite);
    return index;
}
