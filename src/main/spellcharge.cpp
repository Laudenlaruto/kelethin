// SpellCharge's constructor and destructor (unit main/SkillCharge), on their own: Spell's inlined base constructor and the
// Light member are declared here as the other standalone spell files do (see spellundeadshield.cpp).
#include "lightstruct.h"
#include "player.h"
#include "list.h"
#include "item.h"
#include "vec.h"

void blockFree(void *p);
void P_DeleteTrail(int id);
short P_StartTrail(int a, int b, float c, int d, int e, int f, int g, int h);
void P_ExtendTrail(int id, Point3 p);
void *lumpFindResource(char *lump, char *name);
int soundPlaySequence(AnimationHeader *h, class GameObject *c, float volume);
float icos(int a);
float isin(int a);
extern int frameNm;
extern unsigned int syncRandState;

void lightAdd(Light *l);
void lightDeactivate(Light *l);

class Skill;

#include "lightset.h"

// A charge: a bright blue light on the caster and ten trails spread in height ahead of them.
SpellCharge::SpellCharge(int r, Creature *c, Skill *s) : Spell(r, c, s),
      light(c->pos, 0x6C, 0x66, 0xD0, 0, 103.0f, 0.0f)
{
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_bw_bull.anm"), (GameObject *)caster, 1.0f);
    startFrame = frameNm;
    hit = 0;
    Point3 q;
    Point3 d;
    d.x = icos(caster->heading) * 10.0f;
    d.y = isin(caster->heading) * 10.0f;
    for (int i = 0; i < 10; i++) {
        trail[i] = P_StartTrail(1, 800, 0.8f, 4, 64, 64, 128, 32);
        q = caster->pos + Point3(d.x, d.y, (float)i * 5.9999996f + 12.0f);
        P_ExtendTrail(trail[i], q);
    }
}

// (run and hitSomething are in spellchargerun.cpp)
SpellCharge::~SpellCharge()
{
    lightDeactivate(&light);
    for (int i = 0; i < 10; i++)
        P_DeleteTrail(trail[i]);
}
