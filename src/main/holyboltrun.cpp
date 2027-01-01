// HolyBolt::msg_run (unit main/SkillDismissUndead).
#include "gameobject.h"
#include "creature.h"
#include "list.h"
#include "light.h"
#include "particle.h"
#include "vec.h"
#include "insphere.h"

float icos(int a);
float isin(int a);
void soundPan2D(int id, Point3 *at, float pan);
extern ParticleDef skullHitParticle;

// The bolt turns toward its target at most 0x444 a frame, flies at 240 a second with a corkscrew wobble, bounces off walls
// with a spray of sparks, and expires when its time is up.
// *r = *a + *b.
static inline void vecAdd(Point3 *r, const Point3 *a, const Point3 *b) { r->x = a->x + b->x; r->y = a->y + b->y; r->z = a->z + b->z; }

void HolyBolt::msg_run()
{
    short d;
    if (target) {
        GameObject *t = target;
        goal.x = t->pos.x;
        goal.y = t->pos.y;
        goal.z = t->pos.z + 36.0f;
        d = iatan2(goal.y - pos.y, goal.x - pos.x) - heading;
        int n = d;
        n = n < 0 ? -n : n;
        if (n < 0x444)
            heading = heading + d;
        else if (d > 0)
            heading = heading + 0x444;
        else
            heading = heading - 0x444;
        if (target->flags & 8)
            target = 0;
    }
    vel.x = icos(heading) * 240.0f;
    vel.y = isin(heading) * 240.0f;
    d = goal.z - pos.z;
    if (d > -10 && d < 10)
        vel.z = 0.0f;
    else if (d > 0)
        vel.z = 50.0f;
    else
        vel.z = -50.0f;
    int hit = move(vel);
    Point3 at;
    Point3 side(vel.y, -vel.x, 0.0f);
    Point3 up(0.0f, 0.0f, 1.0f);
    side *= 1.0f / sqrtf(dot(side, side));
    side *= icos(frameNm * 0x1AE0) * 0.754f;
    up *= isin(frameNm * 0x1AE0) * 0.754f;
    vecAdd(&at, &side, &up);
    at += pos;
    P_ExtendTrail(trail, at + Point3(icos(heading) * 10.0f, isin(heading) * 10.0f, 0.0f));
    if (hit) {
        if (hit == 1) {
            heading = heading + (int)(eRand() % 32767) - 0x4000;
            for (int i = 0; i < 10; i++) {
                short a = heading + (int)(eRand() % 32767) - 0x4000;
                Point3 to(pos.x + icos(a) * 24.0f, pos.y + isin(a) * 24.0f, pos.z);
                if (worldHitscan(world, pos, to - pos, 2.0f, 0) > 0.0f)
                    continue;
                heading = a;
            }
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_he_dismiss_bnce.anm"), this, 1.0f);
            float speed = 57.6f;
            for (int n = 0; n < 25; n++) {
                Point3 v;
                inSphere(this, &v);
                v *= speed;
                P_AddParticle(&skullHitParticle, &pos, &v, 0.0f);
            }
        }
    }
    soundPan2D(sound, &pos, 1.0f);
    *(Point3 *)&light.x = pos;
    lightUpdatePosition(&light);
    if (frameNm >= endFrame)
        delete this;
}
