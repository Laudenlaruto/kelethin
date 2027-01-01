// SpellFireFlares (unit main/SkillFireFlares), on its own: Spell's inlined base constructor and the Skill virtuals are not
// declared in the shared headers in a form that fits (same arrangement as spellundeadshield.cpp).
#include "player.h"
#include "skillobjects.h"
#include "list.h"
#include "item.h"

void blockFree(void *p);
void *blockAlloc(int size);
void soundStopSound(int id);
void soundMakePersistant(int id);
void *lumpFindResource(char *lump, char *name);
int soundPlaySequence(AnimationHeader *h, Point3 at, float volume);
void objectUpdateInGrid(GameObject *o);
void lightAdd(struct Light *l);
extern unsigned int syncRandState;

void lightDeactivate(Light *l);

void objectAddToRunList(GameObject *o);

void objectUpdateInGrid(GameObject *o);
void lightUpdatePosition(Light *l);
float icos(int a);
float isin(int a);
extern int frameNm;

class Skill;

#include "lightset.h"
#include "vec.h"

// Inlined here; its out-of-line copy is in fireflare.cpp.
inline FireFlare::FireFlare(Point3 at, int a, Creature *c, Skill *s, short b) : GameObject(at, 0, 0)
{
    flags |= 0x421D;
    caster = c;
    skill = s;
    rank = a;
    pos = at;
    radius = 24.0f;
    angle = b;
    hidden = 0;
    ring = 0;
    objectUpdateInGrid(this);
    objectAddToRunList(this);
}

// A ring of flares starts at the caster and spreads.
SpellFireFlares::SpellFireFlares(int r, Creature *c, Point3 at, Skill *s) : Spell(r, c, s),
      light(at, 255, 128, 0, -16, 0.0f, 0.538999f)
{
    thrower = c;
    power = r;
    flareSkill = s;
    ringRadius = r * 2 + 65;
    ringSpread = 0;
    turn = 4500 / (ringRadius / 12);
    endFrame = frameNm + s->evaluateRampAtRank(2, r) * 60;
    light.z += 0.000022f;
    lightUpdatePosition(&light);
    int count = flareSkill->evaluateRampAtRank(3, power);
    if (count > 16)
        count = 16;
    short step = 0xFFFE / count;
    for (int i = 0; i < count; i++) {
        int a = i * step;
        Point3 off;
        off.x = icos(a) * ringSpread;
        off.y = isin(a) * ringSpread;
        off.z = 0.0f;
        off += at;
        FireFlare *f = new (blockAlloc(sizeof(FireFlare))) FireFlare(off, power, thrower, flareSkill, a);
        if (f)
            listOnewayLink(&flares, LINKS(f), f);
    }
    sound = soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_flares.anm"), caster->pos, 1.0f);
    soundMakePersistant(sound);
}

SpellFireFlares::~SpellFireFlares()
{
    ListNode *next;
    for (ListNode *n = flares.first; n; n = next) {
        GameObject *o = (GameObject *)n->object;
        next = n->next;
        if (o)
            delete o;
    }
    soundStopSound(sound);
    sound = -1;
    lightDeactivate(&light);
}

// The flares circle the point the spell was cast at, spreading out and pulsing, until the spell runs out.
void SpellFireFlares::run(Point3 p, short heading)
{
    Point3 *pp = &p;
    if (frameNm < endFrame) {
        int spread = ringSpread;
        if (spread < ringRadius) {
            ringSpread = spread + 2;
            spread = ringSpread;
        }
        Light *l = &light;
        int radius = ringRadius + spread;
        int count = 0;
        radius += (int)((isin(frameNm * 3000) + isin(frameNm * 1500)) * 12.0f);
        float r = (float)radius;
        l->radius = r;
        l->worldRadius = r;
        l->worldDirZ = l->intensity = 1.0f / (r * r);
        (*(Point3 *)&l->x) = p;
        lightUpdatePosition(l);
        ListNode *n = flares.first;
        if (n) {
            do {
                count++;
                FireFlare *o = (FireFlare *)n->object;
                ListNode *next = n->next;
                o->angle += turn;
                Point3 off;
                off.x = icos(o->angle) * (float)ringSpread;
                off.y = isin(((FireFlare *)n->object)->angle) * (float)ringSpread;
                off.z = 0.0f;
                off += *pp;
                ((GameObject *)n->object)->pos = off;
                objectUpdateInGrid((GameObject *)n->object);
                n = next;
            } while (n);
        }
        if (count == 0 && this)
            delete this;
    } else if (this)
        delete this;
}
