// SpellPlanarSteelEffect::SpellPlanarSteelEffect (unit main/SpellPlanarSteelEffect), on its own: the spell's layout is
// declared by what is used (same arrangement as spellrangercriticalhitctor.cpp).
#include "lightstruct.h"
#include "player.h"
#include "list.h"
#include "item.h"

extern unsigned int syncRandState;
extern int frameNm;

void *lumpFindResource(char *lump, char *name);
void soundPlaySequence(AnimationHeader *h, Point3 at, float volume);

void lightAdd(Light *l);
void lightDeactivate(Light *l);
void blockFree(void *p);

#include "lightset.h"

SpellPlanarSteelEffect::SpellPlanarSteelEffect(int r, Creature *c, Skill *s) : Spell(r, c, s),
      light(c->pos, 75, 75, 200, 255, 0.0f, 0.65f)
{
    rank = r;
    skill = s;
    caster = c;
    height = (short)(c->height * 3.0f);
    burst = 0;
    endFrame = frameNm + 0xF0;
    int k = 0x7FFF;
    for (int i = 0; i < 2; i++)
        angle[i] = i * k;
    AnimationHeader *h = (AnimationHeader *)lumpFindResource("fx.lmp", "spel_gatescroll.anm");
    soundPlaySequence(h, c->pos, 1.0f);
}

SpellPlanarSteelEffect::~SpellPlanarSteelEffect()
{
    lightDeactivate(&light);
}

// The particles of the unit.
#include "particle.h"
ParticleDef planarsteeleffectParticle1(150, 150, 150, 150, 105, 105, 253, 0, 7.0f, 0.0f, 0.0f, 3, 0, 8, 0);
ParticleDef planarsteeleffectParticle2(0, 0, 255, 190, 150, 150, 255, 0, 30.0f, 0.0f, -4.5f, 2, 1, 8, 0);
ParticleDef planarsteeleffectParticle3(0, 0, 255, 190, 150, 150, 255, 0, 160.0f, 100.0f, -4.5f, 2, 1, 8, 0);
ParticleDef planarsteeleffectParticle5(0, 0, 255, 190, 150, 150, 255, 0, 30.0f, 0.0f, -4.5f, 2, 2, 8, 0);
