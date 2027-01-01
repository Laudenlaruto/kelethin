// SpellHateEffect::run (main/Innoruuk). The constructor is in spellhateeffectctor.cpp.
#include "spells.h"
#include "creature.h"
#include "item.h"

extern int frameNm;
void fxRunCreatureShock(_modelHeader *model, AnimationState *anim, Point3 at, short heading, FxCreatureState *state, float f0,
                        float scale, float drift, unsigned int color);

#include "skill.h"

// Shocks the victim in dark red every frame and hurts it twice a second for half the skill's value (plus a random bit).
void SpellHateEffect::run(Point3 p, short heading)
{
    if (frameNm < endFrame && source.first) {
        Creature *c = (Creature *)source.first->object;
        c->glow.r2 = 100;
        c->glow.g2 = 10;
        c->glow.pad = 20;
        c->glow.b2 = 0;
        fxRunCreatureShock(c->getModel(), &c->animation, c->pos, c->heading, &c->fx, 4.0f, c->speedScale, 0.0f,
                           0xFF000FDC);
        if (frameNm % 30 == 0) {
            item::description desc;
            float v = (float)hateSkill->evaluateCreatureRampAtRank(0, power);
            float r = (float)(int)eRand() * 1.52587890625e-05f;
            gameAttackResolver(c, 0, v * 0.5f, (v + v * r * 0.1999999881f) * 0.5f, 100000,
                               0, 0, 0x40, &desc, false);
        }
    } else {
        delete this;
    }
}
