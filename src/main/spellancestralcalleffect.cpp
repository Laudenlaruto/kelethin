// SpellAncestralCall::runEffect (unit main/SkillAncestralCall).
#include "player.h"

void fxRunCreatureShock(_modelHeader *model, AnimationState *anim, Point3 at, short heading, FxCreatureState *state, float f0,
                        float scale, float drift, unsigned int color);

// Tints a player in the aura blue and shocks their model.
void SpellAncestralCall::runEffect(Player *p)
{
    p->glow.r = p->glow.r2 = 0x2C;
    p->glow.g = p->glow.g2 = 0x30;
    p->glow.b = p->glow.b2 = 0xBE;
    p->glow.pad = p->glow.a = 0x29;
    fxRunCreatureShock(p->modelHeader, &p->animation, p->pos, p->heading, &p->fx, 1.0f, 1.0f, 0.0f, 0x5E808080);
}
