// Goblin::msg_draw (main/Goblin), on its own with the few declarations it needs: in goblin.cpp its code changed with
// new names in creature.h (4 bytes longer), which kept members out of that header.

#include "monsters.h"

extern GameObject::resourceMap goblinWeaponResourceMap[];    // the weapon and shield models of the goblins

void modelDrawAttachment(_modelHeader *m, _texture *tex, int a, _modelHeader *parent, _drawRecord *rec, unsigned long hide, int b,
                         int lod);

// Draws it (the weapon effect of its attacks first while f3DC is set), then its weapon (f3DC), shield (f3E0) and, in mode 4
// with f3E4 set, the helmet on top; each model's texture is 7 entries after it.
void Goblin::msg_draw()
{
    if (f3DC)
        fxRunWeapon(&attack, (_modelHeader *)goblinWeaponResourceMap[f3DC].anim, &fxState, pos, heading,
                    (_modelHeader *)resources[1].anim, &animation, 0.5f, state == 6, 0, speedScale, 0);
    _drawRecord *rec = draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
    if (f3DC)
        modelDrawAttachment((_modelHeader *)goblinWeaponResourceMap[f3DC].anim, (_texture *)goblinWeaponResourceMap[f3DC + 7].anim, 0,
                            (_modelHeader *)resources[1].anim, rec, -1, -1, 0);
    if (f3E0)
        modelDrawAttachment((_modelHeader *)goblinWeaponResourceMap[f3E0].anim, (_texture *)goblinWeaponResourceMap[f3E0 + 7].anim, 0,
                            (_modelHeader *)resources[1].anim, rec, -1, -1, 0);
    if (f3CC == 4 && f3E4)
        modelDrawAttachment((_modelHeader *)goblinWeaponResourceMap[1].anim, (_texture *)goblinWeaponResourceMap[8].anim, 0,
                            (_modelHeader *)resources[1].anim, rec, -1, -1, 0);
}
