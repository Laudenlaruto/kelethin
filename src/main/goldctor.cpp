// Gold's constructor for levels (main/Prop), on its own.
#include "gameobject.h"
#include "animationstate.h"
#include "resource.h"
#include "vec.h"

extern ResourceMap goldAnm;             // "fx.lmp", "inv_drop_coin.anm"

// The next random number of an object, 0 to 65535 (as eRand).
inline int roll(GameObject *o)
{
    o->seed = o->seed * 0x19660D + 0x3C6EF35F;
    return o->seed >> 16;
}

// A direction by chance: a point of the unit ball, with the chance of the object.
inline Point3 randomInBall(GameObject *o)
{
    float x, y, z;
    do {
        x = roll(o) * (1.0f / 65536.0f) * 2.0f - 1.0f;
        y = roll(o) * (1.0f / 65536.0f) * 2.0f - 1.0f;
        z = roll(o) * (1.0f / 65536.0f) * 2.0f - 1.0f;
    } while (x * x + y * y + z * z > 1.0f);
    Point3 v;
    v.z = z;
    v.y = y;
    v.x = x;
    return v;
}

// Gold that a level puts down: ten to fourteen pieces, times what its "gold" tag says and what gold is worth by now, but not less than eight, and
// where five of its coins lie.
Gold::Gold(Point3 at, char **tags) : GameObject(at, 0, tags)
{
    float scale = 1.0f;
    flags |= 0x2208;
    if (findTagString("gold", 0))
        scale = findTagFloat("gold", 0);
    amount = (int)((int)((unsigned)syncRand() % 5 + 10) * scale * gameTreasureRamp());
    if (!amount)
        amount = 8;
    landed = 1;
    animInitState(&anim);
    createdFrame = frameNm;
    animAdd(&anim, (AnimationHeader *)goldAnm.get(), 0x204);
    animSetToEnd(&anim);
    for (int i = 0; i < 5; i++)
        sparks[i] = pos + randomInBall(this) * 8.0f + Point3(0.0f, 0.0f, 8.0f);
}
