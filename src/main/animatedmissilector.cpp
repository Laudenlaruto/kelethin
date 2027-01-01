// AnimatedMissile's constructor (unit main/Prop), on its own: retail has Projectile's constructor inlined in it (list init,
// flags 0x4081, radius 12, the owner link), and an inline definition would drop the out-of-line copy from prop.cpp.
#include "gameobject.h"
#include "animationstate.h"

int soundPlaySound(_vagHeader *snd, Point3 *at, float rate, float volume, float delay);

inline Projectile::Projectile(Point3 at, GameObject *owner, resourceMap *res) : GameObject(at, res, 0)
{
    flags |= 0x4081;
    f50 = 0;
    radius = 12.0f;
    if (owner)
        listOnewayLink(&this->owner, &owner->list00, owner);
}

// A shot with an animated model: it flies along `dir` for 300 frames, playing `shot` at its start
// (`voice`) and keeping `hit` for the impact.
AnimatedMissile::AnimatedMissile(resourceMap *res, Point3 at, Point3 dir, int h, Creature *owner, _vagHeader *shot,
                                 _vagHeader *hit)
    : Projectile(at, owner, res)
{
    velocity = dir;
    hitsObjects = 0;
    flags |= 1;
    heading = h;
    endFrame = frameNm + 300;
    if (shot)
        voice = soundPlaySound(shot, &pos, 1.0f, 1.0f, 0.0f);
    else
        voice = 0;
    hitSound = hit;
}
