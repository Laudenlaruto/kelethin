// VICSprite: its face, animations and items.
#include "vicsprite.h"
#include "viscene.h"
#include "vimaterial.h"
#include "viraster_class.h"

class VIRaster;
class VIDictionary;

class VISprite;

int VICSprite::SetFace(int face, VIScene &scene)
{
    VIRaster *raster = scene.raster;
    if (!raster)
        return -1;
    if (textSlots[7].material != -1) {
        VIMaterial *material = raster->GetMaterialPalEntry(palette, textSlots[7].material);
        if (material) {
            int texture = VICSpriteCust::GetFaceTexture(face, sex, race, *scene.dictionary);
            if (texture >= 0)
                material->SetLayerTexture(textSlots[7].layer, texture, *raster, *scene.dictionary);
        }
    }
    return 0;
}

int VICSprite::SetAction(VICSpriteAnimID id, VIScene &scene)
{
    if (skeleton == 1) {
        if (SetAnimation(id, 0, scene))
            lastAction = nextAction;
        if (SetAnimation(id, 1, scene) < 0)
            return -1;
    } else {
        if (SetAnimation(id, 0, scene))
            lastAction = nextAction;
    }
    int number = nextAction;
    nextAction = number + 1;
    return number;
}

int VICSprite::SetLocomotion(VICSpriteAnimID id, VIScene &scene)
{
    if (skeleton == 1) {
        if (SetAnimation(id, 0, scene))
            lastAction = nextAction;
        if (SetAnimation(id, 1, scene) < 0)
            return -1;
    } else {
        if (SetAnimation(id, 0, scene))
            lastAction = nextAction;
    }
    nextAction++;
    return 0;
}

int VICSprite::DetachItem(VICSpriteAttachSlot slot, VIScene &scene)
{
    if (attached[slot] != -1) {
        if (Detach(attached[slot], scene) < 0)
            return -1;
        attached[slot] = -1;
    }
    if (items[slot].sprite != -1) {
        scene.ReleaseSprite(items[slot].sprite);
        items[slot].sprite = -1;
    }
    items[slot].type = VICSPRITE_ATTACK_NONE;
    return 0;
}

// Exact, but only as a loop that runs once: retail has set the numbers 3 and 7 in saved registers before the first call.
// Accepted by the project's owner, 2026-12-28.
int VICSprite::SetSkinsVisible(int visible, VIScene &scene)
{
    if (visible)
        flags |= 2;
    else
        flags &= ~2;
    for (int slot = 3; slot < 4; slot++) {
        if (attached[slot] != -1) {
            int sprite = GetAttachSprite(attached[slot]);
            switch (scene.GetSpriteType(sprite)) {
            case 3:
                ((VISkinSprite *)scene.Sprite(sprite))->SetVisible(visible);
                break;
            case 7:
                ((VILODSprite *)scene.Sprite(sprite))->SetVisible(visible);
                break;
            }
        }
    }
    return 0;
}

int VICSprite::InitTextSlots(VIRaster &raster)
{
    for (int i = 0; i < 19; i++) {
        if (textSlots[i].material != -1) {
            VIMaterial *material = raster.GetMaterialPalEntry(palette, textSlots[i].material);
            textSlots[i].texture = material->GetLayerTexture(textSlots[i].layer);
        }
    }
    return 0;
}
