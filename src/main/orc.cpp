// Unit main/Orc.
#include "../ptrint.h"
#include "monsters.h"
#include "list.h"
#include "fx.h"
#include "attribute.h"
#include "vec.h"

inline float length3(const Point3 &a) { return sqrtf(a.x * a.x + a.y * a.y + a.z * a.z); }

extern int bossMeterCurrent;            // the boss's health, as the boss meter shows it
extern char bossMeterName[];            // the text key of the boss's name
extern "C" char *strcpy(char *dst, const char *src);
extern "C" int sprintf(char *dst, const char *fmt, ...);
void soundResetStream(int stream);
void soundStartMusic(char *name, int flags);

void modelDrawAttachment(_modelHeader *m, _texture *tex, int a, _modelHeader *parent, _drawRecord *rec, unsigned long hide, int b,
                         int lod);


// Another orc calling an alert (kind 0) sends an orc still idle or wandering (state 0 or 1) to where; with its shield up
// (f458), an orc walking or running (state 3 or 5) turns to fight (state 16) at an alert of kind 2 from within about 55
// degrees of the way it faces.
void Orc::msg_alert(int kind, float radius, Point3 where, GameObject *who)
{
    if (kind == 0) {
        if (who && typeid(*who) == typeid(Orc) && (unsigned short)state < 2) {
            setState(2);
            wanderTarget = where;
        }
    } else if (kind == 2) {
        if (f458 != 0) {
            if (who) {
                if (state == 3 || state == 5) {
                    int r = iatan2(who->pos.y - pos.y, who->pos.x - pos.x);
                    if ((unsigned)(r - heading + 0x270F) < 0x4E1F)
                        setState(16);
                }
            }
        }
    }
}

// Draws it (the weapon effect of its attacks first while f3CC is set), then its weapon (f3CC), shield (f458) and, in mode 4,
// the helmet and its plume (f464) of the gear table on top; each model's texture is 17 entries after it.
void Orc::msg_draw()
{
    if (f3CC)
        fxRunWeapon(&attack, (_modelHeader *)gear[f3CC].anim, &fxState, pos, heading,
                    (_modelHeader *)resources[1].anim, (AnimationState *)&animation, 0.5f, state == 6, 0, speedScale, 0);
    _drawRecord *rec = draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
    if (f3CC)
        modelDrawAttachment((_modelHeader *)gear[f3CC].anim, (_texture *)gear[f3CC + 17].anim, 0,
                            (_modelHeader *)resources[1].anim, rec, -1, -1, 0);
    if (f458)
        modelDrawAttachment((_modelHeader *)gear[f458].anim, (_texture *)gear[f458 + 17].anim, 0,
                            (_modelHeader *)resources[1].anim, rec, -1, -1, 0);
    if (f45C == 4) {
        modelDrawAttachment((_modelHeader *)gear[6].anim, (_texture *)gear[23].anim, 0, (_modelHeader *)resources[1].anim,
                            rec, -1, -1, 0);
        if (f464)
            modelDrawAttachment((_modelHeader *)gear[17].anim, (_texture *)gear[34].anim, 0,
                                (_modelHeader *)resources[1].anim, rec, -1, -1, 0);
    }
}

// Orc::addCommander (0x22B7C8, takes the first free entry of the static ListHead _3Orc$m_commanderList[20]) is not matched:
// retail walks a pointer (addiu a0,v1,4 at the loop head, entered through `b` to the i < 20 test); the pointer, index and
// `for (; i < 20; i++, p = q + 1)` forms all give gcc's rotated loop (0x54-0x58 bytes against 0x50).

extern "C" int strcmp(const char *a, const char *b);
extern char engineCurrentLevelName[];

// Except on one level, the meter follows its hit points.
void SuperOrc::msg_hurt(float damage, GameObject *from, int kind)
{
    Creature::msg_hurt(damage, from, kind);
    if (strcmp(engineCurrentLevelName, "gothic1") != 0) {
        strcpy(bossMeterName, "SuperOrc");
        bossMeterCurrent = (int)hitPoints;
    }
}

// The trigger puts the super orc on the boss meter and starts the boss music, one of four tracks.
void SuperOrc::msg_trigger(int id)
{
    char name[32];
    strcpy(bossMeterName, "SuperOrc");
    bossMeterCurrent = (int)hitPoints;
    soundResetStream(0);
    sprintf(name, "mx_boss_generic%d_l.vag", (eRand() & 3) + 1);
    soundStartMusic(name, 0x103);
}

void modelSetRelightAttachment(Point3 pos);

// Draws it with its weapon trail and, relit with its own ambient offset, its second model.
void SuperOrc::msg_draw()
{
    fxRunWeapon(&attack, (_modelHeader *)resources[15].anim,
                &fxState, pos, heading, (_modelHeader *)resources[1].anim,
                (AnimationState *)&animation, 0.5f, state == 6, 0, speedScale, 0);
    _drawRecord *rec = draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
    modelSetRelightAttachment(pos);
    lightSetAmbientOffset(attack.pad18);
    modelDrawAttachment((_modelHeader *)resources[15].anim, (_texture *)resources[16].anim, 0,
                        (_modelHeader *)resources[1].anim, rec, -1, -1, 0);
    lightResetOptionalParams();
    modelResetOptionalParams();
}

void animGlobalSync(AnimationState *a);
extern int g_BloodLevel;
extern char netNetworkMode;
void objectAddToRunList(GameObject *o);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
// The orc's states: 0 idle, 1 wander, 2 walk, 3 run, 14 goes to its commander, 17 spawns.
void Orc::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    flags64 &= ~0x200LL;
    switch (newState) {
    case 17:
        flags &= ~9;
        setWeapon();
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
        f100 = stunStart + eRand() % 0x3C + 0x78;
        if (f45C == 4)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[39].anim, 0.3f, 3);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[eRand() % 3 * 2 + 31].anim, 0.3f, 3);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(300);
        if (f45C == 2 || f45C == 3 || f45C == 5) {
            moveSpeed = 90.0f;
            animAddTransitionTo(&animation, (AnimationHeader *)resources[(eRand() & 1) + 41].anim, 0.3f, 3);
        } else {
            moveSpeed = 80.0f;
            animAddTransitionTo(&animation, (AnimationHeader *)resources[(eRand() & 1) + 43].anim, 0.3f, 3);
        }
        animGlobalSync(&animation);
        break;
    case 2:
        resetRouting();
        if (f45C == 2 || f45C == 3 || f45C == 5) {
            moveSpeed = 90.0f;
            animAddTransitionTo(&animation, (AnimationHeader *)resources[(eRand() & 1) + 41].anim, 0.3f, 3);
        } else {
            moveSpeed = 170.0f;
            animAddTransitionTo(&animation, (AnimationHeader *)resources[(eRand() & 1) + 17].anim, 0.3f, 3);
        }
        animGlobalSync(&animation);
        break;
    case 14:
        resetRouting();
        if (enemies.first) {
            Orc *c = findCommander();
            if (c) {
                wanderTarget = c->pos;
                Point3 d = ((Creature *)enemies.first->object)->pos - c->pos;
                d *= 1.0f / length3(d);
                wanderTarget -= d * 150.0f;
            } else {
                wanderTarget.x = wanderTarget.y = 0.0f;
            }
        }
        if (f45C == 5) {
            moveSpeed = 130.0f;
            animAddTransitionTo(&animation, (AnimationHeader *)resources[(eRand() & 1) + 15].anim, 0.3f, 3);
        } else {
            moveSpeed = 170.0f;
            animAddTransitionTo(&animation, (AnimationHeader *)resources[(eRand() & 1) + 17].anim, 0.3f, 3);
        }
        f100 = stunStart + 0x3C;
        animGlobalSync(&animation);
        break;
    case 3:
        resetRouting();
        if (f45C == 2 || f45C == 3 || f45C == 5) {
            moveSpeed = 90.0f;
            animAddTransitionTo(&animation, (AnimationHeader *)resources[(eRand() & 1) + 41].anim, 0.3f, 3);
        } else if (f45C == 0) {
            moveSpeed = 170.0f;
            animAddTransitionTo(&animation, (AnimationHeader *)resources[(eRand() & 1) + 17].anim, 0.3f, 3);
        } else {
            moveSpeed = 80.0f;
            animAddTransitionTo(&animation, (AnimationHeader *)resources[(eRand() & 1) + 43].anim, 0.3f, 3);
        }
        animGlobalSync(&animation);
        break;
    case 4:
        if (f45C == 2 || f45C == 3 || f45C == 5) {
            moveSpeed = 130.0f;
            animAddTransitionTo(&animation, (AnimationHeader *)resources[(eRand() & 1) + 15].anim, 0.3f, 3);
        } else {
            moveSpeed = 170.0f;
            animAddTransitionTo(&animation, (AnimationHeader *)resources[(eRand() & 1) + 17].anim, 0.3f, 3);
        }
        if (state == 3)
            f100 = stunStart + eRand() % 0x78 + 0x28;
        animGlobalSync(&animation);
        break;
    case 13:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[eRand() % 3 * 2 + 31].anim, 0.1f, 3);
        f100 = stunStart + eRand() % 0xF0 + 0xF0;
        break;
    case 5:
        if (f45C == 4)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[38].anim, 0.1f, 3);
        else if (f45C == 5)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[40].anim, 0.1f, 3);
        else if (f458)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[28].anim, 0.1f, 3);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[eRand() % 3 * 2 + 30].anim, 0.1f, 3);
        break;
    case 16:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[28].anim, 0.1f, 3);
        f100 = stunStart + 0x78;
        flags64 |= 0x200;
        break;
    case 6:
        if (f45C == 4) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[38].anim, 0.1f, 3);
            animAddOneShot(&animation, (AnimationHeader *)resources[22].anim, 0.1f, 0.1f, 8);
        } else if (f45C == 5) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[40].anim, 0.1f, 3);
            animAddOneShot(&animation, (AnimationHeader *)resources[23].anim, 0.1f, 0.1f, 8);
        } else {
            if (f458)
                animAddTransitionTo(&animation, (AnimationHeader *)resources[28].anim, 0.1f, 3);
            else
                animAddTransitionTo(&animation, (AnimationHeader *)resources[eRand() % 3 * 2 + 30].anim, 0.1f, 3);
            if (f3CC == 1 || f3CC == 3 || f3CC == 5)
                animAddOneShot(&animation, (AnimationHeader *)resources[(eRand() & 1) + 19].anim, 0.1f, 0.1f, 8);
            else if ((f45C == 1 && eRand() % 3 == 0) || ((unsigned)(f45C - 2) < 2 && (unsigned short)(eRand() & 1) == 0))
                animAddOneShot(&animation, (AnimationHeader *)resources[eRand() % 3 + 24].anim, 0.1f, 0.1f, 8);
            else
                animAddOneShot(&animation, (AnimationHeader *)resources[eRand() % 3 + 19].anim, 0.1f, 0.1f, 8);
        }
        f100 = eRand() % 10 + 10;
        break;
    case 9:
        if (f45C == 4)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[39].anim, 0.3f, 3);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[eRand() % 3 * 2 + 31].anim, 0.3f, 3);
        break;
    case 8:
        if (state == 9 || (state == 6 && (animation.status & 8))) {
            newState = state;
        } else
            animAddOneShot(&animation, (AnimationHeader *)resources[(eRand() & 3) + 11].anim, 0.1f, 0.1f, 0x10);
        break;
    case 10: {
        if ((unsigned)(f45C - 2) < 2)
            deleteCommander();
        else
            leaveCommander();
        c28 = 0x46;
        int drop = 0;
        dropItem(6);
        dropItem(7);
        if ((g_BloodLevel >= 2 || netNetworkMode) && hurtFlags == 8 && eRand() % 100 < 25) {
            unsigned short r = eRand() % 5;
            drop = r + 1;
            if (!((chunkSet & 0x400000) && (unsigned)(r - 3) < 2) && (!(chunkSet & 0x800000) || (unsigned)(r - 1) >= 2))
                dropItem(drop);
            else
                drop = 0;
        }
        int a;
        if ((unsigned)(f45C - 2) < 2) a = 3;
        else if (drop == 1) a = 6;
        else if (drop == 2) a = 4;
        else if (drop == 3) a = 5;
        else if (drop == 4) a = 7;
        else if (drop == 5) a = 8;
        else a = eRand() % 5 + 4;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[a].anim, 0.3f, 6);
        if (!(flags64 & 0x100000000LL)) {
            dropTreasure(pos, heading, 36.0f, 2.0f, 2.8f, 0.6f, 2.4f, 0.25f, 0);
            if (f45C == 4 && eRand() < 0x1F40)
                item::dropItem(pos, "arrows");
        }
        if (!(flags & 2))
            flags &= ~1;
        death();
        break;
    }
    }
    state = newState;
}

// The nearest commander (within 600 units) that is not flagged 8; leaves its own commander first.
Orc *Orc::findCommander()
{
    float best = 360000.0f;
    Orc *found = 0;
    if (list468.first)
        leaveCommander();
    ListHead *l = m_commanderList;
    for (int i = 19; i >= 0; i--, l++) {
        if (!l->first)
            continue;
        Orc *o = (Orc *)l->first->object;
        if (o->flags & 8)
            continue;
        Point3 *a = &pos;
        Point3 *b = &o->pos;
        float dx = a->x - b->x;
        float dy = a->y - b->y;
        float dz = a->z - b->z;
        float d = dx * dx + dy * dy + dz * dz;
        if (d < best) {
            found = o;
            best = d;
        }
    }
    return found;
}

// Picks its weapon (f3CC) from its kind (f45C) and a random number; kind 4 also gets the plume (f464).
void Orc::setWeapon()
{
    unsigned int r = eRand();
    if (f45C == 0 || f45C == 4) {
        if (f45C == 4) {
            f3CC = 2;
            f464 = 1;
        } else if (r & 8) {
            f3CC = 1;
        } else if (r & 0x16) {
            f3CC = 4;
        } else {
            f3CC = 3;
        }
    } else if (f45C == 1) {
        if (r & 0x16)
            f3CC = 5;
        else if (r & 0x32)
            f3CC = 7;
        else
            f3CC = 0xE;
    } else if ((unsigned)(f45C - 2) < 2) {
        f3CC = eRand() % 3 + 0xE;
    }
}

// Takes itself out of the commander list: destroys the entry whose commander is this orc.
void Orc::deleteCommander()
{
    for (int i = 0; i < 20; i++) {
        ListHead *e = &m_commanderList[i];
        if (e->first && e->first->object == this)
            listDestroy(e);
    }
}

// Links itself to the commander found for it (the list at 0x468) and counts itself in the commander's byte at 0x46C; 1 when
// there is one, else 0.
int Orc::joinCommander()
{
    Orc *c = findCommander();
    ListHead *mine = &list468;
    if (c) {
        listOnewayLink(mine, LINKS(c), c);
        ((Orc *)mine->first->object)->f46C++;
        return 1;
    }
    return 0;
}

// Leaves the commander of the list at 0x468: takes itself off the commander's count (byte at 0x46C) and clears the list.
void Orc::leaveCommander()
{
    ListNode *n = list468.first;
    ListHead *mine = &list468;
    if (n) {
        Orc *c = (Orc *)n->object;
        if (c->f46C > 0)
            c->f46C--;
        listDestroy(mine);
        mine->first = 0;
    }
}

// Saves what the orc keeps beyond the creature: f45C, f3CC, f458 and fD0.
int Orc::msg_save(char *buf)
{
    char *start = buf;
    buf += Creature::msg_save(buf);
    *(int *)buf = f45C;
    buf += 4;
    *(int *)buf = f3CC;
    buf += 4;
    *(int *)buf = f458;
    buf += 4;
    *(int *)buf = *(int *)&fD0;
    buf += 4;
    return buf - start;
}

// Reads them back and sets its type again; an orc in state 10 comes back with f464 cleared.
int Orc::msg_load(char *buf)
{
    char *start = buf;
    buf += Creature::msg_load(buf);
    buf += 4;
    f45C = *(int *)(buf - 4);
    buf += 4;
    f3CC = *(int *)(buf - 4);
    buf += 4;
    int t = *(int *)(buf - 4);
    buf += 4;
    f458 = t;
    *(int *)&fD0 = *(int *)(buf - 4);
    initType(1);
    if (state == 10)
        f464 = 0;
    return buf - start;
}

// Draft, same size (0x298), 146/163 aligned: the scheduler hoists the flags64 load above the c28 store in retail and
// keeps the loads of the setParameters floats later; the source order made no difference.
extern GameObject::resourceMap superorcResourceMap[];
void objectAddToSlowRunList(GameObject *o);

SuperOrc::SuperOrc(Point3 pos, short h, char **tags)
    : Creature(pos, h, superorcResourceMap, 10.0f, tags)
{
    turnSpeed = 1.2f;
    flags64 |= 0x8080LL << 22;
    c28 = 0x50;
    radius = 20.0f;
    createdFrame = frameNm;
    species = 9;
    fD8 = 1;
    speedScale = 1.3f;
    moveSpeed = 0;
    damageTaken = 0;
    active = 0;
    state = 0;
    f3C4 = 0;
    f3C8 = 0;
    setParameters(24.0f, 1.4f, 1.95f, 4.2f, 10.5f, 1);
    chunkSet = 0;
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, 0);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[8].anim, 1);
    objectAddToSlowRunList(this);
    setAnimEventFlags(3, 0.1f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(4, 0.3f, 1, 0.8f, 2, 1.3f, 4, 0.0f, 0);
    setAnimEventFlags(5, 1.05f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(6, 0.3f, 1, 0.7f, 2, 0.0f, 0, 0.0f, 0);
    resist[4] = resist[3] = resist[2] = resist[1] = resist[0] = 0.5f;
    finishConstruction();
}

void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void animGlobalSync(AnimationState *a);
void soundFadeStream(int stream);

#define RES(n) ((AnimationHeader *)resources[n].anim)
void SuperOrc::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    switch (newState) {
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        animAddTransitionTo(&animation, RES(11), 0.3f, 0x803);
        animGlobalSync(&animation);
        break;
    case 3:
        resetRouting();
        animAddTransitionTo(&animation, RES(11), 0.3f, 0x803);
        animGlobalSync(&animation);
        break;
    case 5:
        animAddTransitionTo(&animation, RES(7), 0.1f, 3);
        break;
    case 6:
        animAddTransitionTo(&animation, RES(7), 0.1f, 3);
        animAddOneShot(&animation, RES(3), 0.1f, 0.1f, 0x808);
        break;
    case 14:
        animAddTransitionTo(&animation, RES(7), 0.1f, 3);
        animAddOneShot(&animation, RES(4), 0.1f, 0.1f, 0x808);
        break;
    case 13:
        if (enemies.first) {
            GameObject *e = (GameObject *)enemies.first->object;
            if (dist2D(&pos, &e->pos) > 120.0f)
                f3C4 = 1;
            else
                f3C4 = 0;
        }
        f3C0 = 0;
        animAddTransitionTo(&animation, RES(7), 0.1f, 3);
        animAddOneShot(&animation, RES(5), 0.1f, 0.1f, 0x808);
        break;
    case 15:
        animAddTransitionTo(&animation, RES(7), 0.1f, 3);
        animAddOneShot(&animation, RES(10), 0.1f, 0.1f, 0x808);
        break;
    case 16:
        animAddTransitionTo(&animation, RES(7), 0.1f, 3);
        animAddOneShot(&animation, RES(6), 0.1f, 0.1f, 0x808);
        break;
    case 0:
    case 9:
        animAddTransitionTo(&animation, RES(8), 0.3f, 3);
        break;
    case 8:
        if (state == 15) {
            setState(16);
            newState = 16;
        } else
            newState = state;
        break;
    case 10:
        animAddTransitionTo(&animation, RES(12), 0.1f, 0xC);
        dropTreasure(pos, heading, 36.0f, 2.0f, 3.0f, 1.0f, 3.0f, 1.0f, 0);
        death();
        soundFadeStream(0);
        break;
    }
    state = newState;
}
#undef RES

void modelGetCharAttachmentPos(_modelHeader *m, Point3 at, short heading, AnimationState *anim, int n, Point3 *pos, Point3 *dir,
                               float scale);

// The chunk of the model that the lost part (drawFlags) leaves behind.
static inline GutChunk *makeChunk(Creature *s, long drawFlags)
{
    GutChunk *chunk = (GutChunk *)blockAlloc(sizeof(GutChunk));
    if (chunk)
        new (chunk) GutChunk(s->pos, s->heading, (_modelHeader *)s->resources[1].anim, &s->animation, (char *)s->resources[0].id,
                             (char *)s->resources[1].id, (char *)s->resources[2].id, drawFlags, 7, 0, 1.0f);
    return chunk;
}

// Item 1 to 5 (the body parts, marked lost in chunkSet) fall off as a gut chunk; 6 (its weapon) and 7 (its shield) as a physical prop.
void Orc::dropItem(int item)
{
    long drawFlags = 0;
    int which = 0;
    int flags = 0;
    int hand = -1;
    int old = chunkSet;
    int set = old;
    if (item == 1) {
        set |= 0x10000000;
        drawFlags = 0x20406;
        if (old & 1)
            drawFlags = 0x60406;
        if (old & 2) {
            drawFlags ^= 2;
            drawFlags |= 0x80000;
        }
        if (old & 4) {
            drawFlags ^= 6;
            drawFlags |= 0x300000;
        }
        if (old & 8) {
            drawFlags ^= 6;
            drawFlags |= 0xC00000;
        }
        if (old & 0x10) {
            drawFlags ^= 6;
            drawFlags |= 0x3000000;
        }
        if (old & 0x20) {
            drawFlags ^= 6;
            drawFlags |= 0xC000000;
        }
        if (old & 0x40) {
            drawFlags ^= 6;
            drawFlags |= 0x30000000;
        }
        if (old & 0x100)
            drawFlags |= 0x8000L << 16;
        if (old & 0x200)
            drawFlags |= 0x8000L << 17;
        if (old & 0x400)
            drawFlags |= 0x8000L << 18;
        hand = 8;
        if (old & 0x800)
            drawFlags |= 0x8000L << 19;
    } else if (item == 2) {
        drawFlags = 0x800;
        set |= 0x8000000;
        hand = 6;
    } else if (item == 3) {
        drawFlags = 0x10;
        set |= 0x4000000;
        hand = 7;
    } else if (item == 4) {
        drawFlags = 0x1000;
        set |= 0x2000000;
        hand = 4;
    } else if (item == 5) {
        drawFlags = 0x200;
        set |= 0x1000000;
        hand = 5;
    } else if (item == 6) {
        which = f3CC;
        hand = 0;
        f3CC = 0;
        if (which == 2) {
            flags = 0x2000;
            hand = 1;
        } else
            flags = 0x4000;
        flags |= 0x100;
    } else if (item == 7) {
        which = f458;
        flags = 0x4000;
        f458 = 0;
        hand = 3;
    }
    Point3 held = pos;
    if (hand != -1) {
        Point3 dir;
        modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading - 0x4001, &animation, hand, &held, &dir, 1.0f);
    }
    if ((unsigned)(item - 1) < 5) {
        GutChunk *chunk = makeChunk(this, drawFlags);
        if (chunk)
            chunk->body.vel.z += 2.0f;
    } else if (which) {
        flags |= 1;
        PhProp *prop = (PhProp *)blockAlloc(sizeof(PhProp));
        if (prop)
            new (prop) PhProp(held, (char *)gear[0].id, (char *)gear[which].id, (char *)gear[which + 17].id, 1, flags, 0, 1.0f);
    }
    chunkSet = set;
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, set);
}

extern ParticleDef superorcSlamParticle asm("slamParticle_007D7AF0");    // static in the unit; its initialiser is not decompiled yet

// Puts itself in the first free entry of the commander list.
void Orc::addCommander()
{
    for (int i = 0; i < 20; i++) {
        if (!m_commanderList[i].first) {
            listOnewayLink(&m_commanderList[i], LINKS(this), this);
            break;
        }
    }
}

#include "player.h"

// Sets the parameters of its type; the attack list is cleared, then the attack variant in fD0 (1..4) puts one attribute (type 0x18, 0x16, 0x15, 0x17) in
// the first free or matching slot, its power taken from a skill and spread randomly by 20%.
void Orc::initType(bool flag)
{
    glowType = 0;
    flags64 &= ~(0xELL << 32);
    int state = f45C;
    if (state == 0 || state == 4) {
        setParameters(1.1f, 0.8f, 1.1f, 0.8f, 0.8f, !flag);
        flags64 |= 0x8000LL << 18;
    } else if (state == 1) {
        setParameters(2.0f, 2.0f, 1.3f, 2.0f, 2.0f, !flag);
        flags64 |= 0x8000LL << 20;
    } else if ((unsigned)(state - 2) < 2) {
        if (state == 3) {
            radius = 22.0f;
            speedScale = 1.3f;
            setParameters(2.6f, 1.2f, 1.3f, 1.2f, 1.4f, !flag);
        } else {
            setParameters(1.8f, 1.2f, 1.3f, 1.2f, 1.2f, !flag);
        }
        flags64 |= 0x8000LL << 20;
    } else if (state == 5) {
        setParameters(1.3f, 1.0f, 1.3f, 1.0f, 1.0f, !flag);
        flags64 |= 0x8000LL << 19;
        glowType = 6;
    }
    item::description *d = &attack;
    clearAttributes(d);
    int base;
    switch ((ptrint)fD0) {
    case 1:
        if (f45C == 4) {
            glowType = 3;
        } else {
            base = skills[12]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
            float range = (float)base * 0.2f;
            setAttribute(d, 0x18, base, base + (int)(range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
            glowType = 1;
        }
        break;
    case 2:
        if (f45C == 4) {
            glowType = 2;
        } else {
            base = skills[14]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
            float range = (float)base * 0.2f;
            setAttribute(d, 0x16, base, base + (int)(range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
            glowType = 3;
        }
        break;
    case 3:
        if (f45C == 4) {
            glowType = 2;
        } else {
            base = skills[13]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
            float range = (float)base * 0.2f;
            setAttribute(d, 0x15, base, base + (int)(range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
            glowType = 2;
        }
        break;
    case 4: {
            base = skills[26]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
            float range = (float)base * 0.2f;
            setAttribute(d, 0x17, base, base + (int)(range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
            glowType = 4;
            break;
        }
    }
}

// (SuperOrc::msg_run is in superorcrun.cpp)

// Draft (NONMATCHING): Orc::setState, hand written from the jump table (0 and 9 idle, 1..4 walk and run, 5 and 13 transitions,
// 6 attack, 8 hurt, 10 dying, 16 stunned, 17 spawning).

// (Orc::msg_run is in orcrun.cpp)
