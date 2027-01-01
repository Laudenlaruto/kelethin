// HolyStrike::msg_run (unit main/SkillHolyStrike), on its own: the HolyStrike object as holystrikector.cpp has it.
#include "skillobjects.h"
#include "gameobject.h"
#include "creature.h"
#include "insphere.h"
#include "list.h"
#include "vec.h"

float icos(int a);
float isin(int a);
void P_ExtendTrail(int id, Point3 p);
extern int frameNm;
extern ParticleDef holystrikeParticle1, holystrikeParticle2, holystrikeParticle3;

// *r = *a + *b.
inline void vecAdd(Point3 *r, const Point3 *a, const Point3 *b) { r->x = a->x + b->x; r->y = a->y + b->y; r->z = a->z + b->z; }

// Flies on in a shower of sparks and turns to its target as fast as the skill's rank lets it. Ends in a flash when it hits the
// ground, has hurt something and flies into something else, or when its time is over.
void HolyStrike::msg_run()
{
    Point3 vel, at;
    for (int i = 0; i < 5; i++) {
        inSphere(this, &at);
        at *= 7.499983f;
        at += pos;
        inSphere(this, &vel);
        vel *= 16.0f;
        P_AddParticle(&holystrikeParticle1, &at, &vel, 0.0f);
    }
    for (int i = 0; i < 10; i++) {
        inSphere(this, &at);
        at *= 9.999841f;
        at += pos;
        inSphere(this, &vel);
        vel *= 12.499759f;
        P_AddParticle(&holystrikeParticle2, &at, &vel, 0.0f);
    }
    for (int i = 0; i < 9; i++) {
        inSphere(this, &at);
        at *= 9.999949f;
        at += pos;
        inSphere(this, &vel);
        vel *= 19.999907f;
        P_AddParticle(&holystrikeParticle3, &at, &vel, 0.0f);
    }

    Point3 beside;
    Point3 side(dir.y, -dir.x, 0.0f);
    Point3 up(0.0f, 0.0f, 1.0f);
    side *= 1.0f / sqrtf(dot(side, side));
    vecAdd(&beside, &side, &up);
    beside += pos;
    P_ExtendTrail(trail, pos);

    if (targets.first && hitFrom < frameNm) {
        int most = skill->evaluateRampAtRank(2, rank) * 0xB6;
        GameObject *target = (GameObject *)targets.first->object;
        int turn = iatan2(target->pos.y - pos.y, target->pos.x - pos.x) - heading;
        if ((turn < 0 ? -turn : turn) < most)
            heading += turn;
        else if (turn > 0)
            heading += most;
        else
            heading -= most;
        dir.x = icos(heading) * 450.0f;
        dir.y = isin(heading) * 450.0f;
        dir.z = 0.0f;
    }
    int bumped = move(dir);
    if ((bumped & 2) && hit)
        stop = 0;
    if (bumped & 1)
        stop = 0;
    if (frameNm < stop)
        return;

    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_he_hstrike_hit.anm"), this, 1.0f);
    new (blockAlloc(sizeof(LightEffect))) LightEffect(pos, 255.0f, 200.0f, 135.0f, -32.0f, 0.0f, 0.0f, 0.0f, 0.0f, 240.0f, 120.0f, 0.5f, 1.0f);
    for (int i = 0; i < 25; i++) {
        inSphere(this, &at);
        at *= 7.499983f;
        at += pos;
        inSphere(this, &vel);
        vel *= 96.0f;
        P_AddParticle(&holystrikeParticle1, &at, &vel, 0.0f);
        inSphere(this, &at);
        at *= 9.999841f;
        at += pos;
        inSphere(this, &vel);
        vel *= 74.998551f;
        P_AddParticle(&holystrikeParticle2, &at, &vel, 0.0f);
        inSphere(this, &at);
        at *= 9.999949f;
        at += pos;
        inSphere(this, &vel);
        vel *= 119.99944f;
        P_AddParticle(&holystrikeParticle3, &at, &vel, 0.0f);
    }
    delete this;
}
