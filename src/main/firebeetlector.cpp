// FireBeetle's constructor (main/FireBeetle), on its own.
#include "skillbase.h"
#include "gameobject.h"
#include "creature.h"
#include "monsters.h"
#include "attribute.h"

void animRandomizeTime(AnimationState *a);
void objectAddToSlowRunList(GameObject *o);
extern GameObject::resourceMap fireBeetleResourceMap[][19];
extern float worldDifficulty;
extern Skill *skills[];

inline float randf(GameObject *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

// Gives what an attack does besides: the power of a skill at this difficulty and up to a fifth more, in the slot that holds `type` or a free one; false when there
// is none.
inline bool addHarm(item::description *d, int type, Skill *skill, GameObject *who)
{
    int least = skill->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
    int most = least + (int)(least * 0.2f * randf(who));
    int seconds = 0;
    for (int i = 0; i < 4; i++) {
        if (d->attributes[i].type == -1 || d->attributes[i].type == type) {
            item::attribute *a = &d->attributes[i];
            d->attributes[i].type = type;
            d->attributes[i].value = least;
            d->attributes[i].v1 = most;
            a->v2 = seconds;
            return true;
        }
    }
    return false;
}

// A beetle of one of the looks, a little bigger or smaller than the others; one in ten burns what it bites.
FireBeetle::FireBeetle(Point3 at, short h, char **tags, int look) : Creature(at, h, fireBeetleResourceMap[look], (int)(eRand() % 6) + 8, tags)
{
    setParameters(1.0f, 1.2f, 1.2f, 1.0f, 1.2f, 1);
    moveSpeed = 180.0f;
    turnSpeed = 20.0f;
    radius = 12.0f;
    createdFrame = frameNm;
    flags64 |= 0x8000001000LL;
    species = 0x12;
    resist[1] = -0.25f;
    resist[0] = 1.0f;
    active = 0;
    state = 0;
    f3C4 = 0;
    speedScale = (int)(eRand() % 6) * 0.05f + 0.8f;
    radius *= speedScale;
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[10].anim, 1);
    animRandomizeTime(&animation);
    if (randf(this) < 0.1f)
        addHarm(&attack, 21, skills[13], this);
    objectAddToSlowRunList(this);
    setAnimEventFlags(3, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(4, 0.5f, 2, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(5, 0.5f, 2, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(6, 0.5f, 2, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    chunkSet |= 1;
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
    finishConstruction();
}
