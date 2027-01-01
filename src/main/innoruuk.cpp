// Unit main/Innoruuk.
#include "innoruuk.h"
#include "vec.h"
#include "net.h"

void modelSetRelightAttachment(Point3 pos);
void modelDrawAttachment(_modelHeader *model, _texture *tex, int flags, _modelHeader *parent, _drawRecord *rec,
                         unsigned long mask, int a, int b);
void modelResetOptionalParams();

// Draws it; while hasHammer is set its second model goes on it, relit with its own ambient offset.
void Innoruuk::msg_draw()
{
    _drawRecord *rec = draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
    if (hasHammer) {
        modelSetRelightAttachment(pos);
        lightSetAmbientOffset(attack.pad18);
        modelDrawAttachment((_modelHeader *)resources[0x15].anim, (_texture *)resources[0x16].anim, 0,
                            (_modelHeader *)resources[1].anim, rec, -1, -1, 0);
        lightResetOptionalParams();
        modelResetOptionalParams();
    }
}

// Whether the shock already went through `o`.
int HateProjectile::alreadyChained(GameObject *o)
{
    for (__listNode *n = chain.first; n; n = n->next) {
        if (n->object == o)
            return 1;
    }
    return 0;
}

void lightAdd(Light *l);
void objectAddToRunList(GameObject *o);
short P_StartTrail(int f406, int width, float seconds, int flags, int r, int g, int b, int a);
void P_ExtendTrail(int id, Point3 p);

#include "lightset.h"

// A hate soul: an orange glow that drifts along; half of them keep the light off at first (turnsBack 1 and not `lit`).
HateSoul::HateSoul(Point3 pos, Point3 dir, int h, int unused, int a) : Projectile(pos, 0, 0),
      light(pos, 200, 30, 0, -32, 120.0f, 0.0f)
{
    radius = 0.0f;
    heading = h;
    this->dir = dir;
    turnsBack = eRand() & 1;
    lit = a;
    flags |= 0x4003;
    startFrame = frameNm;
    objectAddToRunList(this);
    trail = P_StartTrail(8, 35, 0.322f, 4, 255, 135, 100, 171);
    P_ExtendTrail(trail, this->pos);
    if (turnsBack == 1 && lit == 0)
        lightDeactivate(&light);
}

// A beam of hate light from `from`: a purple-red glow that follows it for three seconds, linked to the creature it is aimed at.
HateBeam::HateBeam(int a, Point3 from, Point3 to, Creature *target, Skill *skill) : GameObject(from, 0, 0),
      light(from, 115, 10, 0, -32, 156.0f, 0.0f)
{
    f_A8 = a;
    flags |= 0x421B;
    if (target)
        listOnewayLink(&segments, LINKS(target), target);
    this->skill = skill;
    endFrame = frameNm + 180;
    objectAddToRunList(this);
}

extern ParticleDef disintoInnoruukParticle;
// He falls apart: sprays particles from the points of his model (as many as the cube of the point's scale allows), pushed by `push` along the heading.
void Innoruuk::deathEffect(GameObject *o, _modelHeader *model, AnimationState *anim, Point3 at, short heading, float scale,
                           float push)
{
    if (model) {
        if (o)
            o->flags |= 2;
        float acc = 0.0f;
        int n = modelGetNmShadowPoints(model) / 2;
        for (int i = 0; i < n; i++) {
            Point3 p;
            float s;
            modelGetShadowPos(model, anim, at, heading, i, &p, &s, 0, scale);
            acc += s * s * s;
            while (acc > 0.0f) {
                acc -= 7499999609000.0f;
                float r = s * 0.00001f * 15.34999943f;
                Point3 q(((float)(int)eRand() * 1.52587890625e-05f - 0.5f) * r,
                         ((float)(int)eRand() * 1.52587890625e-05f - 0.5f) * r,
                         ((float)(int)eRand() * 1.52587890625e-05f - 0.5f) * r);
                q += p;
                Point3 v((float)(int)eRand() * 1.52587890625e-05f * 4.14f,
                         (float)(int)eRand() * 1.52587890625e-05f * 4.14f,
                         (float)(int)eRand() * 1.52587890625e-05f * 4.14f);
                if (push != 0.0f) {
                    Point3 d(icos(heading) * push, isin(heading) * push, 0.0f);
                    q += d;
                }
                P_AddParticle(&disintoInnoruukParticle, &q, &v, (float)(int)eRand() * 1.52587890625e-05f * 0.3999999762f);
            }
        }
    }
}

HateBeam::~HateBeam() {}

// A shock of hate: a purple-red glow that is linked to the object it came from, with four jumps to make.
HateProjectile::HateProjectile(Point3 pos, short h, GameObject *parent, Skill *skill, int a, AnimationHeader *anim)
    : GameObject(pos, 0, 0),
      light(pos, 115, 15, 0, -32, 156.0f, 0.0f)
{
    this->anim = anim;
    flags |= 1;
    heading = h;
    endFrame = frameNm;
    this->skill = skill;
    radius = 24.0f;
    f180 = a;
    if (parent)
        listOnewayLink(&hits, LINKS(parent), parent);
    f5C = 350;
    maxChain = 4;
    f181 = 0;
    objectAddToRunList(this);
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_shock.anm"), this, 1.0f);
}

// Links the nearest object (in the plane) inside its range that the shock has not been through yet; with jumps left it
// goes on from there and again from where it was.
void HateProjectile::buildShockChainList(Point3 *from)
{
    if (maxChain && chainCount == maxChain)
        return;
    float bestDist = 99980000.0f;
    GameObject *best = 0;
    for (__listNode *n = candidates.first; n; n = n->next) {
        GameObject *o = (GameObject *)n->object;
        if (o && !(o->flags & 8)) {
            Point3 *p = &o->pos;
            float dx = p->x - from->x;
            float dy = p->y - from->y;
            float d = dx * dx + dy * dy;
            if (d < range && d < bestDist && !alreadyChained(o)) {
                bestDist = d;
                best = o;
            }
        }
    }
    if (best) {
        listOnewayLink(&chain, &best->list00, best);
        if (maxChain) {
            chainCount++;
            buildShockChainList(&best->pos);
            buildShockChainList(from);
        }
    }
}

// The chained shock's glow: fades in over the last 180 frames before its end frame, pulsing with the frame counter.
void HateProjectile::msg_draw()
{
    float k = (float)(endFrame - frameNm + 180) * 0.03333333135f;
    if (k > 1.0f)
        k = 1.0f;
    float s = isin((frameNm % 32768) * 0xA8D);
    float a = k * 10000.0f;
    P_FaceSprite(pos, 0.0f, (float)(int)(a + s * (float)(int)(a * 0.25f)), 0x50, 0, 0, (int)(k * 128.0f), haloTexture5,
                 (short)(frameNm << 10), 1);
}

extern int bossMeterCurrent;            // the boss's health, as the boss meter shows it
extern char bossMeterName[];            // the text key of the boss's name
extern "C" char *strcpy(char *dst, const char *src);
void soundResetStream(int stream);
void soundStartMusic(char *name, int flags);

// The trigger puts him on the boss meter and starts his music.
void Innoruuk::msg_trigger(int id)
{
    strcpy(bossMeterName, "Innoruuk");
    bossMeterCurrent = (int)hitPoints;
    soundResetStream(0);
    soundStartMusic("mx_boss_act5_innoruuk_l.vag", 0x103);
}

// The meter follows his hit points.
void Innoruuk::msg_hurt(float damage, GameObject *from, int kind)
{
    if (invulnerable == 0) {
        Creature::msg_hurt(damage, from, kind);
        bossMeterCurrent = (int)hitPoints;
    }
}

// Creature::updateEnemy without the confusion branch and the distance checks: keeps the current enemy (or whoever hurt him
// while the attacker is inside 0.707 of his home radius) and otherwise picks the best enemy near home.
void Innoruuk::updateEnemy()
{
    if (processing)
        return;
    GameObject *target = 0;
    if (enemies.first) {
        if (isEnemy(firstEnemy()))
            target = firstEnemy();
    }
    if (!target) {
        if (hurtBy.first) {
            if (isEnemy((GameObject *)hurtBy.first->object)) {
                GameObject *h = (GameObject *)hurtBy.first->object;
                float homeDist = distSq(&home, &h->pos);
                if (homeRadius * homeRadius * 0.7069999576f < homeDist)
                    target = h;
            }
        }
    }
    if (!target || !((stunStart ^ frameSlot) & 0x1F)) {
        GameObject *list[128];
        Point3 lo, hi;
        float reach = homeRadius * 0.7069999576f;
        Point3 *plo = &lo, *phi = &hi;
        plo->x = home.x - reach;
        lo.y = home.y - reach;
        lo.z = home.z - reach;
        phi->x = home.x + reach;
        hi.y = home.y + reach;
        hi.z = home.z + reach;
        int bestScore = 0;
        objectFindInBox(lo, hi, list, 128);
        float bestDist = homeRadius * homeRadius;
        for (int i = 0; list[i]; i++) {
            int score = isEnemy(list[i]);
            if (score) {
                GameObject *o = list[i];
                float dist = distSq(&pos, &o->pos);
                if (dist < bestDist)
                    score++;
                if (hurtBy.first && o == (GameObject *)hurtBy.first->object)
                    score++;
                if (enemies.first && o == (GameObject *)enemies.first->object)
                    score++;
                int better = 0;
                if (bestScore < score || (score == bestScore && dist < bestDist))
                    better = 1;
                if (better) {
                    target = list[i];
                    bestDist = dist;
                    bestScore = score;
                }
            }
        }
    }
    if (!target || (enemies.first && enemies.first->object != target)) {
        listDestroy(&enemies);
        enemies.first = 0;
    }
    if (target && !enemies.first)
        listOnewayLink(&enemies, &target->list00, target);
}

extern GameObject::resourceMap innoruukResourceMap[];
extern char levelName[];
extern int frameNm;
void lightAdd(Light *l);
void objectAddToSlowRunList(GameObject *o);
extern "C" int strcmp(const char *, const char *);

Innoruuk::Innoruuk(Point3 pos, short h, char **tags) : Creature(pos, h, innoruukResourceMap, 10.0f, tags),
      light(pos, 115, 15, 0, -32, 0.0f, 0.7f)
{
    c28 = 0x32;
    c29 = 0x32;
    turnSpeed = 1.2f;
    radius = 30.0f;
    createdFrame = frameNm;
    voice = -1;
    flags64 |= 0x1030040400LL;
    moveSpeed = 0;
    damageTaken = 0;
    active = 0;
    state = 0;
    f100 = 0;
    resist[3] = 0.4f;
    resist[2] = 0.4f;
    resist[1] = 0.35f;
    resist[0] = 0.4f;
    resist[4] = 0.35f;
    speedScale = 2.0f;
    hasHammer = 1;
    dropsHammer = 0;
    shocking = 0;
    f3CC = 0;
    hammerGlows = 0;
    f3D4 = 0;
    ringRadius = 0;
    lightReach = 0;
    if (findTagInt("invulnerable", 0)) {
        setParameters(100.0f, 100.0f, 4.0f, 4.2f, 3.0f, 1);
        invulnerable = 1;
    } else {
        setParameters(60.0f, 2.4f, 4.0f, 4.2f, 10.5f, 1);
        invulnerable = 0;
    }
    if (strcmp(levelName + 0x51, "hatecut") == 0)
        hasHammer = 0;
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[15].anim, 1);
    setAnimEventFlags(0xA, 0.3f, 1, 0.7f, 1, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0xB, 1.05f, 1, 0.8f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(9, 0.95f, 1, 0.8f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(3, 0.5f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(6, 0.1f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(7, 0.1f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(8, 0.1f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x10, 1.0f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(5, 0.2f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x11, 0.4f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0xC, 0.7f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(4, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    objectAddToSlowRunList(this);
    finishConstruction();
}

void coreStartSwitchScene(int scene);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void animGlobalSync(AnimationState *a);
class Camera;
extern Camera *gameCam;
void soundStopSound(int id);

static inline AnimationHeader *ires(Innoruuk *c, int i)
{
    return (AnimationHeader *)c->resources[i].anim;
}

// The states: 0 and 5 stand idle, 1 walks to a new spot, 3 moves, 6 and 17..21 are the attacks, 8 is hit (and picks an
// attack one time in three), 10 is the death.
void Innoruuk::setState(int newState)
{
    int st = newState;
    if (setStateProcessing(&st))
        return;
    switch (st) {
    case 0:
        *(int *)&f100 = stunStart + eRand() % 120;
        if (hasHammer)
            animAddTransitionTo(&animation, ires(this, 14), 0.1f, 3);
        else
            animAddTransitionTo(&animation, ires(this, 15), 0.1f, 3);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        *(int *)&f100 = stunStart + eRand() % 120 + 300;
        if (hasHammer)
            animAddTransitionTo(&animation, ires(this, 20), 0.3f, 0x803);
        else
            animAddTransitionTo(&animation, ires(this, 19), 0.3f, 0x803);
        animGlobalSync(&animation);
        break;
    case 3:
        if (hasHammer)
            animAddTransitionTo(&animation, ires(this, 20), 0.1f, 0x803);
        else
            animAddTransitionTo(&animation, ires(this, 19), 0.1f, 0x803);
        break;
    case 5:
        if (hasHammer)
            animAddTransitionTo(&animation, ires(this, 14), 0.1f, 3);
        else
            animAddTransitionTo(&animation, ires(this, 15), 0.1f, 3);
        break;
    case 6: {
        float t = 0.1f;
        animAddTransitionTo(&animation, ires(this, 14), t, 3);
        animAddOneShot(&animation, ires(this, 10), t, t, 0x808);
        break;
    }
    case 21: {
        float t = 0.1f;
        animAddTransitionTo(&animation, ires(this, 14), t, 3);
        animAddOneShot(&animation, ires(this, 11), t, t, 0x808);
        break;
    }
    case 17: {
        float t = 0.1f;
        animAddTransitionTo(&animation, ires(this, 14), t, 3);
        animAddOneShot(&animation, ires(this, 9), t, t, 0x4008);
        break;
    }
    case 18: {
        float t = 0.1f;
        animAddTransitionTo(&animation, ires(this, 14), t, 3);
        animAddOneShot(&animation, ires(this, 17), t, t, 0x808);
        break;
    }
    case 14:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[6 + eRand() % 3].anim, 0.1f, 3);
        *(int *)&f100 = stunStart + 300;
        break;
    case 15: {
        float t = 0.1f;
        animAddTransitionTo(&animation, ires(this, 15), t, 3);
        animAddOneShot(&animation, ires(this, 16), t, t, 8);
        break;
    }
    case 16: {
        float t = 0.1f;
        animAddTransitionTo(&animation, ires(this, 14), t, 3);
        animAddOneShot(&animation, ires(this, 3), t, t, 8);
        break;
    }
    case 19: {
        float t = 0.1f;
        animAddTransitionTo(&animation, ires(this, 14), t, 3);
        animAddOneShot(&animation, ires(this, 12), t, t, 8);
        break;
    }
    case 20: {
        soundPlaySequence(ires(this, 27), this, 1.0f);
        float t = 0.1f;
        animAddTransitionTo(&animation, ires(this, 15), t, 3);
        animAddOneShot(&animation, ires(this, 12), t, t, 8);
        break;
    }
    case 8:
        f3CC = 0;
        hammerGlows = 0;
        shocking = 0;
        if (eRand() % 100 > 30 || !hasHammer) {
            st = state;
            break;
        }
        if (state == 0x13) {
            if (eRand() % 100 < 50) {
                animAddOneShot(&animation, ires(this, 5), 0.1f, 0.1f, 0x10);
                dropsHammer = 1;
                break;
            }
        }
        if (state == 0x14) {
            st = state;
        } else if (hasHammer && eRand() % 100 < 20) {
            animAddOneShot(&animation, ires(this, 5), 0.1f, 0.1f, 0x10);
            dropsHammer = 1;
            summonFrame = stunStart + 0xE10;
        } else {
            animAddOneShot(&animation, ires(this, 13), 0.1f, 0.1f, 0x10);
        }
        break;
    case 10: {
        soundPlaySequence((AnimationHeader *)lumpFindResource("innoruuk.lmp", "hitreact1.anm"), this, 1.0f);
        coreStartSwitchScene(10);
        gameCam->Push();
        gameCam->SetMode(2);
        flags64 |= 0x10000000LL;
        deathFrame = stunStart;
        f3CC = 0;
        hammerGlows = 0;
        shocking = 0;
        dropTreasure(pos, heading, 36.0f, 1.0f, 10.0f, 1.0f, 6.0f, 1.0f, 0);
        animAddTransitionTo(&animation, ires(this, 4), 0.3f, 7);
        death();
        break;
    }
    }
    if (state == 0xF && st != 0xF) {
        soundStopSound(voice);
        voice = -1;
    }
    state = st;
}
