// FireStorm::msg_run (unit main/SkillFireStorm), on its own: retail builds the flares inline here, while firestorm.cpp has the
// constructor's out-of-line copy.
#include "skillobjects.h"
#include "gameobject.h"
#include "creature.h"
#include "light.h"
#include "vec.h"
#include "attribute.h"
#include "insphere.h"
#include "balance.h"

struct _worldHeader;
extern _worldHeader *world;
extern int frameNm;
void *lumpFindResource(char *lump, char *name);
int soundPlaySequence(AnimationHeader *h, GameObject *at, float volume);
void objectUpdateInGrid(GameObject *o);
float worldFindHeight(_worldHeader *w, Point3 at, float maxDelta);

inline FireStormFlare::FireStormFlare(Point3 at, Point3 vel, int owner, Skill *s, float scale) : GameObject(at, 0, 0)
{
    skill = s;
    flags |= 0x421D;
    power = owner;
    pos = at;
    landed = 0;
    ring = 0;
    endFrame = frameNm + 0x78;
    motion = vel;
    radius = scale * 12.0f;
    size = scale;
    objectUpdateInGrid(this);
    objectAddToRunList(this);
}

void P_Line(Point3 from, Point3 to, unsigned char r0, unsigned char g0, unsigned char b0, unsigned char a0, unsigned char r1,
            unsigned char g1, unsigned char b1, unsigned char a1, float w);

// Draws the square an area effect searches; switched off. Inferred from the stack frame like the one in
// spelllightningweaponsrun.cpp, and listed in tools/fakematch_exceptions.txt.
static const int debugAreas = 0;

static inline float random01(GameObject *o) { return (int)o->eRand() * 0.0000152587890625f; }

// The radius of a light, for the characters and for the world, and the falloff that goes with it.
static inline void setRadius(Light *l, float r)
{
    l->radius = r;
    l->worldRadius = r;
    float falloff = 1.0f / (r * r);
    l->intensity = falloff;
    l->worldDirZ = falloff;
}

// The light grows with the storm, flickers, and fades in the last second. Every quarter of a second a flare falls from above to a random
// point of the ground, and twice a second the enemies in reach are burnt.
void FireStorm::msg_run()
{
    if (wait < frameNm) {
        if (frameNm < endFrame && source.first) {
            int left = endFrame - frameNm;
            if (grown < f9C && frameNm - (endFrame - skill->evaluateRampAtRank(2, rank, &source) * 60) > 30)
                grown += 1.0f;
            float r = grown;
            if (left > 60) {
                Light *l = &light;
                float wide = r * 2.0f;
                float wobble = (isin(frameNm * 3000) + isin(frameNm * 1500));
                wobble *= grown / f9C * 12.0f;
                wide += (int)wobble;
                setRadius(l, wide);
            } else
                setRadius(&light, r * 2.0f * (left * 0.016666667f));
            if (frameNm % 15 == 0) {
                Point3 from, to, dir;
                inSphere(this, &from);
                from *= f9C;
                from.z = 240.02235f;
                from += pos;
                inSphere(this, &to);
                to *= f9C;
                to += pos;
                to.z = worldFindHeight(world, to, 12.0f);
                dir = to - from;
                dir *= 1.0f / sqrtf(dot(dir, dir));
                dir *= 15.000689f;
                float scale = (source.first && (((GameObject *)source.first->object)->flags & 0x40) ? rank * 0.05f : rank * 0.02f) * 0.5f + 0.3f;
                new (blockAlloc(sizeof(FireStormFlare))) FireStormFlare(from, dir, rank, skill, scale);
            }
            if (frameNm % 30 == 0) {
                float r = f9C;
                if (debugAreas) {
                    P_Line(Point3(pos.x - r, pos.y - r, pos.z), Point3(pos.x + r, pos.y - r, pos.z), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
                    P_Line(Point3(pos.x + r, pos.y - r, pos.z), Point3(pos.x + r, pos.y + r, pos.z), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
                    P_Line(Point3(pos.x + r, pos.y + r, pos.z), Point3(pos.x - r, pos.y + r, pos.z), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
                    P_Line(Point3(pos.x - r, pos.y + r, pos.z), Point3(pos.x - r, pos.y - r, pos.z), 255, 255, 255, 255, 255, 255, 255, 255, 0.0f);
                }
                GameObject *found[64];
                Point3 lo(pos.x - r, pos.y - r, pos.z - r);
                Point3 hi(pos.x + r, pos.y + r, pos.z + r);
                objectFindInBox(lo, hi, found, 64);
                Creature *owner = (Creature *)source.first->object;
                int any = 0;
                for (int i = 0; found[i]; i++) {
                    GameObject *o = found[i];
                    if (owner->isEnemy(o)) {
                        int value = spellDamage(skill->evaluateRampAtRank(0, rank, &source), owner) / 2;
                        item::description weapon;
                        int most = value + (int)((float)value * random01(this) * 0.2f);
                        setAttribute(&weapon, 21, value, most, 0);
                        gameAttackResolver(o, owner, 0.0f, 0.0f, 100000, 0, 0, 0x40, &weapon, false);
                        any = 1;
                    }
                }
                if (any)
                    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_firestorm_hit.anm"), this, 1.0f);
            }
        } else
            delete this;
    }
}
