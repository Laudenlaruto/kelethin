// VICSprite::Copy: a second character with sprites and a palette of its own.
#define VIARRAY_SIZE
#include "viscene.h"
#include "viraster_class.h"
#include "visounddevice.h"
#include "vicsprite.h"

extern "C" void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);

#define VISPRITE_SKIN ((VISpriteType)3)
#define VISPRITE_LOD ((VISpriteType)7)

int VICSprite::Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold)
{
    int index = scene.CreateSprite(type, hold);
    if (index < 0)
        return -1;
    VICSprite *copy = (VICSprite *)scene.Sprite(index);
    if (copy->nodes.Init(nodes) < 0)
        return -1;
    if (copy->matrices.Init(matrices) < 0)
        return -1;
    if (copy->triggers.Init(triggers) < 0)
        return -1;
    if (copy->attachments.Init(attachments) < 0)
        return -1;
    if (copy->plays.Init(plays) < 0)
        return -1;
    if (copy->playNodes.Init(playNodes) < 0)
        return -1;
    copy->flags = flags;
    copy->CopyBounds(*this);
    copy->lod = lod;
    copy->scale = scale;
    copy->refMap = refMap;
    copy->animation = animation;
    copy->palette = -1;
    copy->skeleton = skeleton;
    copy->sex = sex;
    copy->race = race;
    copy->bonds = bonds;
    copy->capsule = capsule;
    memcpy(&copy->animations, &animations, sizeof(animations));
    copy->skins[0] = skins[0];
    memcpy(&copy->items, &items, sizeof(items));
    memcpy(&copy->nodeIDs, &nodeIDs, sizeof(nodeIDs));
    memcpy(&copy->attached, &attached, sizeof(attached));
    memcpy(&copy->textSlots, &textSlots, sizeof(textSlots));
    memcpy(&copy->hair, &hair, sizeof(hair));
    memcpy(&copy->sound, &this->sound, sizeof(this->sound));
    copy->playing[0] = playing[0];
    copy->playing[1] = playing[1];
    copy->before[0] = before[0];
    copy->before[1] = before[1];

    if (raster) {
        copy->palette = raster->CopyMaterialPal(palette, hold);
        if (copy->palette < 0)
            return -1;
    }
    int i;
    for (i = copy->attachments.Begin(); i != copy->attachments.End(); i = copy->attachments.Next(i)) {
        if (scene.GetSpriteType(copy->attachments[i].sprite) == VISPRITE_NAME || scene.GetSpriteType(copy->attachments[i].sprite) == VISPRITE_SKIN) {
            int made = scene.CopySprite(copy->attachments[i].sprite, 0);
            if (made < 0)
                return -1;
            if (scene.GetSpriteType(copy->attachments[i].sprite) == VISPRITE_SKIN && raster) {
                VISkinSprite *skinSprite = (VISkinSprite *)scene.Sprite(made);
                if (skinSprite->SetMaterialPal(copy->palette, *raster, *scene.dictionary) < 0)
                    return -1;
            }
            copy->attachments[i].sprite = made;
        } else if (scene.GetSpriteType(copy->attachments[i].sprite) == VISPRITE_LOD) {
            int made = scene.CopySprite(copy->attachments[i].sprite, 0);
            if (made < 0)
                return -1;
            VILODSprite *levels = (VILODSprite *)scene.Sprite(made);
            for (int j = 0; j < levels->count; j++) {
                int level = levels->levels[j].sprite;
                if (scene.GetSpriteType(level) == VISPRITE_SKIN) {
                    level = scene.CopySprite(level, 0);
                    if (level < 0)
                        return -1;
                    if (raster) {
                        VISkinSprite *skinSprite = (VISkinSprite *)scene.Sprite(level);
                        if (skinSprite->SetMaterialPal(copy->palette, *raster, *scene.dictionary) < 0)
                            return -1;
                    }
                    if (levels->SetLevelSprite(j, level, scene) < 0)
                        return -1;
                }
            }
            copy->attachments[i].sprite = made;
        }
    }

    if (copy->emitters.Init(emitters.Size()) < 0)
        return -1;
    for (i = 0; i < emitters.Size(); i++) {
        copy->emitters[i].definition = emitters[i].definition;
        copy->emitters[i].bound = emitters[i].bound;
        copy->emitters[i].flags = emitters[i].flags;
        copy->emitters[i].node = emitters[i].node;
        copy->emitters[i].inWorld = emitters[i].inWorld;
        copy->emitters[i].animation = emitters[i].animation;
        copy->emitters[i].trigger = emitters[i].trigger;
        copy->emitters[i].duration = emitters[i].duration;
    }
    if (copy->CreateParticleEmitters(scene) < 0)
        return -1;

    for (i = copy->attachments.Begin(); i != copy->attachments.End(); i = copy->attachments.Next(i)) {
        if (scene.ShareSprite(copy->attachments[i].sprite) < 0)
            return -1;
    }
    for (i = plays.Begin(); i != plays.End(); i = plays.Next(i)) {
        if (scene.ShareAnimation(plays[i].animation) < 0)
            return -1;
    }
    for (i = 0; i < 3; i++) {
        if (items[i].sprite != -1)
            scene.ShareSprite(items[i].sprite);
    }
    return copy->Share(scene, raster) < 0 ? -1 : index;
}
