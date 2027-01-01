// Unit main/Web.
#include "../ptrint.h"
#include "monsters.h"
#include "web.h"
#include "math3d.h"

extern int bossMeterCurrent;            // the boss's health, as the boss meter shows it
extern char bossMeterName[];            // the text key of the boss's name
extern "C" char *strcpy(char *dst, const char *src);
void soundResetStream(int stream);
void soundStartMusic(char *name, int flags);

// Starts the strand from one point to the other, living 40 frames, f2C a delay after f30.
void Web::start(Point3 a, Point3 b, int delay)
{
    from = a;
    to = b;
    life = 40;
    active = 1;
    f0C = 0;
    f2C = f30 + delay;
    f38 = 0;
}

// Draws the spit, turned a quarter and scaled.
void PoisonProjectile::msg_draw()
{
    Matrix44 mat;
    Point3 at = pos;
    matMakeTransYawScale((Matrix34 *)&mat, at, heading + 0x4000, scale);
    _modelHeader *model = (_modelHeader *)resources[modelIndex].anim;
    _texture *texture = (_texture *)resources[textureIndex].anim;
    Point3 at2 = pos;
    modelDraw(model, texture, 1, at2, (Matrix34 *)&mat,&animation,-1, 0, 0);
}

void objectAddToRunList(GameObject *o);
void animRandomizeTime(AnimationState *a);

// A spit from one point towards another that gives out 300 frames after it starts.
PoisonProjectile::PoisonProjectile(resourceMap *map, int model, int texture, int anim, int unk, Point3 from, Point3 to,
                                   int h, float s, Creature *owner)
    : Projectile(from, owner, map)
{
    scale = s;
    modelIndex = model;
    textureIndex = texture;
    animIndex = anim;
    f60 = unk;
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[animIndex].anim, 1);
    animRandomizeTime(&animation);
    objectAddToRunList(this);
    fA4 = from.z;
    target = to;
    heading = h;
    hit = 0;
    flags |= 1;
    expires = frameNm + 300;
}

extern GameObject::resourceMap smallSpiderResourceMap[];
void objectAddToSlowRunList(GameObject *o);
void animRandomizeTime(AnimationState *a);

extern GameObject::resourceMap spiderResourceMap[];
extern char levelName[];
extern "C" char *strstr(const char *, const char *);

extern ParticleDef particlePoisonDrop;
float gameDifficultyScale();
void objectRadialDamage(GameObject *source, Point3 pos, int maxDamage, float inner, float outer, int kind, int minDamage,
                        int ignoreFlags);
void floorAdd(Point3 pos, short heading, float size, int a, int b);

// Drips poison while it flies, falling by D_004814D0 a frame; when it lands (or is stopped) it plays its sound, leaves a
// splat on the floor, and hurts what is around it; it deletes itself once its time is out.
void PoisonProjectile::msg_run()
{
    animAdvanceAnimation(&animation, &pos, 0, 0);
    int i = 0;
    do {
        Point3 vel;
        Point3 v;
        do {
            v.x = 2.0f * ((float)(int)eRand() * (1.0f / 65536.0f)) - 1.0f;
            v.y = 2.0f * ((float)(int)eRand() * (1.0f / 65536.0f)) - 1.0f;
            v.z = 2.0f * ((float)(int)eRand() * (1.0f / 65536.0f)) - 1.0f;
        } while (v.x * v.x + v.y * v.y + v.z * v.z > 1.0f);
        vel = v;
        vel.x *= 8.0f;
        vel.y *= 8.0f;
        vel.z *= 8.0f;
        P_AddParticle(&particlePoisonDrop, &pos, &vel, 0.0f);
    } while (++i < 4);
    target.z -= 4.949999f;
    int r = move(target);
    if (r) {
        soundPlaySequence((AnimationHeader *)resources[f60].anim, this, 1.0f);
        expires = 0;
        if (r == 1) {
            hit = r;
            float h = worldFindHeight(world, pos, 5.0f);
            if (pos.z < h)
                pos.z = h;
            if (pos.z < fA4 - 24.0f)
                floorAdd(pos, (short)eRand(), (float)(int)(eRand() % 6 + 12), (eRand() & 1) + 4, 0);
        }
        if (hit && owner.first) {
            objectRadialDamage((GameObject *)owner.first->object, pos, (int)(2.0f * gameDifficultyScale()), 12.0f, 40.0f,
                               0x10000, 5, 0);
            addEffect(6, pos);
        }
    }
    if (frameNm >= expires)
        delete this;
}

// Passes through its owner's own kind, and is spent on anything that is not another spit.
void PoisonProjectile::msg_collision(GameObject *other)
{
    if (!owner.first || typeid(*other) != typeid(*(GameObject *)owner.first->object)) {
        if (typeid(*this) != typeid(*other))
            hit = 1;
    }
}

// Draws the spider with the skin of its kind (resources 3 and 4, or 5 and 6, else 1 and 2).
void Spider::msg_draw()
{
    modelSetShadowScale(2.0f);
    if (kind == 1)
        draw((_modelHeader *)resources[3].anim, (_texture *)resources[4].anim, 0);
    else if (kind == 2)
        draw((_modelHeader *)resources[5].anim, (_texture *)resources[6].anim, 0);
    else
        draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
    modelResetOptionalParams();
}

// Whatever it bumps into that has flag 0x40 sets it dying (state 10).
void SmallSpider::msg_collision(GameObject *other)
{
    if (other && state != 10 && (other->flags & 0x40))
        setState(10);
    Creature::msg_collision(other);
}

void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
int soundPlaySound(_vagHeader *snd, Point3 *at, float rate, float volume, float delay);

void Spider::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    if (newState != 3)
        moveSpeed = getWalkSpeed();
    switch (newState) {
    case 0:
        f100 = stunStart + eRand() % 300 + 120;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.3f, 3);
        break;
    case 1:
        resetRouting();
        getSmartRandomDestination(200);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[8].anim, 0.3f, 3);
        break;
    case 3:
        moveSpeed = getRunSpeed();
        resetRouting();
        animAddTransitionTo(&animation, (AnimationHeader *)resources[12].anim, 0.3f, 3);
        break;
    case 5:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[13].anim, 0.09999999404f, 3);
        break;
    case 6:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[13].anim, 0.09999999404f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[9].anim, 0.09999999404f, 0.09999999404f, 8);
        f100 = 0;
        break;
    case 9:
        newState = 8;
    case 8:
        if (state == 6 && (animation.status & 8)) {
            newState = 6;
            break;
        }
        soundPlaySound((_vagHeader *)resources[19 + eRand() % 3].anim, &pos, 1.0f, 1.0f, 0.0f);
        animAddOneShot(&animation, (AnimationHeader *)resources[10].anim, 0.09999999404f, 0.09999999404f, 0x10);
        break;
    case 10:
        dropTreasure(pos, heading, 36.0f, 2.0f, 1.4f, 0.6f, 1.4f, 0.25f, "venomsac");
        if (!(flags & 2)) {
            eRand();
            soundPlaySound((_vagHeader *)resources[17].anim, &pos, 1.0f, 1.0f, 0.0f);
        }
        animAddTransitionTo(&animation, (AnimationHeader *)resources[11].anim, 0.3f, 6);
        if (flags & 2)
            animSetToEnd(&animation);
        death();
        break;
    }
    state = newState;
}

// State 0 waits 120 to 419 frames, 1 wanders to a new spot, 5, 8 and 9 stay in the state it is in, and 10 (dying) leaves a
// splat on the floor, plays one of four death animations and calls death.
void SmallSpider::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    switch (newState) {
    case 0:
        f100 = stunStart + eRand() % 300 + 120;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.3f, 3);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[9].anim, 0.3f, 3);
        break;
    case 5:
    case 8:
    case 9:
        newState = state;
        break;
    case 10:
        flags |= 9;
        floorAdd(pos, (short)eRand(), (float)(int)(eRand() % 10 + 10), 6, 1);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[3 + (eRand() & 3)].anim, 0.3f, 6);
        if (flags & 2)
            animSetToEnd(&animation);
        death();
        break;
    }
    state = newState;
}

// Waits for its wake-up time (state 0), wanders (state 1), and leaves the run list once its death animation is over (state 10).
void SmallSpider::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    if (!objectActivationCheck(600))
        return;
    creatureAdvanceAnimation(1.0f);
    slideBack(1.0f);
    switch (state) {
    case 0:
        if (f100 < stunStart)
            setState(1);
        break;
    case 1:
        smartWander();
        break;
    case 10:
        if (animation.status & 0x80)
            objectRemoveFromRunList(this);
        break;
    }
}

void modelGetCharAttachmentPos(_modelHeader *m, Point3 at, short heading, AnimationState *anim, int n, Point3 *pos,
                               Point3 *dir, float scale);

// While hurt, she sheds a part of herself at each health threshold (180 - 20 * i, i = 2..7): an effect at the part's
// attachment and the matching chunk bits lost. The ints from 0x404 are per-part cooldowns (the frame it may next fire).
void SpiderQueen::msg_hurt(float damage, GameObject *from, int kind)
{
    if (processing)
        return;
    Creature::msg_hurt(damage, from, kind);
    for (int i = 2; i < 8; i++) {
        if (hitPoints <= (float)(180 - i * 20) && f404[i] == 0) {
            f404[i] = stunStart + 20;
            Point3 pt;
            Point3 dir;
            _modelHeader *model = (_modelHeader *)resources[1].anim;
            Point3 at = pos;
            modelGetCharAttachmentPos(model, at, heading, &animation, i, &pt, &dir, speedScale);
            addEffect(3, pt);
            switch (i - 2) {
            case 0: chunkSet |= 0x8021041; break;
            case 1: chunkSet |= 0x42082; break;
            case 2: chunkSet |= 0x184104; break;
            case 3: chunkSet |= 0x10208208; break;
            case 4: chunkSet |= 0x3810410; break;
            case 5: chunkSet |= 0x1400820; break;
            }
        }
    }
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
    strcpy(bossMeterName, "Shelox");
    bossMeterCurrent = (int)hitPoints;
}

extern GameObject::resourceMap spiderQueenResourceMap[];

// The queen of the spiders: her web is a member, so its constructor runs before the body.
SpiderQueen::SpiderQueen(Point3 pos, short h, char **tags)
    : Creature(pos, h, spiderQueenResourceMap, (float)(int)((eRand() & 7) + (eRand() & 7) + 0x20), tags), web(0x29, 0xF0)
{
    heading = h;
    c28 = 100;
    moveSpeed = 120.0f;
    turnSpeed = 0.7f;
    radius = 70.0f;
    createdFrame = frameNm;
    species = 0x13;
    homeRadius = 2000.0f;
    bodyOffset = -50.0f;
    flags64 |= 0x8020002000LL;
    active = 0;
    state = 0;
    speedScale = 1.0f;
    resist[2] = 1.0f;
    mode = 0;
    setParameters(68.0f, 1.4f, 4.0f, 4.2f, 10.5f, 1);
    for (int i = 0; i < 8; i++)
        f404[i] = 0;
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[11].anim, 1);
    animRandomizeTime(&animation);
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, 0);
    objectAddToSlowRunList(this);
    setAnimEventFlags(0x10, 0.3f, 1, 0.5f, 1, 0.7f, 1, 0, 0);
    setAnimEventFlags(0x11, 1.3f, 1, 2.5f, 1, 2.6f, 1, 0, 0);
    setAnimEventFlags(0xC, 0.2f, 1, 0.9f, 2, 1.1f, 1, 0, 0);
    setAnimEventFlags(0x15, 0.4f, 1, 0, 0, 0, 0, 0, 0);
    setAnimEventFlags(0xD, 0.5f, 1, 1.5f, 2, 0, 0, 0, 0);
    setAnimEventFlags(0xE, 0.5f, 1, 1.5f, 2, 0, 0, 0, 0);
    setAnimEventFlags(0xF, 0.5f, 1, 1.5f, 2, 0, 0, 0, 0);
    setAnimEventFlags(4, 0.2f, 1, 0, 0, 0, 0, 0, 0);
    setAnimEventFlags(6, 0.3f, 1, 1.3f, 2, 2.0f, 4, 0, 0);
    setAnimEventFlags(5, 6.0f, 8, 0, 0, 0, 0, 0, 0);
    finishConstruction();
}

// Draws the queen with a big shadow.
void SpiderQueen::msg_draw()
{
    modelSetShadowScale(4.0f);
    draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
    modelResetOptionalParams();
}

// The trigger puts the queen on the boss meter and starts her music.
void SpiderQueen::msg_trigger(int id)
{
    strcpy(bossMeterName, "Shelox");
    bossMeterCurrent = (int)hitPoints;
    soundResetStream(0);
    soundStartMusic("mx_boss_act1_spidboss_l.vag", 0x103);
}

// She can grab what she is fighting when it is charmable and not being knocked back (not in the modes 0x10 and 0x11).
int SpiderQueen::canGrab()
{
    int grab = 0;
    if ((unsigned)(mode - 0x10) >= 2) {
        if (enemies.first) {
            Creature *target = (Creature *)enemies.first->object;
            if ((target->flags & 0x20) && target->slideSpeed == 0.0f)
                grab = 1;
        }
    }
    return grab;
}

// Marks body part `part` as lost; the first eight throw what was showing of them off as a chunk.
void BlackWidow::loseBodyPart(int part)
{
    int valid = 1;
    long long before = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
    switch (part) {
    case 0: chunkSet |= 1; break;
    case 1: chunkSet |= 2; break;
    case 2: chunkSet |= 4; break;
    case 3: chunkSet |= 8; break;
    case 4: chunkSet |= 0x10; break;
    case 5: chunkSet |= 0x20; break;
    case 6: chunkSet |= 0x40; break;
    case 7: chunkSet |= 0x80; break;
    case 8: valid = 0; chunkSet |= 0x100; break;
    case 9: valid = 0; chunkSet |= 0x200; break;
    case 10: valid = 0; chunkSet |= 0x400; break;
    case 11: valid = 0; chunkSet |= 0x800; break;
    }
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
    before &= ~activeChunks;
    if (valid) {
        int model = 0xE;
        if (flags64 & 0x1000000)
            model = 0x10E;
        GutChunk *chunk = (GutChunk *)blockAlloc(0x268);
        if (chunk)
            new (chunk) GutChunk(pos, heading, (_modelHeader *)resources[1].anim, &animation, (char *)resources[0].id,
                                 (char *)resources[1].id, (char *)resources[2].id, before, model, 2, speedScale);
    }
}

void DrawWebSplay(Point3 a, int i, Point3 b, int life, int n, int five, float scale, GameObject *obj,
                  _modelHeader *model, AnimationState *anim);

// Draws the two strands of the trap (each a splay, on the creature it holds) and a sprite at each end.
void WebTrap::msg_draw()
{
    if (f88.first && (((Creature *)f88.first->object)->flags & 0x20)) {
        DrawWebSplay(pos, (signed char)f84, f6C, 0, f98, 10, f9C, (Creature *)f88.first->object,
                     ((Creature *)f88.first->object)->getModel(), &((Creature *)f88.first->object)->animation);
        DrawWebSplay(f54, (signed char)f84, f78, 0, f98, 10, f9C, (Creature *)f88.first->object,
                     ((Creature *)f88.first->object)->getModel(), &((Creature *)f88.first->object)->animation);
    } else {
        DrawWebSplay(pos, (signed char)f84, f6C, 0, f98, 10, f9C, 0, 0, 0);
        DrawWebSplay(f54, (signed char)f84, f78, 0, f98, 10, f9C, 0, 0, 0);
    }
    P_FaceSprite(pos, 0.0f, 9000.0f, 255, 255, 255, f90, f8C, (short)ADDRESS_SEED(this), 1);
    P_FaceSprite(f54, 0.0f, 9000.0f, 255, 255, 255, f90, f8C, (short)(ADDRESS_SEED(this) + 0x4000), 1);
}

void floorAdd(Point3 pos, short heading, float size, int a, int b);

// States: 1 wanders, 3 chases its enemy (growling), 5 waits for a chance to attack, 6 bites, 8 waits for its attack
// animation, 10 (dying) lays down gore and leaves the run list.
void Spider::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    if (!objectActivationCheck(600))
        return;
    int adv = creatureAdvanceAnimation(1.0f);
    if (radius == 48.0f)
        slideBack(0.5f);
    else
        slideBack(1.0f);
    switch (state) {
    case 0:
        break;
    case 1:
        smartWander();
        break;
    case 3:
        if (adv & 1) {
            if (typeid(*this) == typeid(SmallSpider))
                soundPlaySound((_vagHeader *)resources[14].anim, &pos, 2.0f, 1.0f, 0.0f);
            else
                soundPlaySound((_vagHeader *)resources[14].anim, &pos, 1.0f, 1.0f, 0.0f);
        }
        persue2((GameObject *)enemies.first->object, 300.0f, ((GameObject *)enemies.first->object)->radius + radius,
                0.0f);
        break;
    case 5:
        if (bExitStatePersueIdle())
            setState(3);
        break;
    case 6:
        if (adv & 1)
            soundPlaySound((_vagHeader *)resources[15 + (eRand() & 1)].anim, &pos, 1.0f, 1.0f, 0.0f);
        if (enemies.first) {
            if (adv & 2) {
                if (typeid(*this) == typeid(SmallSpider))
                    produceMeleeDamage(36.0f, statA, statB, statC, 4, 0);
                else
                    produceMeleeDamage(36.0f, statA, statB, statC, 0x10004, 0);
                f100 = stunStart + eRand() % 15 + 15;
            }
            if (animation.status & 8)
                turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            f100 = f100 - 1;
        if (f100 <= 0)
            setState(3);
        break;
    case 8:
        if (!(animation.status & 0x10))
            setState(3);
        break;
    case 10:
        if (kind != 2) {
            if ((adv & 4) && !(flags & 2)) {
                int n = 6;
                if (kind == 1)
                    n = 10;
                if (typeid(*this) == typeid(SmallSpider))
                    floorAdd(pos, eRand(), (float)(int)(eRand() % 10 + 30), n, 1);
                else
                    floorAdd(pos, eRand(), (float)(int)(eRand() % 10 + 50), n, 1);
            }
        }
        if (animation.status & 0x80)
            objectRemoveFromRunList(this);
        break;
    }
}
