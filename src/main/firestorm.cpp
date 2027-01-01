// FireStorm (unit main/SkillFireStorm), on its own: SkillFireStorm::cast in the skill files only needs the declaration.
#include "skillobjects.h"
#include "creature.h"
#include "light.h"
#include "lightset.h"
#include "vec.h"
#include "player.h"
#include "attribute.h"

void soundStopSound(int id);

FireStorm::~FireStorm()
{
    soundStopSound(sound);
    sound = -1;
    lightDeactivate(&light);
}

// (msg_run, which has it inline, is in firestormrun.cpp)
FireStormFlare::FireStormFlare(Point3 at, Point3 vel, int owner, Skill *s, float scale) : GameObject(at, 0, 0)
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

void soundMakePersistant(int id);

// A light rides on the storm; there is a flash when it is a creature that is not a player who calls it, and the storm waits 40 frames then.
FireStorm::FireStorm(int r, GameObject *owner, Point3 at, Skill *s)
    : GameObject(at, 0, 0), light(at, 255, 128, 0, -16, 0.0f, 0.500997f)
{
    flags |= 0x421B;
    if (owner)
        listOnewayLink(&source, &owner->list00, owner);
    rank = r;
    pos = at;
    skill = s;
    f9C = skill->evaluateRampAtRank(1, rank, &source) * 12;
    if ((owner->flags & 0x60) == 0x20) {
        wait = (int)(frameNm + 40.499997f);
        new (blockAlloc(sizeof(LightEffect))) LightEffect(at + Point3(0.0f, 0.0f, 12.0f), 255.0f, 128.0f, 0.0f, 100.0f, 255.0f, 128.0f, 0.0f, 100.0f, f9C, f9C * 2,
                                           0.65f, 2.025f, 0, 1);
        endFrame = wait + skill->evaluateRampAtRank(2, rank, &source) * 60;
    } else {
        wait = 0;
        endFrame = frameNm + skill->evaluateRampAtRank(2, rank, &source) * 60;
    }
    grown = 0.0f;
    lightUpdatePosition(&light);
    objectAddToRunList(this);
    sound = soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_firestorm.anm"), this, 1.0f);
    soundMakePersistant(sound);
}
