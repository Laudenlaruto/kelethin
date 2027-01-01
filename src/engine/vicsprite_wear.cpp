// VICSprite: what it wears and holds, its name, and the resources it shares.
#include "viscene.h"
#include "vimaterial.h"
#include "viraster_class.h"
#include "visounddevice.h"
#include "vicsprite.h"

extern "C" int rand();

int VICSprite::AttachItem(int sprite, VICSpriteAttachSlot slot, VICSpriteAttackType type, int item, VIScene &scene)
{
    if (!(flags & 1))
        return 0;
    if (attached[slot] != -1 && DetachItem(slot, scene) < 0)
        return -1;
    if (items[slot].sprite != -1)
        scene.ReleaseSprite(items[slot].sprite);
    if (items[slot].node != -1) {
        VISprite *thing = scene.Sprite(sprite);
        if (thing->type == VISPRITE_HSPRITE || thing->GetInstType(scene) == 1) {
            sprite = scene.CopySprite(sprite, 0);
            if (sprite < 0)
                return -1;
            if (scene.GetSpriteType(sprite) == VISPRITE_HSPRITE) {
                VIHSprite *copy = (VIHSprite *)scene.Sprite(sprite);
                if (copy->EraseAllPlay(scene) < 0)
                    return -1;
                VIHSpriteAnim *animation = scene.Animation(copy->animation);
                int index = copy->animation;
                int play = copy->AddPlay(index, animation->GetPlayMode(), animation->GetPlaySpeed(), scene);
                if (play < 0)
                    return -1;
                if (animation->GetPlayMode() == VIPLAYBACK_ONCE)
                    copy->SetPlayFrame(play, animation->GetNumFramesPerNode(), scene);
            }
        }
        attached[slot] = Attach(sprite, items[slot].node, scene);
        if (attached[slot] < 0)
            return -1;
    }
    items[slot].type = type;
    items[slot].sprite = item;
    if (item != -1)
        scene.ShareSprite(item);
    return 0;
}

int VICSprite::SetName(const char *name, VICSpriteNameColor nameColor, VIScene &scene)
{
    int font;
    VIColor32 unused;
    VIColor32F color;
    if (!scene.raster)
        return -1;
    if (nodeIDs[3] == -1)
        return 0;
    if (attached[4] == -1) {
        if (!scene.dictionary->FindTyped(FontResourceID, VIRESOURCE_FONT, font))
            return -1;
        int sprite = scene.CreateSprite(VISPRITE_NAME, 0);
        if (sprite < 0)
            return -1;
        color.Set(NameColors[nameColor]);
        if (((VINameSprite *)scene.Sprite(sprite))->Init(name, font, color, scene.raster) < 0)
            return -1;
        attached[4] = Attach(sprite, nodeIDs[3], scene);
        if (attached[4] < 0)
            return -1;
    } else {
        VINameSprite *sprite = (VINameSprite *)scene.Sprite(attachments[attached[4]].sprite);
        if (sprite->SetName(name) < 0)
            return -1;
        color.Set(NameColors[nameColor]);
        sprite->SetColor(color);
    }
    return 0;
}

int VICSprite::SetArmorSlot(VICSpriteArmorSlot slot, VICSpriteArmorSet set, VICSpriteTint tint, VIScene &scene)
{
    VIRaster *raster = scene.raster;
    if (!raster)
        return -1;
    if (set >= 9)
        set = VICSPRITE_ARMOR_NONE;
    if (tint >= 15)
        tint = VICSPRITE_TINT_NONE;
    if ((unsigned int)slot >= 6)
        return -1;
    if (slot == VICSPRITE_HELM)
        return SetHelm(set, tint, scene);
    VICSpriteTextSlot text = (VICSpriteTextSlot)slot;
    if (textSlots[text].material != -1) {
        VIMaterial *material = raster->GetMaterialPalEntry(palette, textSlots[text].material);
        if (material) {
            int texture;
            if (set == VICSPRITE_ARMOR_NONE)
                texture = textSlots[text].texture;
            else
                texture = VICSpriteCust::GetArmorSetTexture(race, set, text);
            textSlots[text].set = set;
            textSlots[text].tint = tint;
            if (texture >= 0) {
                unsigned int worn = textSlots[text].flags & 1;
                if (!worn) {
                    material->SetLayerTexture(textSlots[text].layer, texture, *raster, *scene.dictionary);
                    material->SetLayerColor(textSlots[text].layer, VICSpriteCust::GetTintColor(tint));
                }
            }
        }
    }
    return 0;
}

int VICSprite::SetHair(int newHair, int length, int tail, VIScene &scene)
{
    VIRaster *raster = scene.raster;
    if (!raster)
        return -1;
    VIDictionary *dictionary = scene.dictionary;
    if (!dictionary)
        return -1;
    if (textSlots[11].material == -1 || textSlots[12].material == -1 || textSlots[13].material == -1 || textSlots[14].material == -1 || textSlots[15].material == -1)
        return 0;
    hair.style = newHair;
    hair.length = length;
    hair.tail = tail;
    int index = 7;
    if (newHair < 8) {
        index = 0;
        if (newHair >= 0)
            index = newHair;
    }
    int texture = VICSpriteCust::GetHairTexture(index);
    int none = VICSpriteCust::HairNull;
    if (texture < 0) {
        texture = none;
        if (texture < 0)
            return 0;
    }
    int i;
    for (i = 8; i < 11; i++) {
        if (textSlots[i].material != -1) {
            if (i - 8 >= tail)
                raster->GetMaterialPalEntry(palette, textSlots[i].material)->SetLayerTexture(textSlots[i].layer, none, *raster, *dictionary);
            else
                raster->GetMaterialPalEntry(palette, textSlots[i].material)->SetLayerTexture(textSlots[i].layer, texture, *raster, *dictionary);
        }
    }
    for (i = 16; i < 19; i++) {
        if (textSlots[i].material != -1) {
            if (i - 16 >= tail || attached[5] != -1)
                raster->GetMaterialPalEntry(palette, textSlots[i].material)->SetLayerTexture(textSlots[i].layer, none, *raster, *dictionary);
            else
                raster->GetMaterialPalEntry(palette, textSlots[i].material)->SetLayerTexture(textSlots[i].layer, texture, *raster, *dictionary);
        }
    }
    for (i = 11; i < 14; i++) {
        if (i - 11 >= length || attached[5] != -1)
            raster->GetMaterialPalEntry(palette, textSlots[i].material)->SetLayerTexture(textSlots[i].layer, none, *raster, *dictionary);
        else
            raster->GetMaterialPalEntry(palette, textSlots[i].material)->SetLayerTexture(textSlots[i].layer, texture, *raster, *dictionary);
    }
    i = 14;
    if (length >= 2 && tail >= 2 && attached[5] == -1)
        raster->GetMaterialPalEntry(palette, textSlots[i].material)->SetLayerTexture(textSlots[i].layer, texture, *raster, *dictionary);
    else
        raster->GetMaterialPalEntry(palette, textSlots[i].material)->SetLayerTexture(textSlots[i].layer, none, *raster, *dictionary);
    raster->GetMaterialPalEntry(palette, textSlots[15].material)->SetLayerTexture(textSlots[15].layer, texture, *raster, *dictionary);
    return 0;
}

int VICSprite::SetHelm(VICSpriteArmorSet set, VICSpriteTint tint, VIScene &scene)
{
    VIRaster *raster = scene.raster;
    if (nodeIDs[8] == -1)
        return 0;
    if (attached[5] != -1) {
        if (Detach(attached[5], scene) < 0)
            return -1;
        attached[5] = -1;
    }
    if (set != VICSPRITE_ARMOR_NONE) {
        int helm = VICSpriteCust::GetHelm(set);
        if (scene.GetSpriteType(helm) == VISPRITE_SIMPLE) {
            helm = scene.CopySprite(helm, 0);
            if (helm < 0)
                return -1;
            if (raster) {
                VISimpleSprite *sprite = (VISimpleSprite *)scene.Sprite(helm);
                int copy = raster->CopyMaterialPal(sprite->GetMaterialPal(), 0);
                if (copy < 0)
                    return -1;
                raster->MaterialPal(copy);
                for (int i = 0; i < raster->GetMaterialPalSize(copy); i++) {
                    VIMaterial *material = raster->GetMaterialPalEntry(copy, 0);
                    for (int layer = 0; layer < material->layerCount; layer++)
                        material->SetLayerColor(layer, VICSpriteCust::GetTintColor(tint));
                }
                if (sprite->SetMaterialPal(copy, *scene.dictionary, *raster) < 0)
                    return -1;
            }
        }
        if (helm != -1) {
            attached[5] = Attach(helm, nodeIDs[8], scene);
            if (attached[5] < 0)
                return -1;
        }
    }
    return SetHair(hair.style, hair.length, hair.tail, scene) < 0 ? -1 : 0;
}

int VICSprite::CreateParticleEmitters(VIScene &scene)
{
    VIParticleSystem &particles = scene.particles;
    for (int i = 0; i < Emitters().size; i++) {
        if (Emitters()[i].definition != -1) {
            VIParticleDefinition *definition = particles.ParticleDefinition(Emitters()[i].definition);
            if (Emitters()[i].emitter.Create(&particles, definition) < 0)
                return -1;
        }
    }
    return 0;
}

int VICSprite::Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *device, VICollide &collide)
{
    int i;
    int j;
    VIParticleSystem *particles = &scene.particles;
    if (VIHSprite::Release(scene, dictionary, raster, device, collide) < 0)
        return -1;
    for (i = 0; i < 66; i++) {
        for (j = 0; j < 2; j++) {
            if (animations[i].animation[j] >= 0 && scene.ReleaseAnimation(animations[i].animation[j]) < 0)
                return -1;
        }
        for (j = 0; j < 2; j++) {
            if (device && animations[i].sound[j] >= 0 && device->ReleaseSound(animations[i].sound[j], dictionary) < 0)
                return -1;
        }
    }
    if (skins[0] != -1 && scene.ReleaseSprite(skins[0]) < 0)
        return -1;
    if (raster) {
        if (raster->ReleaseMaterialPal(palette, dictionary) < 0)
            return -1;
        if (scene.ReleaseRefMap(bonds) < 0)
            return -1;
        for (i = 0; i < 19; i++) {
            if (textSlots[i].texture != -1)
                raster->ReleaseSurface(textSlots[i].texture, dictionary);
        }
    }
    for (i = 0; i < 3; i++) {
        if (items[i].sprite != -1)
            scene.ReleaseSprite(items[i].sprite);
    }
    if (trail) {
        VITrailFxEnd(trail);
        trail = 0;
    }
    if (device && sound.sound != -1) {
        if (sound.handle != -1)
            device->Stop(sound.handle);
        device->ReleaseSound(sound.sound, dictionary);
    }
    if (particles) {
        for (i = 0; i < Emitters().size; i++) {
            if (Emitters()[i].definition != -1) {
                Emitters()[i].emitter.Destroy();
                particles->ReleaseParticleDefinition(Emitters()[i].definition, dictionary);
            }
        }
    }
    return 0;
}

int VICSprite::Share(VIScene &scene, VIRaster *raster)
{
    int i;
    int j;
    VISoundDevice *device = scene.sound;
    VIParticleSystem *particles = &scene.particles;
    for (i = 0; i < 66; i++) {
        for (j = 0; j < 2; j++) {
            if (animations[i].animation[j] >= 0 && scene.ShareAnimation(animations[i].animation[j]) < 0)
                return -1;
        }
        for (j = 0; j < 2; j++) {
            if (device && animations[i].sound[j] >= 0 && device->ShareSound(animations[i].sound[j]) < 0)
                return -1;
        }
    }
    if (skins[0] != -1 && scene.ShareSprite(skins[0]) < 0)
        return -1;
    if (raster) {
        if (raster->ShareMaterialPal(palette) < 0)
            return -1;
        if (scene.ShareRefMap(bonds) < 0)
            return -1;
    }
    if (animation != -1 && scene.ShareAnimation(animation) < 0)
        return -1;
    if (scene.ShareRefMap(refMap) < 0)
        return -1;
    if (raster) {
        for (i = 0; i < 19; i++) {
            if (textSlots[i].texture != -1)
                raster->ShareSurface(textSlots[i].texture);
        }
    }
    if (device && sound.sound != -1)
        device->ShareSound(sound.sound);
    if (particles) {
        for (i = 0; i < Emitters().size; i++) {
            if (Emitters()[i].definition != -1)
                particles->ShareParticleDefinition(Emitters()[i].definition);
        }
    }
    return 0;
}

int VICSprite::Init(VICSpriteSkelType newSkeleton, VICSpriteRace newRace, VICSpriteSex newSex, float newScale, int holds)
{
    if (Clear() < 0)
        return -1;
    if (VIHSprite::Init() < 0)
        return -1;
    if (holds)
        flags |= 1;
    else
        flags &= ~1;
    scale = newScale;
    skeleton = newSkeleton;
    race = newRace;
    sex = newSex;
    return 0;
}

int VICSprite::SetDefaults(VIScene &scene)
{
    playing[0].animation = VICSPRITE_IDLE;
    playing[0].play = AddPlay(animations[VICSPRITE_IDLE].animation[0], AnimType(VICSPRITE_IDLE), AnimSpeed(VICSPRITE_IDLE), scene);
    if (playing[0].play < 0)
        return -1;
    if (skeleton == 1) {
        playing[1].animation = VICSPRITE_IDLE;
        playing[1].play = AddPlay(animations[VICSPRITE_IDLE].animation[1], AnimType(VICSPRITE_IDLE), AnimSpeed(VICSPRITE_IDLE), scene);
        if (playing[1].play < 0)
            return -1;
    }
    attached[3] = AttachSkin(skins[0], scene);
    if (attached[3] < 0)
        return -1;
    blink = scene.GetTime() + rand() % 20000 + 20000;
    capsule.Set(VIVect3(0.0f, 0.0f, 0.0f), VIVect3(0.0f, 1.0f, 0.0f), 2.0f, 0.5f);
    if (scene.raster && SetHair(0, 2, 1, scene) < 0)
        return -1;
    return 0;
}

int VICSprite::SetAnimPriorities()
{
    animations[0].priority[0] = 2;
    animations[1].priority[0] = 2;
    animations[2].priority[0] = 2;
    animations[3].priority[0] = 2;
    animations[4].priority[0] = 2;
    animations[5].priority[0] = 2;
    animations[6].priority[0] = 2;
    animations[7].priority[0] = 3;
    animations[8].priority[0] = 3;
    animations[9].priority[0] = 3;
    animations[10].priority[0] = 2;
    animations[11].priority[0] = 2;
    animations[12].priority[0] = 2;
    animations[13].priority[0] = 2;
    animations[14].priority[0] = 7;
    animations[15].priority[0] = 0;
    animations[16].priority[0] = 1;
    animations[17].priority[0] = 2;
    animations[18].priority[0] = 6;
    animations[22].priority[0] = 5;
    animations[23].priority[0] = 5;
    animations[24].priority[0] = 5;
    animations[25].priority[0] = 5;
    animations[26].priority[0] = 5;
    animations[27].priority[0] = 5;
    animations[28].priority[0] = 5;
    animations[29].priority[0] = 5;
    animations[30].priority[0] = 5;
    animations[31].priority[0] = 5;
    animations[32].priority[0] = 5;
    animations[33].priority[0] = 5;
    animations[34].priority[0] = 4;
    animations[35].priority[0] = 5;
    animations[36].priority[0] = 5;
    animations[37].priority[0] = 5;
    animations[38].priority[0] = 5;
    animations[39].priority[0] = 5;
    animations[40].priority[0] = 5;
    animations[41].priority[0] = 5;
    animations[42].priority[0] = 5;
    animations[43].priority[0] = 5;
    animations[44].priority[0] = 5;
    animations[45].priority[0] = 5;
    animations[46].priority[0] = 5;
    animations[50].priority[0] = 5;
    animations[51].priority[0] = 5;
    animations[52].priority[0] = 5;
    animations[53].priority[0] = 5;
    animations[56].priority[0] = 4;
    animations[57].priority[0] = 4;
    animations[59].priority[0] = 4;
    animations[60].priority[0] = 4;
    animations[61].priority[0] = 4;
    animations[63].priority[0] = 4;
    animations[64].priority[0] = 4;
    animations[65].priority[0] = 4;
    animations[0].priority[1] = 2;
    animations[1].priority[1] = 6;
    animations[2].priority[1] = 6;
    animations[3].priority[1] = 6;
    animations[4].priority[1] = 6;
    animations[5].priority[1] = 6;
    animations[6].priority[1] = 6;
    animations[7].priority[1] = 7;
    animations[8].priority[1] = 3;
    animations[9].priority[1] = 3;
    animations[10].priority[1] = 6;
    animations[11].priority[1] = 6;
    animations[12].priority[1] = 6;
    animations[13].priority[1] = 6;
    animations[14].priority[1] = 8;
    animations[15].priority[1] = 0;
    animations[16].priority[1] = 1;
    animations[17].priority[1] = 1;
    animations[18].priority[1] = 7;
    animations[22].priority[1] = 5;
    animations[23].priority[1] = 5;
    animations[24].priority[1] = 5;
    animations[25].priority[1] = 5;
    animations[26].priority[1] = 5;
    animations[27].priority[1] = 5;
    animations[28].priority[1] = 5;
    animations[29].priority[1] = 5;
    animations[30].priority[1] = 5;
    animations[31].priority[1] = 5;
    animations[32].priority[1] = 5;
    animations[33].priority[1] = 5;
    animations[34].priority[1] = 4;
    animations[35].priority[1] = 5;
    animations[36].priority[1] = 5;
    animations[37].priority[1] = 5;
    animations[38].priority[1] = 5;
    animations[39].priority[1] = 5;
    animations[40].priority[1] = 5;
    animations[41].priority[1] = 5;
    animations[42].priority[1] = 5;
    animations[43].priority[1] = 7;
    animations[44].priority[1] = 7;
    animations[45].priority[1] = 5;
    animations[46].priority[1] = 5;
    animations[50].priority[1] = 5;
    animations[51].priority[1] = 5;
    animations[52].priority[1] = 6;
    animations[53].priority[1] = 6;
    animations[56].priority[1] = 4;
    animations[57].priority[1] = 4;
    animations[59].priority[1] = 4;
    animations[60].priority[1] = 4;
    animations[61].priority[1] = 4;
    animations[63].priority[1] = 4;
    animations[64].priority[1] = 4;
    animations[65].priority[1] = 4;
    return 0;
}

int VICSprite::SetAnimSoundChannels()
{
    if (skeleton != 1) {
        animations[0].soundChannel = 0;
        animations[1].soundChannel = 0;
        animations[2].soundChannel = 0;
        animations[3].soundChannel = 0;
        animations[4].soundChannel = 0;
        animations[5].soundChannel = 0;
        animations[6].soundChannel = 0;
        animations[7].soundChannel = 0;
        animations[8].soundChannel = 0;
        animations[9].soundChannel = 0;
        animations[10].soundChannel = 0;
        animations[11].soundChannel = 0;
        animations[12].soundChannel = 0;
        animations[13].soundChannel = 0;
        animations[14].soundChannel = 0;
        animations[15].soundChannel = 0;
        animations[16].soundChannel = 0;
        animations[17].soundChannel = 0;
        animations[18].soundChannel = 0;
        animations[22].soundChannel = 0;
        animations[23].soundChannel = 0;
        animations[24].soundChannel = 0;
        animations[25].soundChannel = 0;
        animations[26].soundChannel = 0;
        animations[27].soundChannel = 0;
        animations[28].soundChannel = 0;
        animations[29].soundChannel = 0;
        animations[30].soundChannel = 0;
        animations[31].soundChannel = 0;
        animations[32].soundChannel = 0;
        animations[33].soundChannel = 0;
        animations[34].soundChannel = 0;
        animations[35].soundChannel = 0;
        animations[36].soundChannel = 0;
        animations[37].soundChannel = 0;
        animations[38].soundChannel = 0;
        animations[39].soundChannel = 0;
        animations[40].soundChannel = 0;
        animations[41].soundChannel = 0;
        animations[42].soundChannel = 0;
        animations[43].soundChannel = 0;
        animations[44].soundChannel = 0;
        animations[45].soundChannel = 0;
        animations[46].soundChannel = 0;
        animations[50].soundChannel = 0;
        animations[51].soundChannel = 0;
        animations[52].soundChannel = 0;
        animations[53].soundChannel = 0;
        animations[56].soundChannel = 0;
        animations[57].soundChannel = 0;
        animations[59].soundChannel = 0;
        animations[60].soundChannel = 0;
        animations[61].soundChannel = 0;
        animations[63].soundChannel = 0;
        animations[64].soundChannel = 0;
    } else {
        animations[0].soundChannel = 1;
        animations[1].soundChannel = 1;
        animations[2].soundChannel = 1;
        animations[3].soundChannel = 1;
        animations[4].soundChannel = 1;
        animations[5].soundChannel = 1;
        animations[6].soundChannel = 1;
        animations[7].soundChannel = 1;
        animations[8].soundChannel = 1;
        animations[9].soundChannel = 1;
        animations[10].soundChannel = 1;
        animations[11].soundChannel = 1;
        animations[12].soundChannel = 1;
        animations[13].soundChannel = 1;
        animations[14].soundChannel = 1;
        animations[15].soundChannel = 1;
        animations[16].soundChannel = 1;
        animations[17].soundChannel = 1;
        animations[18].soundChannel = 1;
        animations[22].soundChannel = 0;
        animations[23].soundChannel = 0;
        animations[24].soundChannel = 0;
        animations[25].soundChannel = 0;
        animations[26].soundChannel = 0;
        animations[27].soundChannel = 0;
        animations[28].soundChannel = 0;
        animations[29].soundChannel = 0;
        animations[30].soundChannel = 0;
        animations[31].soundChannel = 0;
        animations[32].soundChannel = 0;
        animations[33].soundChannel = 0;
        animations[34].soundChannel = 0;
        animations[35].soundChannel = 0;
        animations[36].soundChannel = 0;
        animations[37].soundChannel = 0;
        animations[38].soundChannel = 0;
        animations[39].soundChannel = 0;
        animations[40].soundChannel = 0;
        animations[41].soundChannel = 0;
        animations[42].soundChannel = 0;
        animations[43].soundChannel = 0;
        animations[44].soundChannel = 0;
        animations[45].soundChannel = 0;
        animations[46].soundChannel = 0;
        animations[50].soundChannel = 0;
        animations[51].soundChannel = 0;
        animations[52].soundChannel = 0;
        animations[53].soundChannel = 0;
        animations[56].soundChannel = 0;
        animations[57].soundChannel = 0;
        animations[59].soundChannel = 0;
        animations[60].soundChannel = 0;
        animations[61].soundChannel = 0;
        animations[63].soundChannel = 0;
        animations[64].soundChannel = 0;
    }
    return 0;
}

int VICSprite::Clear()
{
    int i;
    if (VIHSprite::Clear() < 0)
        return -1;
    type = VISPRITE_CSPRITE;
    flags = 1;
    palette = -1;
    bonds = -1;
    dead = 0;
    nextAction = 0;
    lastAction = -1;
    playing[0].animation = VICSPRITE_IDLE;
    playing[0].play = -1;
    playing[0].f8 = VIPLAYBACK_LOOP;
    playing[0].sound = -1;
    before[0] = playing[0];
    playing[1] = playing[0];
    before[1] = before[0];
    blink = 0;
    f11B8 = 0;
    trailLook.slot = 0;
    trailLook.color = VIColor32F(0.05f, 0.05f, 0.3f, 1.0f);
    trailTime = 0;
    trail = 0;
    trailAction = -1;
    skins[0] = -1;
    for (i = 0; i < 3; i++) {
        items[i].node = -1;
        items[i].type = VICSPRITE_ATTACK_NONE;
        items[i].sprite = -1;
    }
    for (i = 0; i < 9; i++)
        nodeIDs[i] = -1;
    for (i = 0; i < 6; i++)
        attached[i] = -1;
    return 0;
}
