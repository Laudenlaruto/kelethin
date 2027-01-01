// The start-up code of the unit that begins with shopActiveFrame: the character on the shop's screen and the shop's lists.
#include "item.h"
#include "animationstate.h"
#include "particle.h"

int shopActiveFrame = 0;

extern ParticleDef candleParticle asm("candleParticle_007CCA88");
ParticleDef candleParticle(128, 96, 26, 152, 119, 55, 1, 47, 2.6f, 0.47f, 0.14f, 1, 1, 4, 0);

extern AnimationState8 animState asm("animState_007CCAD8");
AnimationState8 animState;
item::list shopList[3];
