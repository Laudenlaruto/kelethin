// VICSprite: blows, death, robes and what is in the hands.
#include "vicsprite.h"
#include "viscene.h"
#include "visounddevice.h"
#include "vimaterial.h"
#include "viraster_class.h"

int VICSprite::SetAttackAction(VICSpriteAttachSlot slot, VIScene &scene)
{
    if ((unsigned int)slot >= 2)
        return -1;
    int action;
    if (items[0].type == 2 || items[0].type == 4 || items[0].type == 6) {
        switch (items[0].type) {
        case 2:
            action = 26;
            break;
        case 4:
            action = 42;
            break;
        case 6:
            action = 29;
            break;
        default:
            return -1;
        }
    } else {
        switch (items[slot].type) {
        case 11:
            if (slot == 0)
                action = 23;
            else
                action = 22;
            break;
        case 1:
            if (slot == 0)
                action = 25;
            else
                action = 24;
            break;
        case 3:
            if (slot == 0)
                action = 41;
            else
                action = 40;
            break;
        case 5:
            if (slot == 0)
                action = 28;
            else
                action = 27;
            break;
        case 7:
            action = 31;
            break;
        case 9:
            action = 33;
            break;
        case 8:
            if (slot == 0)
                action = 35;
            else
                action = 32;
            break;
        case 10:
            action = 36;
            break;
        default:
            return -1;
        }
    }
    return StartAction((VICSpriteAnimID)action, scene);
}

int VICSprite::SetAttackAltAction(VICSpriteAttachSlot slot, VIScene &scene)
{
    if ((unsigned int)slot >= 2)
        return -1;
    int action;
    if (items[0].type == 2 || items[0].type == 4 || items[0].type == 6 || items[0].type == 9) {
        switch (items[0].type) {
        case 2:
            action = 42;
            break;
        case 4:
            action = 29;
            break;
        case 6:
            action = 26;
            break;
        case 9:
            action = 33;
            break;
        default:
            return -1;
        }
    } else {
        switch (items[slot].type) {
        case 1:
            if (slot == 0)
                action = 41;
            else
                action = 40;
            break;
        case 3:
            if (slot == 0)
                action = 28;
            else
                action = 27;
            break;
        case 5:
        case 11:
            if (slot == 0)
                action = 25;
            else
                action = 24;
            break;
        case 7:
            action = 31;
            break;
        case 8:
            if (slot == 0)
                action = 35;
            else
                action = 32;
            break;
        case 10:
            action = 36;
            break;
        default:
            return -1;
        }
    }
    return StartAction((VICSpriteAnimID)action, scene);
}

int VICSprite::SetDeath(int isDead, int now, VIScene &scene)
{
    VISoundDevice *sound = scene.sound;
    dead = isDead;
    if (!isDead)
        return 0;
    int i;
    if (now) {
        for (i = 0; i < 2; i++) {
            if (playing[i].play != -1) {
                if (ErasePlay(playing[i].play, scene) < 0)
                    return -1;
                if (sound && playing[i].sound != -1) {
                    sound->Stop(playing[i].sound);
                    playing[i].sound = -1;
                }
                playing[i].play = -1;
                playing[i].animation = (VICSpriteAnimID)0;
            }
            if (before[i].play != -1) {
                if (ErasePlay(before[i].play, scene) < 0)
                    return -1;
                if (sound && before[i].sound != -1) {
                    sound->Stop(before[i].sound);
                    before[i].sound = -1;
                }
                before[i].play = -1;
                before[i].animation = (VICSpriteAnimID)0;
            }
        }
    }
    if (SetLocomotion((VICSpriteAnimID)14, scene) >= 0) {
    if (now) {
        for (i = 0; i < 2; i++) {
            if (playing[i].play != -1)
                SetPlayFrame(playing[i].play, scene.Animation(plays[playing[i].play].animation)->GetNumFramesPerNode() - 1, scene);
        }
    }
        return 0;
    }
    return -1;
}

int VICSprite::SetRobe(int wears, int robe, VICSpriteTint tint, VIScene &scene)
{
    VIRaster *raster = scene.raster;
    if (!raster)
        return -1;
    int i;
    if (wears) {
        for (i = 0; i < 5; i++) {
            if (textSlots[i].material != -1) {
                VIMaterial *material = raster->GetMaterialPalEntry(palette, textSlots[i].material);
                if (material) {
                    int texture = VICSpriteCust::GetRobeTexture(robe, (VICSpriteTextSlot)i);
                    if (texture >= 0) {
                        textSlots[i].flags |= 1;
                        material->SetLayerTexture(textSlots[i].layer, texture, *raster, *scene.dictionary);
                        material->SetLayerColor(textSlots[i].layer, VICSpriteCust::GetTintColor(tint));
                    }
                }
            }
        }
    } else {
        for (i = 0; i < 5; i++) {
            if (textSlots[i].flags & 1) {
                textSlots[i].flags &= ~1;
                SetArmorSlot((VICSpriteArmorSlot)i, textSlots[i].set, textSlots[i].tint, scene);
            }
        }
    }
    return 0;
}

int VICSprite::SetItemAction(int slot, VIScene &scene)
{
    int attach = -1;
    int action = playing[slot].animation;
    if (action == 25 || action == 28 || action == 35 || action == 41)
        attach = attached[0];
    else if (action == 24 || action == 27 || action == 32 || action == 40 || action == 31 || action == 33)
        attach = attached[1];
    if (attach == -1)
        return 0;
    {
        int index = GetAttachSprite(attach);
        if (scene.GetSpriteType(index) == VISPRITE_HSPRITE) {
            VIHSprite *item = (VIHSprite *)scene.Sprite(index);
            if (item->EraseAllPlay(scene) < 0)
                return -1;
            if (item->AddPlay(item->animation, VIPLAYBACK_ONCE, animations[action].speed, scene) < 0)
                return -1;
        }
    }
    return 0;
}
