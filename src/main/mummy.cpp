// Unit main/Mummy.
#include "../ptrint.h"
#include "spells.h"
#include "monsters.h"
#include "gameobject.h"
#include "fx.h"
#include "attribute.h"

void modelDrawAttachment(_modelHeader *m, _texture *tex, int a, _modelHeader *parent, _drawRecord *rec, unsigned long hide, int b,
                         int lod);
void modelSetRelightAttachment(Point3 at);

// Draws it (the weapon effect of its attacks first while it has a weapon), and the weapon on top, lit by its surroundings.
void Mummy::msg_draw()
{
    if (weapon)
        fxRunWeapon(&attack, (_modelHeader *)resources[weapon].anim, &fxState, pos, heading,
                    (_modelHeader *)resources[1].anim, (AnimationState *)&animation, 0.5f, state == 6, 0, 1.0f, 0);
    _drawRecord *rec = draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
    if (weapon) {
        modelSetRelightAttachment(pos);
        lightSetAmbientOffset(attack.pad18);
        modelDrawAttachment((_modelHeader *)resources[weapon].anim, (_texture *)resources[weapon + 1].anim, 0,
                            (_modelHeader *)resources[1].anim, rec, -1, -1, 0);
        lightResetOptionalParams();
        modelResetOptionalParams();
    }
}

// Saves its type, its weapon and the field at 0xD0 after the creature's part.
int Mummy::msg_save(char *buf)
{
    char *start = buf;
    buf += Creature::msg_save(buf);
    *(int *)buf = type;
    buf += 4;
    *(int *)buf = weapon;
    buf += 4;
    *(int *)buf = *(int *)&fD0;
    buf += 4;
    return buf - start;
}

// Reads them back and sets its type again; a mummy in state 10 comes back without a weapon.
int Mummy::msg_load(char *buf)
{
    char *start = buf;
    buf += Creature::msg_load(buf);
    buf += 4;
    type = *(int *)(buf - 4);
    buf += 4;
    weapon = *(int *)(buf - 4);
    buf += 4;
    *(int *)&fD0 = *(int *)(buf - 4);
    initType(1);
    if (state == 10)
        weapon = 0;
    return buf - start;
}

void modelGetCharAttachmentPos(_modelHeader *m, Point3 at, short heading, AnimationState *anim, int n, Point3 *pos, Point3 *dir,
                               float scale);

// Drops its weapon as a physical prop at the hand and has none afterwards.
void Mummy::dropWeapon()
{
    Point3 held = pos;
    Point3 dir;
    modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading - 0x4000, &animation, 0, &held, &dir, 1.0f);
    PhProp *prop = (PhProp *)blockAlloc(sizeof(PhProp));
    if (prop)
        new (prop) PhProp(held, (char *)resources[0].id, (char *)resources[weapon].id, (char *)resources[weapon + 1].id, 1, 0x4101, 0,
                          1.0f);
    weapon = 0;
}

// Runs its spells at the position of the hand.
void Mummy::runSpells(Point3 p)
{
    Point3 held;
    modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading, &animation, 0, &held, 0, 1.0f);
    for (ListSafeIterator it(&spells, 0); it.back; it.next()) {
        Spell *s = (Spell *)it.back->object;
        if (s)
            s->run(held, heading);
    }
}

// Picks the weapon of its type (types 0 and 2: 0x2C, 1 and 3: 0x30, 4: 0x2E, 5: 0x32).
void Mummy::setWeapon()
{
    switch (type) {
    case 0:
    case 2:
        weapon = 0x2C;
        break;
    case 1:
    case 3:
        weapon = 0x30;
        break;
    case 4:
        weapon = 0x2E;
        break;
    case 5:
        weapon = 0x32;
        break;
    }
}

#include "player.h"

// Sets the parameters of its type (0-5), then the attack its variant (fD0) gives it.
void Mummy::initType(bool flag)
{
    glowType = 0;
    switch (type) {
    case 0:
        setParameters(1.0f, 1.0f, 1.0f, 1.0f, 1.0f, !flag);
        resist[0] = -0.2f;
        resist[3] = 0.5f;
        resist[2] = 0.3f;
        break;
    case 2:
        setParameters(1.2f, 1.2f, 1.2f, 1.2f, 1.2f, !flag);
        resist[0] = -0.2f;
        resist[3] = 0.5f;
        resist[2] = 0.3f;
        break;
    case 1:
        setParameters(1.0f, 1.0f, 1.0f, 1.0f, 1.0f, !flag);
        resist[0] = -0.2f;
        resist[3] = 0.5f;
        resist[2] = 0.3f;
        resist[4] = 0.2f;
        glowType = 6;
        break;
    case 3:
        setParameters(0.8f, 1.0f, 1.0f, 1.0f, 1.0f, !flag);
        resist[0] = -0.2f;
        resist[3] = 0.5f;
        resist[2] = 0.3f;
        resist[4] = 0.2f;
        glowType = 6;
        break;
    case 4:
        setParameters(1.5f, 1.3f, 1.4f, 1.2f, 1.3f, !flag);
        resist[0] = -0.2f;
        resist[3] = 0.5f;
        resist[2] = 0.3f;
        break;
    case 5:
        setParameters(1.3f, 1.0f, 1.0f, 1.2f, 1.2f, !flag);
        resist[0] = -0.2f;
        resist[3] = 0.5f;
        resist[2] = 0.3f;
        resist[4] = 0.2f;
        glowType = 6;
        break;
    }
    item::description *d = &attack;
    clearAttributes(d);
    switch ((ptrint)fD0) {
    case 1:
        {
            int base = skills[25]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
            float range = (float)base * 0.2f;
            setAttribute(d, 0x26, base, base + (int)(range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
        }
        glowType = 7;
        break;
    case 2:
        if (type == 2) {
            {
                int base = skills[14]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
                float range = (float)base * 0.2f;
                setAttribute(d, 0x16, base, base + (int)(range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
            }
            glowType = 3;
        } else {
            {
                int base = skills[13]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
                float range = (float)base * 0.2f;
                setAttribute(d, 0x15, base, base + (int)(range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
            }
            glowType = 2;
        }
        break;
    case 3:
        glowType = 8;
        break;
    case 4:
        fD4 = 1;
        glowType = 8;
        break;
    }
}


void fxCreatureToDust(_modelHeader *model, AnimationState *anim, Point3 at, short heading, float scale, float unused);
void objectAddToRunList(GameObject *o);
void objectAddToDeleteList(GameObject *o);

// The mummy's states: standing (0), wandering (1), chasing (3), fleeing (17), flinching (6, 14), the combo (13), the hit (8),
// death (10: it crumbles to dust, or drops its treasure and falls) and the summoned one's arrival (16).
void Mummy::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    f450 = 0;
    terminateSpell(typeid(SpellConeOfFire));
    switch (newState) {
    case 16:
        flags &= ~9;
        switch (type) {
        case 0:
            weapon = 0x2C;
            break;
        case 2:
            weapon = 0x2C;
            break;
        case 1:
            weapon = 0x30;
            break;
        case 3:
            weapon = 0x30;
            break;
        case 4:
            weapon = 0x2E;
            break;
        case 5:
            weapon = 0x32;
            break;
        }
        initType(0);
        objectAddToRunList(this);
        flags64 |= 0x100000000LL;
        glow.r = newState = 0;
        glow.a = 0x32;
        glow.g2 = glow.g = 0x80;
        glow.b2 = glow.b = 0xFF;
        glow.pad = 0x96;
        glow.r2 = 0;
        // fall through
    case 0:
        if (type == 0 || type == 2)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.1f, 3);
        else if (type == 4)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[25].anim, 0.1f, 3);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[40].anim, 0.1f, 3);
        f100 = stunStart + eRand() % 120;
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        if (type == 0 || type == 2)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[13].anim, 0.1f, 0x803);
        else if (type == 4)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[31].anim, 0.1f, 0x803);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[42].anim, 0.1f, 0x803);
        animGlobalSync(&animation);
        break;
    case 3:
        resetRouting();
        if (state == 6 || state == 14)
            break;
        if (type == 0 || type == 2)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[12].anim, 0.1f, 0x803);
        else if (type == 4)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[30].anim, 0.1f, 0x803);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[42].anim, 0.1f, 0x803);
        animGlobalSync(&animation);
        break;
    case 17:
        resetRouting();
        if (type == 0 || type == 2)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[11].anim, 0.1f, 0x803);
        else if (type == 4)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[29].anim, 0.1f, 0x803);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[41].anim, 0.1f, 0x803);
        animGlobalSync(&animation);
        break;
    case 5:
        if (type == 0 || type == 2)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.1f, 3);
        else if (type == 4)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[20].anim, 0.1f, 3);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[40].anim, 0.1f, 3);
        animGlobalSync(&animation);
        f100 = stunStart + eRand() % 120 + 60;
        break;
    case 15: {
        float t = 0.1f;
        f458 = stunStart + 600;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, t, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[43].anim, t, t, 0x808);
        break;
    }
    case 6:
        if (type != 0 && type != 2)
            animAddOneShot(&animation, (AnimationHeader *)resources[eRand() % 3 + 14].anim, 0.1f, 0.1f, 0x808);
        else
            animAddOneShot(&animation, (AnimationHeader *)resources[(eRand() & 1) + 3].anim, 0.1f, 0.1f, 0x808);
        break;
    case 14:
        animAddOneShot(&animation, (AnimationHeader *)resources[eRand() % 3 + 17].anim, 0.1f, 0.1f, 0x808);
        break;
    case 13: {
        float t = 0.1f;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, t, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[eRand() % 3 + 32].anim, t, t, 0x808);
        f100 = (int)((float)(int)eRand() * (1.0f / 65536.0f) * 120.0f) + 240;
        break;
    }
    case 8:
        if (((state == 6 || state == 14) && (animation.status & 8)) || state == 9) {
            newState = state;
            break;
        }
        if (type == 0 || type == 2)
            animAddOneShot(&animation, (AnimationHeader *)resources[9].anim, 0.1f, 0.1f, 0x10);
        else if (type == 4)
            animAddOneShot(&animation, (AnimationHeader *)resources[24].anim, 0.1f, 0.1f, 0x10);
        else
            animAddOneShot(&animation, (AnimationHeader *)resources[39].anim, 0.1f, 0.1f, 0x10);
        break;
    case 9:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.3f, 3);
        break;
    case 10:
        if (flags64 & 0x1000000) {
            fxCreatureToDust((_modelHeader *)resources[1].anim, &animation, pos, heading, speedScale, bodyOffset);
            flags |= 0x4002;
            flags64 |= 0x20000000000LL;
            objectAddToDeleteList(this);
        } else {
            if (!(flags64 & 0x100000000LL))
                dropTreasure(pos, heading, 36.0f, 2.0f, 1.6f, 0.6f, 1.4f, 0.25f, "mummytongue");
            if (type == 0 || type == 2)
                animAddTransitionTo(&animation, (AnimationHeader *)resources[(eRand() & 1) + 7].anim, 0.3f, 0x806);
            else if (type == 4)
                animAddTransitionTo(&animation, (AnimationHeader *)resources[(eRand() & 1) + 22].anim, 0.3f, 0x806);
            else
                animAddTransitionTo(&animation, (AnimationHeader *)resources[(eRand() & 1) + 37].anim, 0.3f, 0x806);
        }
        dropWeapon();
        death();
        break;
    }
    state = newState;
}

extern GameObject::resourceMap mummyResourceMap[];
int strticmp(const char *a, const char *b);
void objectAddToSlowRunList(GameObject *o);

// The type is picked from the kind name (soldier 2, desert shaman 1, temple shaman 3, elite soldier 4, elite shaman 5,
// else 0), then the armour flags (fF4) and the variant (fD0) per type; then the weapon, the type, the animation and its events.
Mummy::Mummy(Point3 at, short h, char **tags, char *kind) : Creature(at, h, mummyResourceMap, 10.0f, tags)
{
    c28 = 0x1E;
    turnSpeed = 1.2f;
    radius = 15.0f;
    createdFrame = frameNm;
    species = 0x10;
    flags64 |= 0x400010000LL;
    moveSpeed = 0;
    damageTaken = 0;
    active = 0;
    state = 0;
    f450 = 0;
    f454 = 0;
    f458 = 0;
    if (!strticmp(kind, "mummytemplesoldier") || !strticmp(kind, "mummytso"))
        type = 2;
    else if (!strticmp(kind, "mummydesertshaman") || !strticmp(kind, "mummydsh"))
        type = 1;
    else if (!strticmp(kind, "mummytempleshaman") || !strticmp(kind, "mummytsh"))
        type = 3;
    else if (!strticmp(kind, "mummyelitesoldier") || !strticmp(kind, "mummyeso"))
        type = 4;
    else if (!strticmp(kind, "mummyeliteshaman") || !strticmp(kind, "mummyesh"))
        type = 5;
    else
        type = 0;
    chunkSet = 0;
    switch (type) {
    case 0:
        chunkSet = 1 << (eRand() % 3);
        if ((float)(int)eRand() * 0.0000152587890625f < 0.1f)
            *(int *)&fD0 = (eRand() & 1) + 1;
        break;
    case 2:
        chunkSet = 1 << ((eRand() & 3) + 4);
        if ((float)(int)eRand() * 0.0000152587890625f < 0.1f)
            *(int *)&fD0 = (eRand() & 1) + 1;
        break;
    case 1:
        chunkSet = 8;
        break;
    case 3:
        chunkSet = 0x100;
        break;
    case 4:
        chunkSet = 1 << ((eRand() & 1) + 9);
        if ((float)(int)eRand() * 0.0000152587890625f < 0.1f)
            *(int *)&fD0 = (eRand() & 3) + 1;
        break;
    case 5:
        chunkSet = 0x800;
        break;
    }
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
    setWeapon();
    initType(0);
    animInitState(&animation);
    setState(0);
    objectAddToSlowRunList(this);
    setAnimEventFlags(3, 0.1f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(4, 0.15f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x20, 0.2f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x21, 1.5f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x22, 0.2f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0xE, 0.1f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0xF, 0.1f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x10, 0.1f, 1, 0.5f, 1, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x11, 0.1f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x12, 0.1f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x13, 0.1f, 1, 0.5f, 1, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x2B, 0.2f, 1, 0.8f, 2, 0.0f, 0, 0.0f, 0);
    finishConstruction();
}
