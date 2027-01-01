// Creature::creatureAdvanceAnimation (main/Creature), on its own.
#include "gameobject.h"
#include "creature.h"
#include "animationstate.h"
#include "vec.h"

inline Point2 &operator*=(Point2 &v, float s)
{
    v.x *= s;
    v.y *= s;
    return v;
}

// Moves a creature's animation on by dt, less while it is slowed; returns the marks that it passes.
inline int advanceSlowed(Creature *c, float dt)
{
    int adv = 0;
    if (c->active) {
        Point3 *at = 0;
        if (!(c->flags64 & 0x2000000))
            at = &c->pos;
        if (c->slowPct > 0 && c->slowPct <= 60)
            adv = animAdvanceAnimationTime(&c->animation, dt * (60 - c->slowPct) * 0.016666666f, at, &c->vel, &c->turnRate);
        else
            adv = animAdvanceAnimationTime(&c->animation, dt, at, &c->vel, &c->turnRate);
    }
    return adv;
}

// Moves the animation on by dt and turns the step it makes to where the creature looks.
int Creature::creatureAdvanceAnimation(float dt)
{
    int adv = advanceSlowed(this, dt);
    vel *= speedScale;
    float c = icos(heading - 0x4000);
    float s = isin(heading - 0x4000);
    float x = vel.x;
    float y = vel.y;
    vel.x = -x * c + y * s;
    vel.y = -x * s - y * c;
    if (slowPct > 0 && slowPct <= 60) {
        vel *= (60 - slowPct) * 0.016666666f;
        turnRate = (short)(turnRate * ((60 - slowPct) * 0.016666666f));
    }
    return adv;
}
