// HolyStrike::HolyStrike (unit main/SkillHolyStrike), on its own: the HolyStrike object is declared only as far as
// its constructor and msg_draw use it (position 0x10, heading 0x38, flight direction in the xy plane at 0x6C/0x70).
#include "gameobject.h"
#include "creature.h"
#include "list.h"

float icos(int a);
float isin(int a);
short P_StartTrail(int f406, int width, float seconds, int flags, int r, int g, int b, int a);
void P_ExtendTrail(int id, Point3 p);
void objectGetSortedCreatureList(Point3 at, short heading, float angle, float range, ListHead *out, Creature *skip);
void objectAddToRunList(GameObject *o);
extern int frameNm;

#include "holystrike.h"
// A bolt that flies along its heading at 450 units a second leaving a trail; it picks out the creatures in front of it.
HolyStrike::HolyStrike(short h, int r, Point3 at, GameObject *caster, Skill *sk) : Projectile(at, caster, 0)
{
    heading = h;
    if (caster)
        listOnewayLink(&source, LINKS(caster), caster);
    rank = r;
    stop = frameNm + 0xB4;
    hitFrom = frameNm + 0xF;
    skill = sk;
    dir.x = icos(heading) * 450.0f;
    dir.y = isin(heading) * 450.0f;
    dir.z = 0.0f;
    hit = 0;
    trail = P_StartTrail(1, 0xFA, 0.2f, 0, 0xFA, 0xC8, 0x64, 0x80);
    P_ExtendTrail(trail, pos);
    objectGetSortedCreatureList(pos, heading, 360.0f, 75.0f, &targets,
                                (caster && (caster->flags & 0x20)) ? (Creature *)caster : 0);
    objectAddToRunList(this);
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_he_hstrike.anm"), this, 1.0f);
}

// The particles of the unit.
#include "particle.h"
ParticleDef holystrikeParticle1(250, 200, 100, 255, 0, 0, 0, 0, 40.0f, 10.0f, -5.0f, 1, 1, 9, 0);
ParticleDef holystrikeParticle2(255, 200, 170, 128, 250, 225, 135, 0, 38.0f, 20.0f, 1.4f, 1, 2, 15, 0);
ParticleDef holystrikeParticle3(86, 126, 250, 134, 4, 63, 105, 0, 20.0f, 0.0f, 1.4f, 2, 2, 15, 0);
