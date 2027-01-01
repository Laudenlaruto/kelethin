// Skeleton::msg_draw (main/Skeleton), on its own with the few declarations it needs (like goblindraw.cpp): in skeleton.cpp
// its code changed with new names in monsters.h.

#include "monsters.h"

extern GameObject::resourceMap skeletonResMap[];    // the weapon, shield and helmet models of the skeletons

void modelDrawAttachment(_modelHeader *m, _texture *tex, int a, _modelHeader *parent, _drawRecord *rec, unsigned long hide, int b,
                         int lod);

// Draws it (the weapon effect of its attacks first while f3D0 is set), then its weapon (f3D0), shield (f460) and, when f464
// is set, the helmet (entry 81) on top; each model's texture is the entry after it.
void Skeleton::msg_draw()
{
    if (f3D0)
        fxRunWeapon(&attack, (_modelHeader *)skeletonResMap[f3D0].anim, &fxState, pos, heading,
                    (_modelHeader *)resources[1].anim, &animation, 0.5f, state == 6, 0, 1.0f, 0);
    _drawRecord *rec = draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
    if (f3D0)
        modelDrawAttachment((_modelHeader *)skeletonResMap[f3D0].anim, (_texture *)skeletonResMap[f3D0 + 1].anim, 0,
                            (_modelHeader *)resources[1].anim, rec, -1, -1, 0);
    if (f460)
        modelDrawAttachment((_modelHeader *)skeletonResMap[f460].anim, (_texture *)skeletonResMap[f460 + 1].anim, 0,
                            (_modelHeader *)resources[1].anim, rec, -1, -1, 0);
    if (f464)
        modelDrawAttachment((_modelHeader *)skeletonResMap[81].anim, (_texture *)skeletonResMap[82].anim, 0,
                            (_modelHeader *)resources[1].anim, rec, -1, -1, 0);
}
